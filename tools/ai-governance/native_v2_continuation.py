#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""S2-B1 runtime boundary: Developer execution context + continuation entry.

HR-04 Owner re-architecture correction `5477573450` (issue #2552): repository
Python cannot author task code -- the coding Agent session does.  The Native-v2
production entry therefore models implementation as a NON-terminal continuation
boundary:

1. pre-Claim resolver -> Claim v2 -> COMPLETE reread/arbitration -> second-pass
   ``EXECUTE`` -> isolated canonical workspace (unchanged);
2. ``bootstrap_remote_main.run_native`` then publishes an EXACT dispatch-bound
   ``developer-execution-context`` (``must_continue=true``, workspace, branch,
   issue, work_goal_id, dispatch_id, claim_id, start_sha, route/profile,
   allowed/forbidden scope, continuation command) and returns;
3. the SAME local coding Agent session MUST enter that workspace and implement
   the Issue Work Goal -- it may not stop/return a completed status at the
   context boundary;
4. after implementation the Agent invokes THIS module's continuation entry,
   which fresh-rereads Work Control / Claim / dependency / PR / ancestry and
   only lets the CURRENT same-generation ``EXECUTE`` proceed to
   Q16 -> Q17 -> commit/push -> exactly-one Draft PR -> Result v2
   waiting-review (through the S2-B1 closure engine).

Fail-closed continuation codes (all mechanical, none synthesizes a Human Owner
Gate): ``CONTROL-CHANGED``, ``DISPATCH-STALE``, ``CLAIM-FOREIGN``,
``CLAIM-EXPIRED``, ``DEPENDENCY-DRIFT``, ``PR-DUPLICATE``, ``BRANCH-MISMATCH``,
``ANCESTRY-BROKEN``; and the engine's ``EXECUTE-IMPLEMENTATION-EMPTY``
(no-delta after implementation was declared complete is a mechanical failure).

Restart/resume reconstructs the same continuation from GitHub + the remote
canonical branch (local context is authority=false).
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import check_claim_arbitration as cc  # noqa: E402
import native_v2_execute as engine  # noqa: E402
import transport_taxonomy as tt  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

FULL_REPO = "skawu/huayan"

#: context / continuation codes
CODE_CONTEXT = "DEVELOPER-EXECUTION-CONTEXT"
CODE_CONTROL_CHANGED = "CONTROL-CHANGED"
CODE_FROZEN_TERMINAL = "FROZEN-TERMINAL"
CODE_DISPATCH_STALE = "DISPATCH-STALE"
CODE_CLAIM_FOREIGN = "CLAIM-FOREIGN"
CODE_CLAIM_EXPIRED = "CLAIM-EXPIRED"
CODE_DEPENDENCY_DRIFT = "DEPENDENCY-DRIFT"
CODE_PR_DUPLICATE = "PR-DUPLICATE"
CODE_BRANCH_MISMATCH = "BRANCH-MISMATCH"
CODE_ANCESTRY_BROKEN = "ANCESTRY-BROKEN"

ALLOWED_SCOPE = (
    "implement the Issue Work Goal inside the disposable canonical workspace; "
    "run the Q17 validation tier plan; then continue through this entry"
)
FORBIDDEN_SCOPE = (
    "Work Control v2 mutation; ProjectV2/native-hierarchy mutation; Ready/merge/"
    "#2550 retirement; second branch or PR; rebase/force-push; product or build "
    "architecture change; private CI inspection"
)


def continuation_command(*, issue: int, dispatch_id: str, work_goal_id: str,
                         package_id: str, claim_id: str, branch: str,
                         workspace: str, start_sha: str, agent_id: str,
                         validation_profile: str) -> str:
    parts = [
        "python", "tools/ai-governance/native_v2_continuation.py",
        "--issue", str(issue),
        "--dispatch-id", dispatch_id,
        "--work-goal-id", work_goal_id,
        "--package-id", package_id,
        "--claim-id", claim_id,
        "--branch", branch,
        "--workspace", workspace,
        "--start-sha", start_sha,
        "--agent-id", agent_id,
    ]
    if validation_profile:
        parts += ["--validation-profile", validation_profile]
    return " ".join(parts)


def build_developer_execution_context(*, issue: int, dispatch_id: str,
                                      work_goal_id: str, package_id: str,
                                      claim_id: str, route: str, branch: str,
                                      workspace: str, start_sha: str,
                                      agent_id: str,
                                      validation_profile: str = "") -> dict[str, Any]:
    """Exact dispatch-bound non-terminal continuation context (S2-B1 step 3)."""
    return {
        "code": CODE_CONTEXT,
        "must_continue": True,
        "terminal": False,
        "issue": int(issue),
        "dispatch_id": dispatch_id,
        "work_goal_id": work_goal_id,
        "package_id": package_id,
        "claim_id": claim_id,
        "route": route,
        "branch": branch,
        "workspace": workspace,
        "start_sha": start_sha,
        "agent_id": agent_id,
        "validation_profile": validation_profile,
        "allowed_scope": ALLOWED_SCOPE,
        "forbidden_scope": FORBIDDEN_SCOPE,
        "next": (
            "enter the workspace, implement the Issue Work Goal in THIS Agent "
            "session, then run the continuation command; the protocol is "
            "incomplete until Result v2 / waiting-review or a real canonical "
            "BLOCK is written"),
        "continuation_command": continuation_command(
            issue=issue, dispatch_id=dispatch_id, work_goal_id=work_goal_id,
            package_id=package_id, claim_id=claim_id, branch=branch,
            workspace=workspace, start_sha=start_sha, agent_id=agent_id,
            validation_profile=validation_profile),
    }


def _git(workspace: Path, args: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(["git", "-C", str(workspace)] + args,
                          capture_output=True, text=True, encoding="utf-8",
                          errors="replace")


def _parse_iso(value: str) -> Any:
    from datetime import datetime
    return datetime.fromisoformat(str(value).replace("Z", "+00:00"))


def verify_continuation(context: dict[str, Any], *, workspace: Path,
                        control_root: Path,
                        gh_json_fn: Callable[[list[str]], Any] | None = None,
                        claims_reader: Callable[[int], list[dict]] | None = None,
                        dependency_reader: Callable[[Any], tuple[bool, bool | None]] | None = None,
                        pr_lister: Callable[[], list[dict[str, Any]]] | None = None,
                        now=None) -> dict[str, Any]:
    """Fresh-reread Work Control / Claim / dependency / PR / ancestry.

    Only the CURRENT same-generation ``EXECUTE`` may proceed to the mechanical
    closure.  Every mismatch fails closed with a mechanical code; transport
    failures are classified by the S2-B7 taxonomy and never synthesize a Human
    Owner Gate.
    """
    import native_v2 as nv  # noqa: E402  (local: shared live-fact adapters)

    gh_json_fn = gh_json_fn or nv._json
    claims_reader = claims_reader or (
        lambda issue: __import__("self_discovery_core")
        .read_claim_comments("skawu", "huayan", issue))
    dependency_reader = dependency_reader or nv.dependency_status
    pr_lister = pr_lister or nv.fetch_open_prs
    now = now or __import__("datetime").datetime.now(
        __import__("datetime").timezone.utc)

    def blocked(code: str, reason: str) -> dict[str, Any]:
        return {"ok": False, "blocked": True, "needs_decision": False,
                "code": code, "reason": reason,
                "authority": False,
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}

    try:
        # 1. Work Control reread (same generation binding)
        issue_data = gh_json_fn(["api", f"repos/{FULL_REPO}/issues/{context['issue']}"])
        body = str((issue_data or {}).get("body") or "")
        control, _code, diag = wc.parse_work_control(body)
        if control is None or control.issue != context["issue"]:
            return blocked(CODE_CONTROL_CHANGED,
                           f"Work Control unreadable after implementation: {diag}")
        if control.state in (wc.STATE_COMPLETED, wc.STATE_CANCELLED, wc.STATE_SUPERSEDED):
            # P0-B frozen closure: terminal Work Control states are immutable;
            # continuation must never re-open a frozen control.
            return blocked(CODE_FROZEN_TERMINAL,
                           f"Work Control is frozen terminal state={control.state!r}")
        if control.state != wc.STATE_READY:
            return blocked(CODE_CONTROL_CHANGED,
                           f"Work Control state drifted to {control.state!r}")
        for field, ctx_key in (("dispatch_id", "dispatch_id"),
                               ("package_id", "package_id"),
                               ("work_goal_id", "work_goal_id")):
            if str(getattr(control, field) or "") != str(context[ctx_key]):
                return blocked(CODE_CONTROL_CHANGED,
                               f"Work Control {field} changed between context "
                               f"and continuation")
        if context.get("control_revision") is not None and \
                int(control.revision) != int(context["control_revision"]):
            return blocked(CODE_CONTROL_CHANGED,
                           "Work Control revision changed between context and "
                           "continuation")

        # 2. dependency reread (S2-B2): drift between context and continuation
        readable, satisfied = dependency_reader(control)
        if not readable:
            return blocked(CODE_DEPENDENCY_DRIFT,
                           "dependency facts unreadable at continuation")
        if not satisfied:
            return blocked(CODE_DEPENDENCY_DRIFT,
                           "dependency terminal no longer satisfied at "
                           "continuation")

        # 3. Claim reread (same winning generation, live lease)
        claims = claims_reader(context["issue"])
        mine = [c for c in claims
                if str(c.get("agent_id") or "") == str(context["agent_id"])
                and str(c.get("claim_id") or "") == str(context["claim_id"])]
        for c in mine:
            try:
                if _parse_iso(str(c.get("lease_until") or "")) <= now:
                    return blocked(CODE_CLAIM_EXPIRED,
                                   "winning claim lease expired at "
                                   "continuation")
            except ValueError:
                return blocked(CODE_CLAIM_EXPIRED,
                               "winning claim lease unreadable at "
                               "continuation")
        try:
            winner = cc.arbitrate(claims, now)
        except cc.ClaimError as exc:
            return blocked(CODE_DISPATCH_STALE,
                           f"claim arbitration failed at continuation: {exc}")
        if winner is None:
            return blocked(CODE_DISPATCH_STALE,
                           "no live winning claim at continuation")
        if str(winner.get("agent_id") or "") != str(context["agent_id"]):
            return blocked(CODE_CLAIM_FOREIGN,
                           f"live winning claim belongs to "
                           f"{winner.get('agent_id')!r}")
        if str(winner.get("claim_id") or "") != str(context["claim_id"]):
            return blocked(CODE_DISPATCH_STALE,
                           "live winning claim is a different generation")
        lease_until = str(winner.get("lease_until") or "")
        try:
            if _parse_iso(lease_until) <= now:
                return blocked(CODE_CLAIM_EXPIRED,
                               "winning claim lease expired at continuation")
        except ValueError:
            return blocked(CODE_CLAIM_EXPIRED,
                           "winning claim lease unreadable at continuation")

        # 4. PR reread: at most one open delivery PR on the canonical branch
        prs = [p for p in (pr_lister() or [])
               if (p.get("headRefName") or p.get("head") or "")
               == context["branch"]]
        if len(prs) > 1:
            return blocked(CODE_PR_DUPLICATE,
                           f"{len(prs)} open delivery PRs on "
                           f"{context['branch']}")

        # 5. P0-G: single authority is the remote canonical branch, never the
        #    local workspace git state. Branch identity comes from the dispatch
        #    contract; ancestry is verified against the remote main HEAD.
        branch = context["branch"]
        remote_head = nv.fetch_remote_main_sha()
        ancestor_ok, _det = nv.ancestry_status(context["start_sha"], remote_head)
        if not ancestor_ok:
            return blocked(CODE_ANCESTRY_BROKEN,
                           "remote HEAD is not a descendant of the claimed "
                           "start_sha (local workspace state is not authoritative)")

        # 6. re-run the same resolver second-pass eligibility (B4 occupancy +
        #    Q14 gate already ran at Claim; the generation binding above IS the
        #    resolver's current-EXECUTE identity).  Proceed to the mechanical
        #    closure in continuation mode.
        return {"ok": True, "blocked": False, "code": "CONTINUATION-VERIFIED",
                "reason": "current same-generation EXECUTE verified",
                "authority": False}
    except tt.TRANSPORT_EXCEPTIONS as exc:
        report = tt.classify(exc)
        report.update({"ok": False, "blocked": True, "needs_decision": False,
                       "zero_mutation": True, "issue": context.get("issue")})
        return report
    except nv.NativeV2Error as exc:
        report = tt.classify(exc)
        report.update({"ok": False, "blocked": True, "needs_decision": False,
                       "zero_mutation": True, "issue": context.get("issue")})
        return report


def run_continuation(*, issue: int, dispatch_id: str, work_goal_id: str,
                     package_id: str, claim_id: str, route: str = "",
                     branch: str, workspace: str | Path, start_sha: str,
                     agent_id: str,
                     validation_profile: str = "", control_root: str | Path = ".",
                     base_ref: str = engine.DEFAULT_BASE_REF,
                     tier_facts: dict[str, Any] | None = None,
                     gh_json_fn=None, claims_reader=None,
                     dependency_reader=None, pr_lister=None, now=None,
                     push_fn=None, gh_fn=None, result_publish_fn=None,
                     out=None) -> dict[str, Any]:
    """Continuation entry (S2-B1 step 5): verify, then mechanical closure."""
    context = build_developer_execution_context(
        issue=issue, dispatch_id=dispatch_id, work_goal_id=work_goal_id,
        package_id=package_id, claim_id=claim_id, route="", branch=branch,
        workspace=str(workspace), start_sha=start_sha, agent_id=agent_id,
        validation_profile=validation_profile)
    verdict = verify_continuation(
        context, workspace=Path(workspace), control_root=Path(control_root),
        gh_json_fn=gh_json_fn, claims_reader=claims_reader,
        dependency_reader=dependency_reader, pr_lister=pr_lister, now=now)
    if not verdict.get("ok"):
        return verdict
    kwargs = {}
    if push_fn is not None:
        kwargs["push_fn"] = push_fn
    if gh_fn is not None:
        kwargs["gh_fn"] = gh_fn
    if result_publish_fn is not None:
        kwargs["result_publish_fn"] = result_publish_fn
    return engine.run_execution_closure(
        issue=issue, dispatch_id=dispatch_id, work_goal_id=work_goal_id,
        package_id=package_id, route=route, branch=branch, workspace=workspace,
        start_sha=start_sha, agent_id=agent_id,
        validation_profile=validation_profile, base_ref=base_ref,
        tier_facts=tier_facts, continuation=True, out=out, **kwargs)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--dispatch-id", required=True)
    parser.add_argument("--work-goal-id", required=True)
    parser.add_argument("--package-id", required=True)
    parser.add_argument("--claim-id", required=True)
    parser.add_argument("--branch", required=True)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--start-sha", required=True)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument("--validation-profile", default="")
    parser.add_argument("--control-root", default=".")
    parser.add_argument("--base-ref", default=engine.DEFAULT_BASE_REF)
    args = parser.parse_args(argv)

    report = run_continuation(
        issue=args.issue, dispatch_id=args.dispatch_id,
        work_goal_id=args.work_goal_id, package_id=args.package_id,
        claim_id=args.claim_id, branch=args.branch, workspace=args.workspace,
        start_sha=args.start_sha, agent_id=args.agent_id,
        validation_profile=args.validation_profile,
        control_root=args.control_root, base_ref=args.base_ref)
    print(json.dumps(report, ensure_ascii=False, indent=2))
    code = report.get("code")
    if code == engine.CODE_WAITING_REVIEW:
        return 0
    if code == tt.TRANSPORT_BLOCK_CODE:
        return 2
    return 3


if __name__ == "__main__":
    raise SystemExit(main())
