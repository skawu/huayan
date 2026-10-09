#!/usr/bin/env python3
"""Ordinary Native-v2 Developer session orchestration.

This is the production bridge between canonical self-discovery and the coding
Agent. It performs only control-plane mechanics that must be canonical before
implementation starts:

OPEN work pool -> pre-Claim resolver -> Claim v2 append/readback/arbitration ->
post-Claim resolver -> dispatch-bound developer-execution-context.

The returned execution context is deliberately NON-terminal and is not a local
Authority. The coding Agent must continue implementation in the same Agent
session. After publishing a canonical Result that releases occupancy, the
root AGENTS contract requires self-discovery to run again until queue-empty or
a true global gate. Python does not pretend to perform AI implementation.

Resolver BLOCK decisions are task-local facts: they are recorded and the
generic queue keeps scanning. Only unreadable transport is session-global.
This prevents one malformed/stale task from starving independent Ready work.
"""
from __future__ import annotations

import argparse
import json
import os
import re
from typing import Any, Callable

import check_claim_arbitration as cca
import native_v2
import native_v2_continuation as continuation
import self_discovery_core as sdc
import native_v2_result as result_v2
from agent_governance import packet_precheck as pp
from agent_governance import repository_profile
from agent_governance import work_control_v2 as wc
from bootstrap_remote_main import native_v2_queue_candidates

# #2687 R2: identity comes from the single governance profile, not a literal.
REPO = repository_profile.repository()

# Control-plane stops that must surface as a canonical Result v2 (#2638 B).
# A mechanical stop is never a delivered artifact: active_pr/head_sha stay
# empty, and the Result is bound to the current dispatch so Owner intake can
# consume it without any human forwarding.
RESULT_REQUIRED_STOP_CODES = frozenset({
    "B-CLAIM-ORCHESTRATION", "B-TRANSPORT", "B-STATE", "B-DEPS-UNMET",
    "B-GATE", "B-CONTROL-PLANE",
})


def _publish_mechanical_result(issue: int, control, *, block: dict,
                               agent_id: str, start_sha: str,
                               gh_json,
                               claim_published: dict | None = None
                               ) -> dict[str, Any]:
    """Publish exactly-one current-dispatch Result v2 for a mechanical stop.

    Idempotent (exact semantic duplicate is a no-op) and fail-closed on
    conflict.  Returns a small report; a failure to publish raises so the
    caller can surface it rather than silently losing the control-plane fact.
    """
    claim = (claim_published or {}).get("claim") or {}
    claim_comment = str((claim_published or {}).get("comment_id") or "")
    result = result_v2.build_result(
        issue=issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        dispatch_id=control.dispatch_id,
        status=result_v2.STATUS_FAILED_MECHANICAL,
        round=control.round,
        agent_id=agent_id,
        evidence={
            "machine_code": str(block.get("code") or ""),
            "machine_reason": str(block.get("reason") or ""),
            "start_sha": str(start_sha or ""),
            "claimed": bool(claim),
            "claim_id": str(claim.get("claim_id") or ""),
            "claim_comment_id": claim_comment,
            "docs": False,
            "pr": False,
        },
        # pre-PR terminal: NO PR/head identity may be carried
        active_pr=None, head_sha=None,
        owner_role="OWNER.DELIVERY",
        question_or_action=("control-plane mechanical stop; no docs/PR "
                            "produced; resume via Owner FSM (no manual Claim, "
                            "no v1 fallback)"),
        recommended_next_action=(
            "Owner consumes this Result via Pending Intake; recover the same "
            "Work Goal with the existing Owner FSM (blocked -> resume/new "
            "dispatch, same round)"),
    )
    # #2687 R2-2: bind the exact prepared revision.  A Result is only valid for
    # the generation it was prepared from; without this the same-dispatch
    # revision-drift hole would reopen (dispatch can stay while revision moves).
    published = result_v2.publish_result(
        issue, result, repo=REPO, gh_json=gh_json,
        expected_revision=_prepared_revision(issue, gh_json))
    return {"result_id": result["result_id"], "published": published}


