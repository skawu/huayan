"""Owner-side Work Control v2 transitions (RB-01 frozen surface).

Every mutation is a CAS transaction: fresh read -> expected fingerprint /
revision / state / dispatch -> prepare -> exact block replacement -> exact
post-write readback. Terminal states are immutable. `round_policy` is ALWAYS
Owner-supplied — the Developer can never choose it.

RB-01 intentionally does NOT implement correction/completed authorization;
those consume Review/Acceptance records delivered by RB-04/RB-05.
"""
from __future__ import annotations

import hashlib
import re
import uuid
from dataclasses import dataclass, replace
from typing import Any

from agent_governance import roles as role_model
from agent_governance import work_control_v2 as wc

#: #2686: consumes the ONE canonical owner-gate surface (never restated).
_OWNER_GATE_EXECUTABLE = frozenset(wc.EXECUTABLE_GATES)


class OwnerTransitionError(RuntimeError):
    """Raised when a requested Owner transition is illegal on current facts."""


@dataclass(frozen=True)
class ExpectedAuthority:
    """What the caller proved by fresh-reading the Issue before preparing."""

    issue: int
    body_fingerprint: str   # sha256 of the exact body that was read
    revision: int | None    # None = WC absent (fresh admission)
    state: str | None
    dispatch_id: str | None


@dataclass(frozen=True)
class PreparedMutation:
    new_body: str
    new_control: wc.WorkControlV2
    expected_fingerprint: str
    new_fingerprint: str


def body_fingerprint(body: str) -> str:
    return hashlib.sha256((body or "").encode("utf-8")).hexdigest()


def expected_authority(issue: int, body: str) -> ExpectedAuthority:
    control, code, _diag = wc.parse_work_control(body)
    return ExpectedAuthority(
        issue=issue,
        body_fingerprint=body_fingerprint(body),
        revision=control.revision if code == wc.WC2_OK else None,
        state=control.state if code == wc.WC2_OK else None,
        dispatch_id=control.dispatch_id if code == wc.WC2_OK else None,
    )


def assert_expected_authority(body: str,
                              expected: ExpectedAuthority) -> wc.WorkControlV2 | None:
    """Re-prove the CAS basis immediately before block replacement."""
    if body_fingerprint(body) != expected.body_fingerprint:
        raise OwnerTransitionError(
            "body fingerprint drifted since fresh read (CAS basis stale)")
    control, code, _diag = wc.parse_work_control(body)
    if expected.revision is None:
        if code not in (wc.WC2_MISSING, wc.WC2_OK):
            raise OwnerTransitionError(f"unexpected WC parse state {code}")
        if code == wc.WC2_OK:
            raise OwnerTransitionError(
                "expected absent Work Control but body carries one")
        return None
    if code != wc.WC2_OK:
        raise OwnerTransitionError(f"WC unreadable: {code}")
    if (control.revision, control.state, control.dispatch_id) != (
            expected.revision, expected.state, expected.dispatch_id):
        raise OwnerTransitionError(
            "revision/state/dispatch drifted since fresh read")
    return control


def replace_control_block(body: str, control: wc.WorkControlV2, *,
                          allow_absent: bool) -> str:
    """Replace the exactly-one WC block, or append it when absent (if allowed)."""
    rendered = wc.render_work_control(control)
    text = str(body or "")
    hits = [m.start() for m in re.finditer(re.escape(wc.WC_MARKER), text)]
    if not hits:
        if not allow_absent:
            raise OwnerTransitionError("no WC block to replace")
        sep = "" if not text or text.endswith("\n") else "\n"
        return f"{text}{sep}{rendered}\n"
    if len(hits) > 1:
        raise OwnerTransitionError("duplicate WC blocks; refuse to mutate")
    start = hits[0]
    fence_start = text.find("```json", start)
    fence_close = text.find("```", fence_start + 7)
    if fence_start == -1 or fence_close == -1:
        raise OwnerTransitionError("WC block JSON fence unterminated")
    line_end = text.find("\n", fence_close)
    block_end = len(text) if line_end == -1 else line_end
    head = text[:start]
    tail = text[block_end:]
    sep_head = "" if (not head or head.endswith("\n")) else "\n"
    sep_tail = "" if (not tail or tail.startswith("\n")) else ""
    return f"{head}{sep_head}{rendered}{sep_tail}{tail}"


