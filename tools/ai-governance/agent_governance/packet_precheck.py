"""#2673 R1/R3/R4: PACKET_EXECUTABLE_PRECHECK (machine-decidable, fail-closed).

Pure decision layer: every predicate is derived from already-collected facts,
never from free text, and never mutates anything.  The Owner phase ends with a
PASS here; Developer mutation authority begins only after an exact-current
PASS **and** an ordinary Claim/session reaching EXECUTE (R5).
"""
from __future__ import annotations

from typing import Any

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

EXECUTABLE_STATES = frozenset({"ready"})
DECISION_SOURCES = frozenset({"blocked", "needs-decision"})
EXECUTABLE_OWNER_GATES = frozenset({"not-required", "approved"})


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

    # R4: a pre-Claim failed-mechanical Result is append-only evidence and
    # routes Owner-side; it must never be treated as a material retry.
    current = [r for r in (results or ())
               if str((r or {}).get("dispatch_id") or "")
               == str(getattr(control, "dispatch_id", "") or "")]
    for r in current:
        status = str((r or {}).get("status") or "")
        if status == "failed-mechanical":
            claimed = (r.get("evidence") or {}).get("claimed")
            if claimed is False:
                return fail(CODE_FAILED_MECHANICAL, "result.status",
                            ACTION_OWNER_RECOVERY)

    # R2: exact PR discovery must be unambiguous before ancestry is trusted.
    if not pr_facts_readable:
        return fail(CODE_PR_CONFLICT, "open_prs", ACTION_OWNER_RECOVERY)
    open_prs = tuple(open_prs or ())
    if len(open_prs) > 1:
        return fail(CODE_PR_CONFLICT, "open_prs(count>1)",
                    ACTION_OWNER_RECOVERY)

    # R3: correction generation exact-bound to reviewed head R while main is
    # no longer an ancestor of R is a pre-Claim contradiction.
    correction = getattr(control, "correction", None) or {}
    reviewed = str(correction.get("reviewed_head") or "").lower()
    if str(getattr(control, "mode", "") or "") == "correction" and reviewed:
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