def _prepared_revision(issue: int, gh_json) -> int:
    """The current canonical Work Control revision this Result is bound to."""
    from agent_governance import work_control_v2 as _wc

    body = result_v2.read_issue_body_via_gh(issue, gh_json)
    control, code, diag = _wc.parse_work_control(body)
    if code != _wc.WC2_OK or control is None:
        raise result_v2.ResultV2Error(
            f"prepared revision unreadable ({code}: {diag})")
    return int(control.revision)


def _packet_precheck(issue: int, stage: str, transport,
                     agent_id: str, executor_profile: str) -> dict | None:
    """#2673: exact-current PACKET_EXECUTABLE_PRECHECK (read-only).

    Returns the PACKET_EXECUTABLE_PRECHECK verdict; ``None`` means the precheck
    itself is unreadable, which the session treats as fail-closed (it must not
    release mutation authority on an unverified packet).  Hermetic session
    tests inject a deterministic verdict into this seam instead of hitting the
    network; the gate logic itself (``agent_governance.packet_precheck`` and the
    check_packet_executable CLI) is independently exercised by
    ``tests.test_packet_precheck``.
    """
    try:
        import check_packet_executable as cpe
    except Exception:
        return None
    try:
        data = transport(["gh", "api",
                          f"repos/{native_v2.REPO}/issues/{issue}"],
                         f"read issue #{issue}")
        control, code, _diag = wc.parse_work_control(str(data.get("body") or ""))
        if code != wc.WC2_OK or control is None:
            return None
        static_ok, failed_field = cpe._static_ok(data, control)
        inp = native_v2.build_resolver_input(
            issue, agent_id=agent_id, executor_profile=executor_profile,
            stage=stage, gh_json=transport)
        main_ancestor: bool | None = None
        correction = getattr(control, "correction", None) or {}
        reviewed = str(correction.get("reviewed_head") or "").lower()
        if str(getattr(control, "mode", "") or "") == "correction" and reviewed:
            try:
                _readable, main_ancestor = native_v2.ancestry_status(
                    native_v2.fetch_remote_main_sha(transport), reviewed,
                    transport)
            except Exception:
                main_ancestor = None
        return pp.evaluate_packet_executable(
            static_readable=True, static_ok=static_ok,
            static_failed_field=failed_field,
            admission_ok=bool(getattr(inp.admission, "admission_ok", True)),
            control=control, results=inp.results,
            pr_facts_readable=inp.pr_facts_readable, open_prs=inp.open_prs,
            canonical_branch=inp.canonical_branch,
            ancestry_readable=inp.ancestry_facts_readable,
            ancestry_proven=inp.ancestry_proven,
            main_ancestor_of_reviewed_head=main_ancestor)
    except Exception:
        return None


def _recover_written_claim(comments: list, *, agent_id: str,
                           dispatch_id: str) -> dict | None:
    """Recover a Claim that was written before a post-write arbitration loss.

    ``publish_claim_v2`` writes the Claim comment first and raises
    ContinuationError afterwards when arbitration is lost, so the claim id is
    not available on the return path.  The live record is authoritative and
    append-only, so the evidence for the mechanical-stop Result is recovered
    from it: the newest claim comment matching BOTH the session agent_id and
    the current dispatch wins.  Returns ``{"claim": {...}, "comment_id": ...}``
    or None.
    """
    best = None
    best_key = None
    for comment in comments:
        body = str(comment.get("body") or "")
        # #2686: consume the ONE canonical Claim v2 parser (this path used to
        # hand-split the fence with zero validation — a second, drifting parser).
        try:
            data = cca.parse_claim_v2_comment(body)
        except cca.ClaimError:
            continue
        if data is None:
            continue
        try:
            payload = cca.normalize_claim_v2(data)
        except cca.ClaimError:
            continue
        if (str(payload.get("dispatch_id")) != str(dispatch_id)
                or str(payload.get("agent_id")) != str(agent_id)):
            continue
        key = (str(payload.get("claimed_at") or ""), str(comment.get("id")))
        if best_key is None or key > best_key:
            best_key = key
            best = {"claim": payload, "comment_id": str(comment.get("id"))}
    return best