def verify_readback(new_body: str, prepared: PreparedMutation) -> wc.WorkControlV2:
    """Exact post-write readback: parse(new_body) == prepared.new_control."""
    control, code, diagnosis = wc.parse_work_control(new_body)
    if code != wc.WC2_OK:
        raise OwnerTransitionError(f"post-write WC unreadable: {code} {diagnosis}")
    if control != prepared.new_control:
        raise OwnerTransitionError("post-write WC does not equal prepared control")
    if body_fingerprint(new_body) != prepared.new_fingerprint:
        raise OwnerTransitionError("post-write body fingerprint mismatch")
    return control


def _canonical_executor_profile(value: Any) -> str:
    """Normalize legacy Executor aliases and require one enabled Executor Profile."""
    if value is None or not isinstance(value, str) or not value.strip():
        raise OwnerTransitionError(
            "executor_profile replacement must be a non-empty string")
    try:
        canonical = role_model.normalize_role_id(value.strip())
    except role_model.RoleModelError as exc:
        raise OwnerTransitionError(f"invalid executor_profile: {exc}") from exc
    if role_model.role_family(canonical) != "executor":
        raise OwnerTransitionError(
            f"executor_profile must be an Executor Profile, got {canonical!r}")
    if not role_model.is_enabled_profile(canonical):
        raise OwnerTransitionError(
            f"executor_profile is not enabled by the Project Role Manifest: {canonical!r}")
    return canonical


def _new_control(current: wc.WorkControlV2 | None, **over: Any) -> wc.WorkControlV2:
    base = dict(current.as_dict()) if current else {}
    base.update(over)
    # #2945 read-old/write-new: every Owner mutation is a write boundary.  Even
    # when the existing WC still carries a legacy Executor alias, the new WC
    # immediately normalizes it to the single canonical enabled Executor Profile.
    if "executor_profile" in base:
        base["executor_profile"] = _canonical_executor_profile(
            base["executor_profile"])
    control = wc.WorkControlV2(**base)
    problem = wc._validate(control)
    if problem:
        raise OwnerTransitionError(f"desired WC invalid: {problem}")
    return control


def _require_non_terminal(current: wc.WorkControlV2) -> None:
    if current.is_terminal():
        raise OwnerTransitionError(
            f"terminal state {current.state!r} is immutable")


def canonical_dependencies(issues: Any = None, prs: Any = None) -> dict:
    """Canonicalize explicit execution-dependency inputs (Owner-supplied).

    Deterministic policy: entries must be strict positive integers (bools and
    non-integers are rejected, never coerced); duplicates collapse into a
    deterministic sorted unique list.  Native-parent facts are NEVER injected
    here — the caller passes only explicit Owner arguments.
    """
    def canon(values: Any, name: str) -> list[int]:
        out: list[int] = []
        for value in (values or []):
            if isinstance(value, bool) or not isinstance(value, int):
                raise OwnerTransitionError(
                    f"dependency {name} entries must be integers; got {value!r}")
            if value <= 0:
                raise OwnerTransitionError(
                    f"dependency {name} entries must be positive; got {value}")
            out.append(int(value))
        return sorted(set(out))

    return {"issues": canon(issues, "issues"), "prs": canon(prs, "prs")}


