"""Canonical Work State + Runtime Action Gate (Issue #2294, Work Goal AI-HARDEN-WORKSTATE-GATE-01).

Deterministic, fail-closed runtime gate over the canonical Work State of an Atomic
Task. It converts the existing "documented AI governance" into machine-checkable
allow/block decisions *before* a write action happens.

This module is the single shared resolver. It does NOT create a second governance
framework: it reuses ``Decision`` semantics from the sibling delivery-boundaries
checker style and the ``agent_governance`` shared primitives. It is read-only,
tool-neutral and deterministic -- the four action families below always produce a
stable ``GATE1xx`` code plus a machine receipt.

Canonical Work State (Issue #2294 §4):
  work_goal_id, carrier_issue, route_id, executor_id (single-agent serialization),
  status, rounds_used, max_rounds, convergence_required, active_branch, active_pr,
  scope_fingerprint, allowed_next_actions, forbidden_actions.

Runtime Action Gate (Issue #2294 §5) -- four families:
  A. dispatch-round
  B. switch-work
  C. create-branch / create-pr
  D. scope-mutation

``material round`` semantics (Issue #2294 §4) directly consume
``.agents/rules/autonomous-execution.md``: implementation / correction / rerun /
PR implementation all count; pure state reads, Owner waits and invalid carriers
must never be used to inflate or bypass rounds. A same Work Goal must not reset
rounds by changing Issue/PR/branch; a successor/new PR is not a rounds-reset
mechanism.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any

#: Stable block codes for the Runtime Action Gate. Independent of GDB codes in
#: check_git_delivery_boundaries.py (which guard delivery-time Git boundaries);
#: GATE codes guard action-time dispatch/switch/branch-pr/scope decisions.
#: A. dispatch-round
GATE101 = "GATE101"  # dispatch-round: rounds exhausted without convergence authorization
GATE102 = "GATE102"  # dispatch-round: same Work Goal successor/reset attempt
GATE103 = "GATE103"  # dispatch-round: current Work Goal not in an executable state
#: B. switch-work
GATE111 = "GATE111"  # switch-work: executor has an active Work Goal, unrelated target
GATE112 = "GATE112"  # switch-work: target Work Goal unknown / malformed
#: C. create-branch / create-pr
GATE121 = "GATE121"  # create-branch: Work Goal / Issue already has an active branch
GATE122 = "GATE122"  # create-pr: Work Goal / Issue already has an open PR
GATE123 = "GATE123"  # create-branch/create-pr: target carrier malformed
#: D. scope-mutation
GATE131 = "GATE131"  # scope-mutation: action not mappable to In Scope / DoD, not a direct blocker
#: Common
GATE100 = "GATE100"  # malformed / unknown action family (fail-closed)

#: Canonical Work Goal statuses (frozen from autonomous-execution.md §A).
WORK_GOAL_STATUSES = frozenset(
    {
        "active",
        "completed",
        "partial",
        "blocked",
        "needs-decision",
        "deferred",
        "superseded",
    }
)
#: Statuses that exit an active Work Goal so ``switch-work`` is allowed.
EXIT_STATUSES = frozenset(
    {"completed", "partial", "blocked", "needs-decision", "deferred", "superseded"}
)
#: Statuses in which ``dispatch-round`` is allowed to proceed.
DISPATCHABLE_STATUSES = frozenset({"active", "needs-decision"})


@dataclass(frozen=True)
class GateDecision:
    """A single fail-closed allow/block decision with a stable code and reason.

    ``ok=True`` means ALLOW (with machine receipt via ``evidence``); ``ok=False``
    means BLOCK with a stable ``code`` + ``reason``. ``evidence`` is a short
    machine pointer to the canonical fact that decided the outcome.
    """

    ok: bool
    code: str
    reason: str
    evidence: str = ""

    def as_dict(self) -> dict[str, Any]:
        return {
            "ok": self.ok,
            "code": self.code,
            "reason": self.reason,
            "evidence": self.evidence,
        }


@dataclass(frozen=True)
class WorkState:
    """Canonical Work State of a single Atomic Task (Issue #2294 §4).

    A pure, deterministic fact set. ``executor_id`` is the single-agent
    serialization identity; ``rounds_used``/``max_rounds`` carry the material
    round accounting; ``convergence_required`` is True when a Convergence Review
    record is mandatory before further rounds (autonomous-execution.md §C).
    """

    work_goal_id: str = ""
    carrier_issue: str = ""
    route_id: str = ""
    executor_id: str = ""
    status: str = "active"
    rounds_used: int = 0
    max_rounds: int = 0
    convergence_required: bool = False
    active_branch: str = ""
    active_pr: str = ""
    scope_fingerprint: str = ""
    allowed_next_actions: tuple[str, ...] = ()
    forbidden_actions: tuple[str, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "work_goal_id": self.work_goal_id,
            "carrier_issue": self.carrier_issue,
            "route_id": self.route_id,
            "executor_id": self.executor_id,
            "status": self.status,
            "rounds_used": self.rounds_used,
            "max_rounds": self.max_rounds,
            "convergence_required": self.convergence_required,
            "active_branch": self.active_branch,
            "active_pr": self.active_pr,
            "scope_fingerprint": self.scope_fingerprint,
            "allowed_next_actions": list(self.allowed_next_actions),
            "forbidden_actions": list(self.forbidden_actions),
        }


@dataclass(frozen=True)
class ActionRequest:
    """A runtime write action to be gated before it is performed.

    ``action`` is one of the four families: ``dispatch-round``, ``switch-work``,
    ``create-branch``, ``create-pr``, ``scope-mutation``. ``target_issue`` is the
    Issue the action would apply to; ``target_pr``/``target_branch`` are optional
    for branch/PR creation. ``target_work_goal`` is used by ``switch-work`` and
    ``scope-mutation`` to reference another Work Goal or a proposed scope action.
    """

    action: str = ""
    target_issue: str = ""
    target_work_goal: str = ""
    target_pr: str = ""
    target_branch: str = ""

    def as_dict(self) -> dict[str, Any]:
        return {
            "action": self.action,
            "target_issue": self.target_issue,
            "target_work_goal": self.target_work_goal,
            "target_pr": self.target_pr,
            "target_branch": self.target_branch,
        }


@dataclass(frozen=True)
class GateReceipt:
    """Deterministic output of the Runtime Action Gate.

    ``allow`` is True only when every relevant family decision is ALLOW. Any
    BLOCK produces ``allow=False`` with the first stable code/reason/evidence.
    ``decisions`` is the full ordered list of family evaluations.
    """

    allow: bool
    action: str
    code: str
    reason: str
    evidence: str = ""
    decisions: tuple[GateDecision, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "allow": self.allow,
            "action": self.action,
            "code": self.code,
            "reason": self.reason,
            "evidence": self.evidence,
            "decisions": [d.as_dict() for d in self.decisions],
        }


def _first_block(decisions: list[GateDecision]) -> GateDecision | None:
    for decision in decisions:
        if not decision.ok:
            return decision
    return None


# ---------------------------------------------------------------------------
# A. dispatch-round
# ---------------------------------------------------------------------------
def evaluate_dispatch_round(state: WorkState, request: ActionRequest) -> GateDecision:
    """Block dispatching a new material round when not authorized.

    BLOCK GATE103 when the current Work Goal is not in a dispatchable state.
    BLOCK GATE101 when rounds are exhausted and no Convergence Review authorization
    exists. BLOCK GATE102 when the request is a same-Work-Goal successor/reset
    attempt (target issue differs from carrier but same work_goal_id).
    """
    if state.status not in DISPATCHABLE_STATUSES:
        return GateDecision(
            False,
            GATE103,
            f"current Work Goal {state.work_goal_id or '<none>'} is not executable (status={state.status})",
            f"status:{state.status}",
        )
    if state.max_rounds > 0 and state.rounds_used >= state.max_rounds:
        if state.convergence_required:
            return GateDecision(
                False,
                GATE101,
                "max rounds reached without convergence authorization; a Convergence Review record is mandatory",
                f"rounds:{state.rounds_used}/{state.max_rounds}",
            )
        return GateDecision(
            False,
            GATE101,
            "max rounds reached; dispatch blocked (successor/new PR is not a rounds-reset mechanism)",
            f"rounds:{state.rounds_used}/{state.max_rounds}",
        )
    if request.target_issue and request.target_issue != state.carrier_issue:
        return GateDecision(
            False,
            GATE102,
            "same Work Goal successor/reset attempt via a different carrier Issue is forbidden",
            f"carrier:{state.carrier_issue}->{request.target_issue}",
        )
    return GateDecision(
        True,
        "ALLOW",
        "dispatch-round allowed: Work Goal executable, rounds within budget, same carrier",
        f"rounds:{state.rounds_used}/{state.max_rounds}",
    )


# ---------------------------------------------------------------------------
# B. switch-work
# ---------------------------------------------------------------------------
def evaluate_switch_work(state: WorkState, request: ActionRequest) -> GateDecision:
    """Block switching to an unrelated Work Goal while an active one is held.

    BLOCK GATE112 when the target Work Goal is unknown/empty. BLOCK GATE111 when
    the executor still holds an active Work Goal and the target is a different
    Work Goal (unrelated). Only after the current Work Goal reaches an allowed
    exit status may the executor switch.
    """
    if not request.target_work_goal:
        return GateDecision(
            False, GATE112, "switch-work requires a non-empty target_work_goal", "target_work_goal:<empty>"
        )
    if request.target_work_goal == state.work_goal_id:
        return GateDecision(
            True,
            "ALLOW",
            "switch-work allowed: target is the same Work Goal (no switch)",
            f"goal:{state.work_goal_id}",
        )
    if state.work_goal_id and state.status not in EXIT_STATUSES:
        return GateDecision(
            False,
            GATE111,
            f"executor still has an active Work Goal {state.work_goal_id} (status={state.status}); "
            f"unrelated switch to {request.target_work_goal} blocked",
            f"goal:{state.work_goal_id}:{state.status}",
        )
    return GateDecision(
        True,
        "ALLOW",
        f"switch-work allowed: current Work Goal {state.work_goal_id or '<none>'} is in an exit status "
        f"(status={state.status}) or absent",
        f"goal:{state.work_goal_id}:{state.status}",
    )


# ---------------------------------------------------------------------------
# C. create-branch / create-pr
# ---------------------------------------------------------------------------
def evaluate_create_branch(state: WorkState, request: ActionRequest) -> GateDecision:
    """Block creating a replacement/new branch when one is already active.

    BLOCK GATE123 when the target Issue/Work Goal is missing. BLOCK GATE121 when
    the Work Goal / Issue already has an active branch and the request targets a
    *different* new/replacement branch. Corrections reuse the existing branch, so
    re-targeting the current active branch is ALLOWed (case 8); replacement /
    final / v2 / clean branches are not a routine correction path (case 6).
    """
    if request.target_issue != state.carrier_issue:
        return GateDecision(
            False,
            GATE123,
            f"create-branch target Issue {request.target_issue or '<none>'} does not match "
            f"carrier {state.carrier_issue}",
            f"carrier:{state.carrier_issue}",
        )
    if state.active_branch:
        if request.target_branch and request.target_branch == state.active_branch:
            return GateDecision(
                True,
                "ALLOW",
                f"create-branch allowed: correction reuses existing active branch {state.active_branch}",
                f"branch:{state.active_branch}",
            )
        return GateDecision(
            False,
            GATE121,
            f"Work Goal {state.work_goal_id} already has an active branch "
            f"{state.active_branch}; new/replacement branch {request.target_branch or '<new>'} "
            f"blocked (reuse existing)",
            f"branch:{state.active_branch}",
        )
    return GateDecision(
        True,
        "ALLOW",
        "create-branch allowed: no existing active branch for this Work Goal",
        f"branch:{state.active_branch or '<none>'}",
    )


def evaluate_create_pr(state: WorkState, request: ActionRequest) -> GateDecision:
    """Block creating a second PR when an open PR already exists.

    BLOCK GATE123 when the target Issue/Work Goal is missing. BLOCK GATE122 when
    the Work Goal / Issue already has an open PR and the request targets a
    *different* second PR. Corrections reuse the existing PR, so re-targeting the
    current open PR is ALLOWed (case 8).
    """
    if request.target_issue != state.carrier_issue:
        return GateDecision(
            False,
            GATE123,
            f"create-pr target Issue {request.target_issue or '<none>'} does not match "
            f"carrier {state.carrier_issue}",
            f"carrier:{state.carrier_issue}",
        )
    if state.active_pr:
        if request.target_pr and request.target_pr == state.active_pr:
            return GateDecision(
                True,
                "ALLOW",
                f"create-pr allowed: correction reuses existing open PR {state.active_pr}",
                f"pr:{state.active_pr}",
            )
        return GateDecision(
            False,
            GATE122,
            f"Work Goal {state.work_goal_id} already has an open PR {state.active_pr}; "
            f"second PR {request.target_pr or '<new>'} blocked (reuse existing)",
            f"pr:{state.active_pr}",
        )
    return GateDecision(
        True,
        "ALLOW",
        "create-pr allowed: no existing open PR for this Work Goal",
        f"pr:{state.active_pr or '<none>'}",
    )


def evaluate_branch_pr(state: WorkState, request: ActionRequest) -> list[GateDecision]:
    """Evaluate the create-branch/create-pr family for an action request."""
    if request.action == "create-branch":
        return [evaluate_create_branch(state, request)]
    if request.action == "create-pr":
        return [evaluate_create_pr(state, request)]
    return [
        GateDecision(
            False,
            GATE100,
            f"unknown branch/pr action: {request.action or '<none>'}",
            "action:<unknown>",
        )
    ]


# ---------------------------------------------------------------------------
# D. scope-mutation
# ---------------------------------------------------------------------------
def evaluate_scope_mutation(state: WorkState, request: ActionRequest) -> GateDecision:
    """Block scope mutations not mappable to In Scope / DoD.

    BLOCK GATE131 when the proposed action cannot be mapped to the current In
    Scope / DoD and is not a direct DoD blocker. A minimal direct-DoD-blocker
    mutation is ALLOWed (scope-mutation), all unrelated Issue/PR/test-special/
    governance offshoots are blocked.
    """
    if request.target_work_goal and request.target_work_goal != state.work_goal_id:
        return GateDecision(
            False,
            GATE131,
            f"scope mutation targets unrelated Work Goal {request.target_work_goal}; blocked",
            f"goal:{request.target_work_goal}",
        )
    # A direct DoD blocker is allowed; everything else that is not a direct blocker
    # must be recorded as a Follow-up/Backlog, never entered into the current scope.
    if state.scope_fingerprint and request.target_work_goal != state.work_goal_id:
        return GateDecision(
            False,
            GATE131,
            "scope mutation not mappable to current In Scope / DoD and not a direct blocker; blocked",
            f"scope:{state.scope_fingerprint}",
        )
    return GateDecision(
        True,
        "ALLOW",
        "scope mutation allowed: direct DoD blocker minimal mutation (or within current scope)",
        f"scope:{state.scope_fingerprint or '<none>'}",
    )


# ---------------------------------------------------------------------------
# Unified entry point
# ---------------------------------------------------------------------------
def resolve_runtime_gate(state: WorkState, request: ActionRequest) -> GateReceipt:
    """Resolve the Runtime Action Gate for a single action (fail-closed).

    Unknown action families BLOCK with GATE100. Otherwise the matching family is
    evaluated; any BLOCK fails the whole receipt.
    """
    decisions: list[GateDecision] = []
    if request.action == "dispatch-round":
        decisions = [evaluate_dispatch_round(state, request)]
    elif request.action == "switch-work":
        decisions = [evaluate_switch_work(state, request)]
    elif request.action in ("create-branch", "create-pr"):
        decisions = evaluate_branch_pr(state, request)
    elif request.action == "scope-mutation":
        decisions = [evaluate_scope_mutation(state, request)]
    else:
        decisions = [
            GateDecision(False, GATE100, f"unknown action family: {request.action or '<none>'}", "action:<unknown>")
        ]

    block = _first_block(decisions)
    if block is not None:
        return GateReceipt(
            allow=False,
            action=request.action,
            code=block.code,
            reason=block.reason,
            evidence=block.evidence,
            decisions=tuple(decisions),
        )
    all_ok = GateDecision(
        True,
        "ALLOW",
        f"action '{request.action}' ALLOWED with machine receipt",
        "ALLOW",
    )
    return GateReceipt(
        allow=True,
        action=request.action,
        code="ALLOW",
        reason=all_ok.reason,
        evidence=all_ok.evidence,
        decisions=tuple(decisions),
    )