def _stop_result_v2(issue: int, block: dict, gh_json,
                    claim_published: dict | None = None,
                    agent_id: str | None = None) -> dict[str, Any]:
    """Publish the mechanical-stop Result v2, reporting failures honestly.

    Never swallows the underlying stop: if the Result cannot be published the
    failure is returned as ``{"published": False, "error": ...}`` so the caller
    still surfaces the original control-plane block.  Publication is idempotent
    and fail-closed on a conflicting immutable Result.

    ``agent_id`` is the concrete claimant identity of the CURRENT session
    (e.g. ``local-senior-dev``) and is intentionally distinct from
    ``control.executor_profile`` (the capability profile, e.g. ``EXECUTOR.DEVELOPER``);
    review 5085780832 requires both to stay separable in the Result.  When the
    claim result is not on the return path (post-write arbitration loss), the
    written Claim is recovered from the live record so the evidence stays
    truthful.
    """
    effective_agent = agent_id or "local-senior-dev"
    report: dict[str, Any] = {"claimed": False,
                              "agent_id_source": "session-claimant"}
    try:
        control = _live_control(issue, gh_json)
        start_sha = native_v2.fetch_remote_main_sha(gh_json)
        claim_evidence = claim_published
        if claim_evidence is None:
            # post-write arbitration loss: recover the written Claim from the
            # live record (dispatch + agent match, newest wins)
            claim_evidence = _recover_written_claim(
                native_v2.fetch_comments(issue, gh_json),
                agent_id=effective_agent,
                dispatch_id=str(control.dispatch_id))
        claimed = bool(claim_evidence)
        report["claimed"] = claimed
        if claimed:
            claim = (claim_evidence or {}).get("claim") or {}
            report["claim_id"] = str(claim.get("claim_id") or "")
            report["claim_comment_id"] = str(
                (claim_evidence or {}).get("comment_id") or "")
        published = _publish_mechanical_result(
            issue, control, block=block,
            agent_id=effective_agent,
            start_sha=start_sha, gh_json=gh_json,
            claim_published=claim_evidence)
        report.update({"published": True,
                       "result_id": published["result_id"],
                       "status": result_v2.STATUS_FAILED_MECHANICAL})
    except Exception as exc:  # noqa: BLE001 - reported, never swallowed
        report.update({"published": False,
                       "error": f"{type(exc).__name__}: {exc}"})
    return report


def _refuse_claim_after_terminal(issue: int, dispatch_id: str,
                                 transport) -> None:
    """AER-08 (#2667) R5: fail-closed re-check before appending a fresh Claim.

    Immediately before a new Claim is published, re-read the current-dispatch
    Result state through the same bounded fact-read policy.  If the generation
    already carries ANY current-dispatch Result (i.e. it terminalized after the
    pre-Claim resolver returned EXECUTE), refuse to append a new active Claim:
    a Claim must never become an active execution authority on an
    already-terminal generation.  If GitHub comment atomicity still lets a late
    comment land, downstream classification (R2) keeps it stale/inactive.
    """
    readable, results = result_v2.parse_results(
        native_v2.fetch_comments(issue, transport))
    if not readable:
        raise native_v2.NativeV2Error(
            "Result facts unreadable before Claim append; fail-closed")
    current, conflict = result_v2.current_dispatch_result(results, dispatch_id)
    if conflict:
        raise native_v2.NativeV2Error(
            f"Result conflict before Claim append: {conflict}")
    if current is not None:
        raise continuation.ContinuationError(
            "B-CLAIM-AFTER-TERMINAL: current dispatch already has a Result; "
            "refuse to append an active Claim after terminalization")