def prepare_repair_dependencies(body: str, expected: ExpectedAuthority, *,
                                dependencies: dict) -> PreparedMutation:
    """Owner-only audited metadata repair: ready -> ready.

    Generation identity is dispatch_id + round, so the repair MUST keep both
    (and every other field) byte/semantic identical; only ``dependencies`` is
    replaced and ``revision`` increments (+1) as the auditable record
    revision.  Callers must prove Issue OPEN / zero current-dispatch
    Claim/Result/delivery PR / live-satisfied predecessors BEFORE calling.
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("repair requires an existing Work Control")
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError(
            f"repair requires state=ready; got {current.state!r}")
    deps = canonical_dependencies(
        issues=(dependencies or {}).get("issues"),
        prs=(dependencies or {}).get("prs"))
    if deps == current.dependencies:
        raise OwnerTransitionError(
            "repair dependencies equal the current dependencies; nothing to repair")
    control = _new_control(current, revision=current.revision + 1,
                           dependencies=deps)
    if (control.dispatch_id, control.round) != (current.dispatch_id,
                                                current.round):
        raise OwnerTransitionError(
            "repair must never alter dispatch_id/round (generation identity)")
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_repair_executor_profile(body: str, expected: ExpectedAuthority, *,
                                    executor_profile: Any) -> PreparedMutation:
    """Owner-only audited metadata repair: ready -> ready.

    Generation identity is dispatch_id + round, so the repair MUST keep both
    (and every other field, including ``dependencies``) byte/semantic
    identical; only ``executor_profile`` is replaced and ``revision``
    increments (+1) as the auditable record revision.  Callers must prove
    Issue OPEN / zero current-dispatch Claim/Result/delivery PR BEFORE
    calling (the shared safe-ready-repair guard).
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("repair requires an existing Work Control")
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError(
            f"repair requires state=ready; got {current.state!r}")
    profile = _canonical_executor_profile(executor_profile)
    if profile == current.executor_profile:
        raise OwnerTransitionError(
            "repair executor_profile equals the current profile; "
            "nothing to repair")
    control = _new_control(current, revision=current.revision + 1,
                           executor_profile=profile)
    if (control.dispatch_id, control.round) != (current.dispatch_id,
                                                current.round):
        raise OwnerTransitionError(
            "repair must never alter dispatch_id/round (generation identity)")
    if control.dependencies != current.dependencies:
        raise OwnerTransitionError(
            "repair must never alter dependencies")
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def _require_executable_owner_gate(owner_gate: str) -> None:
    if owner_gate not in _OWNER_GATE_EXECUTABLE:
        raise OwnerTransitionError(
            f"owner_gate={owner_gate!r} is not executable for ready publication")


