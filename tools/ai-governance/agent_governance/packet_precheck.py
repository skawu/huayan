"""#2673 R1/R3/R4: PACKET_EXECUTABLE_PRECHECK (machine-decidable, fail-closed).

Pure decision layer: every predicate is derived from already-collected facts,
never from free text, and never mutates anything.  The Owner phase ends with a
PASS here; Developer mutation authority begins only after an exact-current
PASS **and** an ordinary Claim/session reaching EXECUTE (R5).
"""
from __future__ import annotations

from typing import Any

from agent_governance import work_control_v2 as wc

# Stable machine codes (frozen evidence surface; append-only).
CODE_OK = "PACKET-OK"
CODE_STATIC_MISMATCH = "PACKET-STATIC-MISMATCH"
CODE_OWNER_GATE = "PACKET-OWNER-GATE-NONEXECUTABLE"
CODE_ADMISSION = "PACKET-ADMISSION-MISMATCH"
CODE_WC_STATE = "PACKET-WC-STATE-NONEXECUTABLE"
CODE_RESULT_IMMUTABLE = "PACKET-RESULT-IMMUTABLE-CONFLICT"
CODE_PR_CONFLICT = "PACKET-PR-DISCOVERY-CONFLICT"
CODE_ANCESTRY = "PACKET-ANCESTRY-UNRESOLVED"
CODE_CORRECTION_DRIFT = "PACKET-CORRECTION-MAIN-DRIFT"
CODE_FAILED_MECHANICAL = "PACKET-FAILED-MECHANICAL-OWNER-RECOVERY"

# Legal, machine-decidable next actions (never "Developer fix it").
ACTION_EXECUTE = "developer: ordinary Claim"
ACTION_OWNER_RECOVERY = "owner: decision-source transition"
ACTION_CORRECTION_DRIFT = (
    "owner: block -> canonical branch sync to latest main -> "
    "resume same-round (new dispatch) -> ordinary Claim"
)

#: #2686: these predicates consume the ONE canonical state/gate surface from
#: ``agent_governance.work_control_v2``; the precheck must never restate the
#: legal state values (adapters may not redefine state legality).
EXECUTABLE_STATES = frozenset({wc.STATE_READY})
DECISION_SOURCES = frozenset(wc.DECISION_SOURCES)
EXECUTABLE_OWNER_GATES = frozenset(wc.EXECUTABLE_GATES)


class PacketPrecheckResult(dict):
    pass


def evaluate_packet_executable(*, static_readable: bool, static_ok: bool,
                               static_failed_field: str = "",
                               admission_ok: bool = True,
                               control: Any = None,
                               results: Any = (),
                               pr_facts_readable: bool = True,
                               open_prs: Any = (),
                               canonical_branch: str = "",
                               ancestry_readable: bool = True,
                               ancestry_proven: bool = False,
                               main_ancestor_of_reviewed_head: bool | None = None,
                               ) -> dict:
    """Return structured machine evidence for one Owner packet.

    Always includes ``packet_executable``, ``machine_code``,
    ``failed_field`` and ``allowed_next_action``.
    """
    def fail(code: str, field: str, action: str) -> dict:
        return {"packet_executable": False, "machine_code": code,
                "failed_field": field, "allowed_next_action": action}

    if not static_readable or not static_ok:
        return fail(CODE_STATIC_MISMATCH,
                    static_failed_field or "static-contract",
                    ACTION_OWNER_RECOVERY)
    if not admission_ok:
        return fail(CODE_ADMISSION, "project/native-admission",
                    ACTION_OWNER_RECOVERY)
    if control is None:
        return fail(CODE_WC_STATE, "work-control", ACTION_OWNER_RECOVERY)

    if str(getattr(control, "owner_gate", "") or "") \
            not in EXECUTABLE_OWNER_GATES:
        return fail(CODE_OWNER_GATE, "owner_gate", ACTION_OWNER_RECOVERY)

    state = str(getattr(control, "state", "") or "")
    if state in DECISION_SOURCES:
        return fail(CODE_WC_STATE, "work-control.state", ACTION_OWNER_RECOVERY)
    if state not in EXECUTABLE_STATES:
        return fail(CODE_WC_STATE, "work-control.state", ACTION_OWNER_RECOVERY)

    # R4/R1-2: an immutable Result already bound to the current dispatch is
    # append-only evidence.  A pre-Claim failed-mechanical (claimed=false)
    # routes Owner-side recovery; an immutable waiting-review/different Result
    # with no legal correction/new generation is a deterministic
    # CODE_RESULT_IMMUTABLE rejection.  Neither may be treated as a material
    # retry, overwritten or rebound.
    current = [r for r in (results or ())
               if str((r or {}).get("dispatch_id") or "")
               == str(getattr(control, "dispatch_id", "") or "")]
    for r in current:
        status = str((r or {}).get("status") or "")
        if status == wc.RESULT_FAILED_MECHANICAL:
            # Append-only failed-mechanical evidence routes Owner-side recovery
            # and must never be treated as a material retry (R4).
            return fail(CODE_FAILED_MECHANICAL, "result.status",
                        ACTION_OWNER_RECOVERY)
        # Any other immutable Result already bound to the current dispatch
        # (e.g. a waiting-review Result awaiting Owner acceptance) with no
        # legal correction/new generation is a deterministic immutable
        # conflict: Developer may not overwrite, retry or bind a second
        # Result generation (R1-2, CODE_RESULT_IMMUTABLE).
        return fail(CODE_RESULT_IMMUTABLE, "result.status",
                    ACTION_OWNER_RECOVERY)

    # R2 / blocker 3 (review 5603181888): the EXACT delivery PR collector keeps
    # the complete duplicate set so ``work_control_v2.resolve()`` remains the
    # semantic owner of ``B-PR-DUPLICATE``, but the PACKET_EXECUTABLE_PRECHECK
    # must CONSUME that composition and report the packet NON-executable.  It
    # must never issue positive ``packet_executable=true`` evidence for a packet
    # the canonical resolver deterministically blocks.
    if not pr_facts_readable:
        return fail(CODE_PR_CONFLICT, "open_prs", ACTION_OWNER_RECOVERY)
    open_prs = tuple(open_prs or ())
    if len(open_prs) > 1:
        # Duplicate exact delivery PRs => the packet is not executable; the
        # resolver owns the canonical ``B-PR-DUPLICATE`` code/evidence.
        return fail(CODE_PR_CONFLICT, "open_prs(duplicate exact)",
                    ACTION_OWNER_RECOVERY)

    # R3: correction generation exact-bound to reviewed head R while main is
    # no longer an ancestor of R is a pre-Claim contradiction.
    correction = getattr(control, "correction", None) or {}
    reviewed = str(correction.get("reviewed_head") or "").lower()
    if str(getattr(control, "mode", "") or "") == wc.MODE_CORRECTION and reviewed:
        if main_ancestor_of_reviewed_head is False:
            return fail(CODE_CORRECTION_DRIFT,
                        "correction.reviewed_head/ancestry",
                        ACTION_CORRECTION_DRIFT)
    if open_prs:
        if not ancestry_readable:
            return fail(CODE_ANCESTRY, "ancestry",
                        ACTION_CORRECTION_DRIFT)
        if not ancestry_proven:
            return fail(CODE_ANCESTRY, "ancestry",
                        ACTION_CORRECTION_DRIFT)

    return {"packet_executable": True, "machine_code": CODE_OK,
            "failed_field": "", "allowed_next_action": ACTION_EXECUTE}