def _existing_winner_ordering_block(issue: int, dispatch_id: str,
                                    winner: dict[str, Any],
                                    transport) -> tuple[str, str] | None:
    """#2669 C1/C2: classify an EXISTING winner Claim before it is reused.

    ``_refuse_claim_after_terminal`` only guards the fresh-append branch, so an
    already-written same-dispatch Claim could still be reused as the active
    winner even when it landed AFTER the generation terminalized (the exact
    blocker from review ``5125188431``).  This closes that path: the Claim is
    classified against the current-dispatch terminal Result and

    - ``pre-terminal-valid-history`` -> may still be reused (valid history);
    - ``late-stale-inactive``        -> immutable audit evidence only; it must
      not authorize mutation, must not be returned as the active winner, and
      must not block otherwise eligible pre-delivery fresh recovery;
    - ``ambiguous-ordering``         -> fail closed.

    Returns ``None`` when reuse is still legal, otherwise ``(code, reason)``.
    A GitHub transport failure propagates as ``NativeV2Error`` (session-global
    ``B-TRANSPORT``) exactly like the append-side guard: it is never converted
    into a terminal Result, so a transient read failure cannot burn the round.
    """
    readable, results = result_v2.parse_results(
        native_v2.fetch_comments(issue, transport))
    if not readable:
        # Present-but-broken Result record: ordering cannot be proven.
        return ("B-RESULT-UNREADABLE",
                "Result facts unreadable before existing-winner reuse; "
                "occupancy/ordering cannot be proven (fail-closed)")
    current, conflict = result_v2.current_dispatch_result(results, dispatch_id)
    if conflict:
        return ("RESULT-CONFLICT",
                f"current-dispatch Result conflict: {conflict}")
    if current is None:
        # generation not terminalized: nothing to classify against.
        return None
    ordering, reason = result_v2.classify_claim_result_ordering(winner, current)
    if ordering == result_v2.CLAIM_LATE_STALE:
        return ("B-CLAIM-LATE-STALE",
                f"existing Claim {str(winner.get('claim_id'))!r} is "
                f"late-stale-inactive ({reason}); it remains immutable audit "
                "evidence, must not authorize mutation and must not be reused "
                "as the active winner")
    if ordering == result_v2.CLAIM_ORDERING_AMBIGUOUS:
        return ("B-CLAIM-ORDERING-AMBIGUOUS",
                f"Claim/Result ordering ambiguous for existing Claim "
                f"{str(winner.get('claim_id'))!r}: {reason}")
    return None


# 40-hex commit SHA, mirrors check_claim_arbitration.SHA_RE
_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")


def _live_control(issue: int, gh_json) -> wc.WorkControlV2:
    data = native_v2.read_issue(issue, gh_json)
    control, code, diagnosis = wc.parse_work_control(str(data.get("body") or ""))
    if code != wc.WC2_OK or control is None:
        raise native_v2.NativeV2Error(
            f"Issue #{issue} Work Control unreadable before Claim: {code}: {diagnosis}")
    return control