def prepare_ready(body: str, expected: ExpectedAuthority, *, issue: int,
                  work_goal_id: str, package_id: str, priority: str,
                  queue_order: int, route: str, executor_profile: str,
                  dependencies: dict, max_rounds: int, planned_exit: str,
                  base_policy: str, owner_gate: str) -> PreparedMutation:
    """absent -> ready: publish WC revision 1 / dispatch 1 (CAS-guarded)."""
    if assert_expected_authority(body, expected) is not None:
        raise OwnerTransitionError("ready publication requires an Issue WITHOUT WC")
    _require_executable_owner_gate(owner_gate)
    control = _new_control(
        None,
        revision=1, work_goal_id=str(work_goal_id), issue=int(issue),
        package_id=str(package_id), state=wc.STATE_READY,
        dispatch_id=uuid.uuid4().hex, round=1, max_rounds=int(max_rounds),
        mode=wc.MODE_FRESH, priority=str(priority), queue_order=int(queue_order),
        executor_profile=executor_profile, route=str(route),
        dependencies=dict(dependencies or {}), base_policy=str(base_policy),
        owner_gate=str(owner_gate), planned_exit=str(planned_exit),
        correction=None)
    new_body = replace_control_block(body, control, allow_absent=True)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_blocked(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """ready -> blocked (health/technical stop; dispatch preserved)."""
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("blocked requires an existing Work Control")
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError(
            f"blocked requires state=ready; got {current.state!r}")
    control = _new_control(current, state=wc.STATE_BLOCKED,
                           revision=current.revision + 1)
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_needs_decision(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """ready|blocked -> needs-decision (Owner decision required)."""
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("needs-decision requires an existing Work Control")
    if current.state not in (wc.STATE_READY, wc.STATE_BLOCKED):
        raise OwnerTransitionError(
            f"needs-decision requires ready|blocked; got {current.state!r}")
    control = _new_control(current, state=wc.STATE_NEEDS_DECISION,
                           revision=current.revision + 1)
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_resume(body: str, expected: ExpectedAuthority, *,
                   round_policy: str) -> PreparedMutation:
    """blocked|needs-decision -> ready with OWNER-supplied round policy.

    ``same-round`` re-enters the SAME round without a material implementation
    retry; ``next-round`` consumes round+1 (obeying max_rounds). Both create a
    new dispatch generation. The Developer can never choose the policy.
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("resume requires an existing Work Control")
    if current.state not in wc.DECISION_SOURCES:
        raise OwnerTransitionError(
            f"resume requires blocked|needs-decision; got {current.state!r}")
    if round_policy == "same-round":
        new_round = current.round
    elif round_policy == "next-round":
        if current.round + 1 > current.max_rounds:
            raise OwnerTransitionError(
                f"next-round would exceed max_rounds={current.max_rounds}")
        new_round = current.round + 1
    else:
        raise OwnerTransitionError(
            f"round_policy must be 'same-round'|'next-round'; got {round_policy!r}")
    control = _new_control(
        current, state=wc.STATE_READY, revision=current.revision + 1,
        round=new_round, dispatch_id=uuid.uuid4().hex, mode=wc.MODE_RESUME,
        correction=None)
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_fresh_recovery(body: str,
                           expected: ExpectedAuthority) -> PreparedMutation:
    """#2649: ``blocked|needs-decision`` pre-delivery failure -> ready/fresh.

    A generation whose latest current-dispatch Result is ``failed-mechanical``
    from BEFORE any delivery carrier existed (no canonical branch, no Claim,
    no open PR, no docs mutation) can never be recovered by ordinary
    ``resume``: the frozen resolver requires ``mode!=fresh`` generations to
    carry a proven delivery branch.  This transition restarts the SAME
    semantic round as a brand-new fresh generation::

        ready / SAME round / NEW dispatch / mode=fresh / correction=None

    Body-level eligibility (state blocked|needs-decision) is proven here;
    the live pre-delivery evidence (exactly-one current-dispatch
    ``failed-mechanical`` Result with claimed=false / no PR / no docs, zero
    current-dispatch Claim, zero open delivery PR, absent canonical branch)
    is proven by the adapter BEFORE this prepare runs.  Old Results, Claims
    and dispositions stay append-only and never bind the new dispatch.
    ``work_goal_id``, ``package_id``, ``dependencies``, ``executor_profile``
    and ``owner_gate`` are carried over unchanged (no recovery overrides).
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError(
            "fresh-recovery requires an existing Work Control")
    if current.state not in wc.DECISION_SOURCES:
        raise OwnerTransitionError(
            f"fresh-recovery requires blocked|needs-decision; "
            f"got {current.state!r}")
    control = _new_control(
        current, state=wc.STATE_READY, revision=current.revision + 1,
        round=current.round, dispatch_id=uuid.uuid4().hex,
        mode=wc.MODE_FRESH, correction=None)
    if control.round != current.round:
        raise OwnerTransitionError(
            "fresh-recovery must keep the same semantic round")
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def require_correction_dispatch_before_mutation(
        control: wc.WorkControlV2, results: list[dict] | None) -> None:
    """#2672 R3: fail-closed BEFORE granting further source mutation.

    A generation already consumed by an immutable ``waiting-review`` Result
    must never be re-granted for source mutation through an Owner transition
    (e.g. ``resume``) without the legal correction/rebind provenance
    (``mode=correction`` + exact binding). Deterministic machine reason:
    ``B-CORRECTION-DISPATCH-REQUIRED``. Failed-mechanical generations keep
    their existing legal paths (fresh-recovery / resume with branch facts).
    """
    if control.mode == wc.MODE_CORRECTION and control.correction:
        return
    if not results:
        return
    import native_v2_result as nvr  # local: keeps the owner import surface frozen

    result, _conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if result is not None and str(result.get("status")) == wc.RESULT_WAITING_REVIEW:
        raise OwnerTransitionError(
            "B-CORRECTION-DISPATCH-REQUIRED: current dispatch already carries "
            "an immutable waiting-review Result; source mutation requires the "
            "legal correction/new-dispatch transition first")


def prepare_result_rebind(body: str, expected: ExpectedAuthority, *,
                          pr: int, reviewed_head: str,
                          instruction_ref: str) -> PreparedMutation:
    """#2672 R1: Owner-only exact-head evidence rebind (lifecycle closure).

    blocked|needs-decision + a consumed immutable waiting-review Result on the
    current dispatch -> ready with EXACTLY ONE new dispatch generation while
    preserving the same semantic round and every bounded field
    (work_goal/package/dependencies/executor/priority/route/owner_gate/
    base_policy/max_rounds). The rebind provenance rides the existing
    ``correction`` metadata with ``mode=correction`` so the new generation is
    mechanically distinguishable from implementation execution without adding
    any Work Control state/field. Unlike prepare_correction this never
    increments the material round and never relaxes its max-rounds semantics;
    it never creates a Claim.
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError(
            "result-rebind requires an existing Work Control")
    if current.state not in wc.DECISION_SOURCES:
        raise OwnerTransitionError(
            f"result-rebind requires blocked|needs-decision; "
            f"got {current.state!r}")
    head = str(reviewed_head or "").strip().lower()
    if (not isinstance(pr, int) or pr <= 0
            or len(head) != 40
            or any(ch not in "0123456789abcdef" for ch in head)
            or not str(instruction_ref or "").strip()):
        raise OwnerTransitionError(
            "result-rebind requires exact pr/reviewed_head/instruction_ref")
    control = _new_control(
        current, state=wc.STATE_READY, revision=current.revision + 1,
        round=current.round, dispatch_id=uuid.uuid4().hex,
        mode=wc.MODE_CORRECTION,
        correction={"pr": int(pr), "reviewed_head": head,
                    "instruction_ref": "result-rebind:" +
                    str(instruction_ref).strip()})
    if control.round != current.round:
        raise OwnerTransitionError(
            "result-rebind must keep the same semantic round")
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_cancelled(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """any non-terminal -> cancelled (immutable terminal)."""
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("cancel requires an existing Work Control")
    _require_non_terminal(current)
    control = _new_control(current, state=wc.STATE_CANCELLED,
                           revision=current.revision + 1, correction=None)
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_superseded(body: str, expected: ExpectedAuthority, *,
                       successor_issue: int | None) -> PreparedMutation:
    """any non-terminal -> superseded with a REQUIRED successor pointer."""
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("supersede requires an existing Work Control")
    _require_non_terminal(current)
    if not isinstance(successor_issue, int) or successor_issue <= 0:
        raise OwnerTransitionError(
            "superseded requires an explicit successor_issue pointer")
    control = _new_control(current, state=wc.STATE_SUPERSEDED,
                           revision=current.revision + 1, correction=None)
    control = replace(control, dependencies={
        **control.dependencies, "successor_issue": [int(successor_issue)]})
    problem = wc._validate(control)
    if problem:
        raise OwnerTransitionError(f"desired WC invalid: {problem}")
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_correction(body: str, expected: ExpectedAuthority, *,
                       pr: int, reviewed_head: str,
                       instruction_ref: str) -> PreparedMutation:
    """RB-04: correction generation (revision+1/round+1<=max, new dispatch,
    SAME-PR reviewed-head binding).

    Authorization facts (exact waiting-review Result + Review/Disposition
    FAIL) are proven by the production adapter BEFORE calling this; this
    method only proves the transition itself is legal.
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("correction requires an existing Work Control")
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError(
            f"correction requires state=ready; got {current.state!r}")
    if current.round + 1 > current.max_rounds:
        raise OwnerTransitionError(
            f"correction would exceed max_rounds={current.max_rounds}")
    head = str(reviewed_head or "").lower()
    if not isinstance(pr, int) or pr <= 0 \
            or not wc._SHA_RE.fullmatch(head) \
            or not str(instruction_ref or "").strip():
        raise OwnerTransitionError(
            "correction requires exact pr/reviewed_head/instruction_ref")
    control = _new_control(
        current, revision=current.revision + 1, round=current.round + 1,
        dispatch_id=uuid.uuid4().hex, mode=wc.MODE_CORRECTION,
        correction={"pr": int(pr), "reviewed_head": head,
                    "instruction_ref": str(instruction_ref).strip()})
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def _sync_static_max_rounds(body: str, old_max: int, new_max: int) -> str:
    """#2678 R2: synchronize the Issue static ``Max Rounds:`` marker.

    The static task contract must never drift from Work Control. Only the
    proven old value is rewritten, and only when it appears exactly once.
    """
    pattern = re.compile(
        r"(?im)^(?P<key>[ \t]*[Mm]ax[ _-]?[Rr]ounds[ \t]*:[ \t]*)"
        + re.escape(str(int(old_max))) + r"[ \t]*$")
    matches = list(pattern.finditer(body))
    if len(matches) != 1:
        raise OwnerTransitionError(
            "static Max Rounds marker must appear exactly once with the proven "
            f"old value {int(old_max)}; found {len(matches)}")
    return pattern.sub(lambda m: f"{m.group('key')}{int(new_max)}", body, count=1)


def prepare_convergence_correction(body: str, expected: ExpectedAuthority, *,
                                   pr: int, reviewed_head: str,
                                   instruction_ref: str) -> PreparedMutation:
    """#2678 R2: Owner-only Convergence reauthorization at ``round == max``.

    NOT a reset: the Work Goal/lineage/counters are preserved and extended by
    exactly one authorized round.  Authorization evidence (exact
    waiting-review Result at max + exactly one non-conflicting Convergence
    replan disposition + live PR head equality) is proven by the production
    adapter BEFORE this runs; this method proves only the transition itself:

    - source state ``blocked|needs-decision``;
    - ``current.round == current.max_rounds`` (otherwise ordinary
      ``correction`` is the legal path);
    - ``revision+1``, ``round+1``, ``max_rounds+1``, NEW dispatch,
      ``mode=correction``, same-PR reviewed-head binding;
    - static ``Max Rounds:`` marker synchronized to the new authorized cap.
    """
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError(
            "convergence-correction requires an existing Work Control")
    if current.state not in wc.DECISION_SOURCES:
        raise OwnerTransitionError(
            "convergence-correction requires blocked|needs-decision; got "
            f"{current.state!r}")
    if int(current.round) != int(current.max_rounds):
        raise OwnerTransitionError(
            "convergence-correction requires round == max_rounds; got "
            f"round={current.round} max_rounds={current.max_rounds}")
    head = str(reviewed_head or "").lower()
    if not isinstance(pr, int) or pr <= 0 \
            or not wc._SHA_RE.fullmatch(head) \
            or not str(instruction_ref or "").strip():
        raise OwnerTransitionError(
            "convergence-correction requires exact "
            "pr/reviewed_head/instruction_ref")
    control = _new_control(
        current, state=wc.STATE_READY, revision=current.revision + 1,
        round=current.round + 1, max_rounds=current.max_rounds + 1,
        dispatch_id=uuid.uuid4().hex, mode=wc.MODE_CORRECTION,
        correction={"pr": int(pr), "reviewed_head": head,
                    "instruction_ref": str(instruction_ref).strip()})
    new_body = replace_control_block(body, control, allow_absent=False)
    new_body = _sync_static_max_rounds(new_body, current.max_rounds,
                                       control.max_rounds)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_completed(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """RB-05: ready -> completed (terminal), ONLY after the production
    adapter proves the exact evidence chain (Result + Acceptance PASS +
    merged PR/head/main ancestry + Task Evaluation). Terminal freeze kept:
    completed can never reopen."""
    current = assert_expected_authority(body, expected)
    if current is None:
        raise OwnerTransitionError("completion requires an existing Work Control")
    if current.is_terminal():
        raise OwnerTransitionError(
            f"terminal state {current.state!r} is immutable")
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError(
            f"completion requires state=ready; got {current.state!r}")
    control = _new_control(current, state=wc.STATE_COMPLETED,
                           mode=wc.MODE_COMPLETED, revision=current.revision + 1,
                           correction=None)
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))