def run_native_v2_session(
        argv: list[str] | None = None, *,
        agent_id: str = "local-senior-dev",
        executor_profile: str = "EXECUTOR.DEVELOPER",
        gh_json=None,
        resolver: Callable[..., Any] | None = None) -> int:
    """Resolve one executable generation into a canonical execution context.

    Generic mode scans the global Native-v2 work pool. Explicit ``--issue``
    limits selection to one task. ``--no-claim`` is read-only inspection only;
    ordinary execution publishes Claim v2 before returning any execution
    context.
    """
    parser = argparse.ArgumentParser(
        description="Run Native-v2 production self-discovery/Claim orchestration")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--agent-id", default=None)
    parser.add_argument("--issue", type=int, default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    # #2635: the session must expose ONE effective executor profile.  The
    # explicit ``--profile`` CLI value (when given) is authoritative; the
    # function default stays the canonical fallback so callers that never pass
    # ``--profile`` keep behaving exactly as before.  ``agent_id`` is the
    # concrete claimant identity and is NEVER used as a capability profile.
    if args.profile is not None:
        executor_profile = args.profile

    # #2639: the Claim identity is the concrete Agent-INSTANCE id (#2305 C2.1
    # / #2575 RB-02) — never the role-only executor-profile id.  An explicitly
    # provided identity (``--agent-id`` or ``HUAYAN_AGENT_ID``) is always
    # validated; a writable ordinary run with NO identity fails closed with
    # ZERO Claim/branch/PR mutation.  A read-only ``--no-claim`` probe keeps
    # the legacy display default (a probe never writes), so existing read-only
    # flows keep working without runtime identity setup.
    identity_source = "unset"
    try:
        if args.agent_id is not None:
            session_agent_id = sdc.validate_agent_instance_id(args.agent_id)
            identity_source = "cli"
        else:
            env_identity = (os.environ.get(sdc.AGENT_ID_ENV) or "").strip()
            if env_identity:
                session_agent_id = sdc.validate_agent_instance_id(env_identity)
                identity_source = "env"
            elif args.no_claim:
                session_agent_id = agent_id
                identity_source = "readonly-default"
            else:
                raise sdc.SelfDiscoveryError(
                    "no concrete Agent-instance identity for a writable "
                    f"ordinary run (pass --agent-id or set {sdc.AGENT_ID_ENV});"
                    " role-only profile ids like 'local-senior-dev' are "
                    "rejected; zero Claim/branch/PR mutation")
    except sdc.SelfDiscoveryError as exc:
        print(json.dumps({
            "ok": False,
            "queue_empty": False,
            "v1_fallback": False,
            "session_block": {
                "issue": None, "kind": "BLOCK", "code": "B-CLAIM-IDENTITY",
                "reason": str(exc),
            },
        }, ensure_ascii=False))
        return 1

    transport = gh_json or native_v2._gh_json

    if resolver is None:
        def resolver(issue: int, *, stage: str):
            decision = None
            if stage == wc.STAGE_POST_CLAIM:
                decision = native_v2.resolve_post_claim(
                    issue, agent_id=session_agent_id,
                    executor_profile=executor_profile, gh_json=transport)
            else:
                decision = native_v2.resolve_pre_claim(
                    issue, agent_id=session_agent_id,
                    executor_profile=executor_profile, gh_json=transport)
            # #2673 (review 5603181888 / 5603204544): the PACKET_EXECUTABLE_PRECHECK
            # is a MANDATORY release guard in the canonical session path.
            # Developer mutation authority cannot be reached unless the resolver
            # returns EXECUTE AND an exact-current PACKET-OK was consumed.  When
            # the resolver would grant EXECUTE, the precheck composes the same
            # exact facts (static equality, Owner gate, admission, WC state,
            # immutable Result, exact delivery PRs, ancestry, correction drift)
            # and downgrades to a control-plane BLOCK unless executable.  An
            # unreadable precheck is fail-closed.  The seam ``_packet_precheck``
            # is a module-level callable; hermetic fixtures inject a
            # deterministic verdict (modelling canonical static/admission facts)
            # instead of reaching the network — the gate itself is never skipped.
            if decision is not None and decision.kind == wc.EXECUTE:
                verdict = _packet_precheck(issue, stage, transport,
                                           session_agent_id,
                                           executor_profile)
                if verdict is None:
                    decision = wc.ResolverDecision(
                        kind=wc.BLOCK, mode=decision.mode,
                        phase=decision.phase,
                        code="PACKET-PRECHECK-UNREADABLE",
                        reason="packet precheck could not be read; fail-closed")
                elif not verdict.get("packet_executable"):
                    decision = wc.ResolverDecision(
                        kind=wc.BLOCK, mode=decision.mode,
                        phase=decision.phase,
                        code=str(verdict.get("machine_code")),
                        reason="packet not executable (%s); allowed next "
                               "action: %s"
                               % (verdict.get("failed_field") or "n/a",
                                  verdict.get("allowed_next_action")))
            return decision

    explicit = args.issue is not None
    issues = ([args.issue] if explicit else
              [item["issue"] for item in native_v2_queue_candidates(transport)])
    local_blocks: list[dict[str, Any]] = []
    session_block = None
    explicit_stop = None

    for issue in issues:
        try:
            pre = resolver(issue, stage=wc.STAGE_PRE_CLAIM)
        except native_v2.NativeV2Error as exc:
            session_block = {"issue": issue, "kind": "BLOCK",
                             "code": "B-TRANSPORT", "reason": str(exc)}
            break

        if pre.kind != wc.EXECUTE:
            stop = {"issue": issue, "kind": pre.kind,
                    "code": pre.code, "reason": pre.reason}
            if pre.kind == wc.BLOCK:
                local_blocks.append(stop)
                # #2644 exact-head correction: a PURE resolver BLOCK that stops
                # the current dispatch BEFORE the append-side guard must leave
                # exactly-one canonical Result v2 for Owner Pending Intake (no
                # human relay).  This is the top-level exit the frozen resolver
                # can reach directly (B-CLAIM-UNREADABLE / B-CLAIM-CONFLICT /
                # B-CLAIM-FOREIGN and every other control-plane fact BLOCK);
                # wiring only the append-side re-check left this gap.
                #
                # Frozen classification mirrors the append-side guard:
                #   - B-CLAIM-FOREIGN in generic mode stays task-local occupied/
                #     skip: NO Result, keep scanning the next candidate (avoids
                #     duplicate-claim / session-global starvation);
                #   - every other mechanical/control-plane BLOCK publishes
                #     exactly-one failed-mechanical Result (claimed=false, no
                #     PR/head); generic publishes then continues, explicit
                #     publishes then stops.
                # No Claim was appended here, so claim_published stays {} so the
                # Result is never mis-bound to an existing/foreign Claim.
                foreign_generic_skip = (
                    explicit is False
                    and str(stop.get("code") or "") == "B-CLAIM-FOREIGN")
                if not foreign_generic_skip:
                    stop["result_v2"] = _stop_result_v2(
                        issue, stop, transport, claim_published={},
                        agent_id=session_agent_id)
            if explicit:
                explicit_stop = stop
                break
            continue

        if args.no_claim:
            print(json.dumps({
                "ok": True,
                "queue_empty": False,
                "v1_fallback": False,
                "selected_issue": issue,
                "decision": pre.__dict__,
                "claim_published": False,
                "read_only": True,
                "task_local_blocks": local_blocks,
            }, ensure_ascii=False))
            return 0

        try:
            control = _live_control(issue, transport)
            start_sha = native_v2.fetch_remote_main_sha(transport)
            # #2639: pre-Claim occupancy BEFORE append (RB-02).  The pre-Claim
            # resolver already blocks on a foreign winner given a concrete
            # instance identity; this append-side guard guarantees a second
            # Claim is never appended for the same dispatch:
            #   - foreign winner  => task-local B-CLAIM-FOREIGN with zero
            #     append (generic mode keeps scanning; explicit stops here);
            #   - same-instance winner => NO second append: continue through
            #     the existing post-Claim resolver (continuation/resume of the
            #     already-written Claim);
            #   - conflicting same-dispatch claims => fail-closed before append.
            # Old-dispatch claims never participate (dispatch-scoped filter).
            claim_readable, existing_claims = sdc.extract_claim_v2_facts(
                native_v2.fetch_comments(issue, transport))
            winner = None
            claim_conflict = False
            if not claim_readable:
                # #2639 second correction (review 5088786860): present-but-
                # unreadable Claim Authority means occupancy CANNOT be proven.
                # Appending a fresh Claim on top would treat "Claim Authority
                # unreadable" as "no Claim" — the exact duplication/pollution
                # vector the fail-closed design forbids.  Deterministic
                # task-local block BEFORE any append (explicit stops; generic
                # keeps scanning the next candidate).  Malformed comments that
                # the extractor simply ignores do NOT reach this branch, so
                # they stay non-locking per the frozen C2.2 contract.
                block = {"issue": issue, "kind": "BLOCK",
                         "code": "B-CLAIM-UNREADABLE",
                         "reason": ("Claim Authority facts unreadable before "
                                    "append; occupancy cannot be proven")}
                local_blocks.append(block)
                # #2644: a pre-Claim mechanical STOP must leave a canonical
                # Result v2 for Owner Pending Intake (no human relay).  No Claim
                # was appended, so claim_published stays None (claimed=false).
                block["result_v2"] = _stop_result_v2(
                    issue, block, transport, claim_published={},
                    agent_id=session_agent_id)
                if explicit:
                    explicit_stop = block
                    break
                continue
            if claim_readable:
                scoped = [c for c in existing_claims
                          if str(c.get("dispatch_id") or "")
                          == str(control.dispatch_id)]
                winner, claim_conflict = wc.current_claim(
                    scoped, control.dispatch_id)
            if claim_conflict:
                block = {"issue": issue, "kind": "BLOCK",
                         "code": "B-CLAIM-CONFLICT",
                         "reason": ("current-dispatch Claim conflict "
                                    "before append")}
                local_blocks.append(block)
                # #2644: pre-Claim mechanical STOP -> exactly-one canonical
                # Result v2 (claimed=false; no Claim appended).
                block["result_v2"] = _stop_result_v2(
                    issue, block, transport, claim_published={},
                    agent_id=session_agent_id)
                if explicit:
                    explicit_stop = block
                    break
                continue
            if winner is not None:
                # #2669 C2: an already-existing same-dispatch Claim MUST be
                # classified against any terminal Result BEFORE it is accepted
                # or reused as winner and before it can reach post-Claim
                # source/docs/PR mutation.  The append-side R5 guard never
                # covered this existing-winner reuse path.
                ordering_block = _existing_winner_ordering_block(
                    issue, str(control.dispatch_id), winner, transport)
                if ordering_block is not None:
                    code, reason = ordering_block
                    block = {"issue": issue, "kind": "BLOCK",
                             "code": code, "reason": reason}
                    local_blocks.append(block)
                    # #2644: a pre-Claim mechanical STOP must leave a canonical
                    # Result v2 for Owner Pending Intake.  The generation is
                    # already terminal here, so the append is refused as
                    # conflicting/idempotent: no second Result is fabricated and
                    # eligible pre-delivery fresh recovery stays unblocked.
                    block["result_v2"] = _stop_result_v2(
                        issue, block, transport, claim_published={},
                        agent_id=session_agent_id)
                    if explicit:
                        explicit_stop = block
                        break
                    continue
            if winner is not None and (str(winner.get("agent_id"))
                                       != session_agent_id):
                block = {"issue": issue, "kind": "BLOCK",
                         "code": "B-CLAIM-FOREIGN",
                         "reason": (f"active claim owned by "
                                    f"{winner.get('agent_id')!r}")}
                local_blocks.append(block)
                # #2644 rule 5: explicit termination on foreign occupancy must
                # leave a canonical consumable fact (frozen SKIP in generic mode
                # keeps scanning the next candidate, so no Result is emitted
                # there — this preserves "no duplicate Claim" and avoids
                # session-global starvation).
                if explicit:
                    block["result_v2"] = _stop_result_v2(
                        issue, block, transport, claim_published={},
                        agent_id=session_agent_id)
                    explicit_stop = block
                    break
                continue
            if winner is not None:
                # same concrete instance already holds this dispatch: reuse the
                # existing Claim (append-only; never a second append) and let
                # the post-Claim resolver run the continuation semantics.
                # #2639 frozen design: an existing Claim's identity is
                # (claim_id, start_sha); the execution context MUST bind BOTH to
                # the existing Claim and must NOT fabricate start_sha from a
                # fresh remote main.
                winner_start = winner.get("start_sha")
                if not (isinstance(winner_start, str)
                        and _SHA_RE.fullmatch(winner_start)):
                    block = {"issue": issue, "kind": "BLOCK",
                             "code": "B-CLAIM-ORCHESTRATION",
                             "reason": (f"existing Claim "
                                        f"{winner.get('claim_id')!r} carries no "
                                        f"valid 40-hex start_sha; refuse to "
                                        f"fabricate start_sha from fresh remote "
                                        f"main (fail-closed)")}
                    local_blocks.append(block)
                    # #2644: a pre-Claim mechanical STOP (missing valid
                    # start_sha) must leave a canonical Result v2 too.
                    block["result_v2"] = _stop_result_v2(
                        issue, block, transport, claim_published={},
                        agent_id=session_agent_id)
                    if explicit:
                        explicit_stop = block
                        break
                    continue
                effective_start_sha = winner_start
                published = {"claim": winner, "comment_id": None}
            else:
                # AER-08 (#2667) R5: before appending a fresh Claim, fail-closed
                # re-check that the generation has not terminalized since the
                # pre-Claim resolver returned EXECUTE.  A Claim must never become
                # an active execution authority after a terminal Result.
                _refuse_claim_after_terminal(
                    issue, str(control.dispatch_id), transport)
                claim = continuation.build_claim_v2(
                    control, agent_id=session_agent_id, start_sha=start_sha)
                published = continuation.publish_claim_v2(
                    issue, claim, repo=REPO, gh_json=transport)
                effective_start_sha = start_sha
            post = resolver(issue, stage=wc.STAGE_POST_CLAIM)
        except native_v2.NativeV2Error as exc:
            session_block = {"issue": issue, "kind": "BLOCK",
                             "code": "B-TRANSPORT", "reason": str(exc)}
            break
        except (continuation.ContinuationError, ValueError, TypeError) as exc:
            block = {"issue": issue, "kind": "BLOCK",
                     "code": "B-CLAIM-ORCHESTRATION", "reason": str(exc)}
            local_blocks.append(block)
            # #2638: a post-write arbitration loss is a control-plane
            # mechanical stop — surface exactly-one canonical Result v2 so the
            # Owner Pending Intake can consume it without a human relay.
            block["result_v2"] = _stop_result_v2(
                issue, block, transport,
                claim_published=locals().get("published"),
                agent_id=session_agent_id)
            if explicit:
                explicit_stop = block
                break
            continue

        if post.kind != wc.EXECUTE:
            stop = {"issue": issue, "kind": post.kind,
                    "code": post.code, "reason": post.reason}
            if post.kind == wc.BLOCK:
                local_blocks.append(stop)
                # #2638: generic mode closes the Owner loop too — a post-Claim
                # BLOCK is a control-plane mechanical stop.
                if not explicit:
                    stop["result_v2"] = _stop_result_v2(
                        issue, stop, transport, claim_published=published,
                        agent_id=session_agent_id)
            if explicit:
                stop["result_v2"] = _stop_result_v2(
                    issue, stop, transport, claim_published=published,
                    agent_id=session_agent_id)
                explicit_stop = stop
                break
            continue

        context = continuation.build_developer_execution_context(
            control, claim=published["claim"], start_sha=effective_start_sha,
            agent_id=session_agent_id)
        print(json.dumps({
            "ok": True,
            "queue_empty": False,
            "v1_fallback": False,
            "selected_issue": issue,
            "pre_claim": pre.__dict__,
            "post_claim": post.__dict__,
            "claim_id": published["claim"]["claim_id"],
            "developer_execution_context": context,
            "terminal": False,
            "continue_required": True,
            "task_local_blocks": local_blocks,
            "next_action": (
                "continue implementation in the same Agent session; before "
                "mechanical closure run native_v2_continuation fresh reread; "
                "after canonical Result releases occupancy rerun self_discovery "
                "until queue-empty or a true global gate"),
        }, ensure_ascii=False))
        return 0

    if session_block is not None:
        print(json.dumps({
            "ok": False,
            "queue_empty": False,
            "v1_fallback": False,
            "session_block": session_block,
            "task_local_blocks": local_blocks,
        }, ensure_ascii=False))
        return 1

    if explicit and explicit_stop is not None:
        blocked = explicit_stop.get("kind") == wc.BLOCK
        print(json.dumps({
            "ok": not blocked,
            "queue_empty": False,
            "v1_fallback": False,
            "selected_issue": args.issue,
            "stopped": explicit_stop,
            "task_local_blocks": local_blocks,
        }, ensure_ascii=False))
        return 1 if blocked else 0

    print(json.dumps({
        "ok": True,
        "queue_empty": not local_blocks,
        "v1_fallback": False,
        "selected_issue": args.issue if explicit else None,
        "task_local_blocks": local_blocks,
        "work_remaining": bool(local_blocks),
    }, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(run_native_v2_session())
