#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Single Owner cycle over the canonical ADS dispatcher.

This module contains no queue, claim store, Result store, scheduler, daemon,
or Local-Agent lifecycle.  It only sequences fresh Owner reads, exact Result
validation, capacity release, and one existing dispatcher publication.
"""
from __future__ import annotations

from dataclasses import dataclass, replace
from time import monotonic
from typing import Any, Callable, Mapping

import owner_dispatcher as dispatcher
import owner_dispatcher_orchestrator as orchestrator


DISPATCHED = "DISPATCHED"
DISPATCH_REQUEST_REQUIRED = "DISPATCH_REQUEST_REQUIRED"
TASK_POOL_DRAINED = "TASK_POOL_DRAINED"
OWNER_DECISION_REQUIRED = "OWNER_DECISION_REQUIRED"
WAITING_EXTERNAL_CAPABILITY = "WAITING_EXTERNAL_CAPABILITY"
WAITING_REVIEW = dispatcher.WAITING_REVIEW
WAITING_DEPENDENCY = dispatcher.WAITING_DEPENDENCY
WAITING_WRITER = dispatcher.WAITING_WRITER
WAITING_CONFLICT = dispatcher.WAITING_CONFLICT
HARD_FAIL_CLOSED = "HARD_FAIL_CLOSED"
SAME_EPOCH_WRITER_LIVE = "SAME_EPOCH_WRITER_LIVE"
DUPLICATE_TERMINAL_RESULT = "DUPLICATE_TERMINAL_RESULT"
DUPLICATE_AUTHORITY = "DUPLICATE_AUTHORITY"
DUPLICATE_SUCCESSOR_ATTEMPT = "DUPLICATE_SUCCESSOR_ATTEMPT"
REENTRANT_WAKEUP_AMBIGUOUS = "REENTRANT_WAKEUP_AMBIGUOUS"
REENTRANT_WAKEUP_COALESCED = "REENTRANT_WAKEUP_COALESCED"

TERMINAL_RESULT_STATUSES = frozenset({"completed", "failed", "blocked", "cancelled"})


class OwnerCycleError(RuntimeError):
    """Fail-closed Owner-cycle contract violation."""


@dataclass(frozen=True)
class ResultIdentity:
    writer_id: str
    workspace_id: str
    lease_id: str
    generation: int


@dataclass(frozen=True)
class TerminalResult:
    status: str
    identity: ResultIdentity
    result_id: str = ""
    consumed: bool = False
    hard_failed: bool = False



@dataclass(frozen=True)
class ResultConsumptionReadback:
    """Canonical Store/CAS readback proving one Result was consumed."""

    identity: ResultIdentity
    consumed: bool


@dataclass(frozen=True)
class ClaimRequest:
    """Stable Local claim request; it carries no lease or task binding."""

    request_id: str
    writer_id: str
    workspace_id: str

    def validate(self) -> None:
        if not self.request_id.strip() or not self.writer_id.strip() or not self.workspace_id.strip():
            raise OwnerCycleError(
                "claim request requires request_id, writer_id and workspace_id")


@dataclass(frozen=True)
class OwnerCycleSnapshot:
    candidates: tuple[Any, ...] = ()
    active_assignment: ResultIdentity | None = None
    is_head_refreeze: bool = False
    same_epoch_writer_live: bool = False
    reentrant_wakeup: bool = False
    active_workspace_id: str = ""
    wake_workspace_id: str = ""
    duplicate_authority: bool = False
    successor_already_published: bool = False
    ready_unbound: bool = False
    dispatch_requested: bool = False
    claim_request: ClaimRequest | None = None
    terminal_result: TerminalResult | None = None
    terminal_results: tuple[TerminalResult, ...] = ()
    owner_decision_required: bool = False
    external_capability_blocked: bool = False
    dependency_wait: bool = False
    review_wait: bool = False
    writer_wait: bool = False
    conflict_wait: bool = False


@dataclass(frozen=True)
class OwnerCycleOutcome:
    status: str
    reason: str
    prepared: Any | None = None
    released: ResultIdentity | None = None
    cycles: int = 1
    progress: tuple[str, ...] = ()


def _check_identity(identity: ResultIdentity) -> None:
    if not all(str(v).strip() for v in
               (identity.writer_id, identity.workspace_id, identity.lease_id)):
        raise OwnerCycleError("terminal Result has an incomplete assignment identity")
    if isinstance(identity.generation, bool) or not isinstance(identity.generation, int):
        raise OwnerCycleError("terminal Result generation is not an integer")
    if identity.generation <= 0:
        raise OwnerCycleError("terminal Result generation must be positive")


def _verify_result(result: TerminalResult, active: ResultIdentity | None) -> None:
    if result.status not in TERMINAL_RESULT_STATUSES:
        raise OwnerCycleError(f"non-terminal Result status={result.status!r}")
    _check_identity(result.identity)
    if result.consumed:
        raise OwnerCycleError("terminal Result was already consumed")
    if result.hard_failed:
        raise OwnerCycleError("hard-failed generation cannot be retried")
    if active is None or result.identity != active:
        raise OwnerCycleError("terminal Result does not match the active assignment")


def _wait_status(snapshot: OwnerCycleSnapshot) -> tuple[str, str]:
    if snapshot.owner_decision_required:
        return OWNER_DECISION_REQUIRED, "Owner decision is required"
    if snapshot.external_capability_blocked:
        return WAITING_EXTERNAL_CAPABILITY, "external capability is blocked"
    if snapshot.review_wait:
        return WAITING_REVIEW, "Owner review/acceptance is pending"
    if snapshot.dependency_wait:
        return WAITING_DEPENDENCY, "canonical dependencies are not satisfied"
    if snapshot.conflict_wait:
        return WAITING_CONFLICT, "source/build conflict is local to this task"
    if snapshot.writer_wait:
        return WAITING_WRITER, "no compatible physical writer capacity is available"
    return TASK_POOL_DRAINED, "no admissible unbound task remains"


def run_cycle(snapshot: OwnerCycleSnapshot, *,
              active_assignment: ResultIdentity | None = None,
              consume_result: Callable[[TerminalResult], object] | None = None,
              release_capacity: Callable[[ResultIdentity], None] | None = None,
              claim_request: ClaimRequest | None = None,
              claim_for_dispatch: Callable[[ClaimRequest, tuple[Any, ...]], tuple[Any, ...]] | None = None,
              publish_successor: Callable[[Any], object] | None = None,
              policies_by_issue: Mapping[int, dispatcher.PacketPolicy] | None = None,
              pr_bodies: Mapping[int, str] | None = None,
              progress: Callable[[str, str], None] | None = None) -> OwnerCycleOutcome:
    """Run one bounded read -> release -> resolve -> successor cycle."""
    events: list[str] = []

    def emit(stage: str, detail: str) -> None:
        events.append(f"{stage}:{detail}")
        if progress:
            progress(stage, detail)

    emit("START", "owner-cycle")
    if snapshot.is_head_refreeze and snapshot.same_epoch_writer_live:
        emit("FAIL", SAME_EPOCH_WRITER_LIVE)
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"{SAME_EPOCH_WRITER_LIVE}: same-epoch mutation writer is live; "
            "head re-freeze is refused",
            progress=tuple(events),
        )

    if snapshot.duplicate_authority:
        emit("FAIL", DUPLICATE_AUTHORITY)
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"{DUPLICATE_AUTHORITY}: duplicate mutation authority is visible; "
            "no successor mutation",
            progress=tuple(events),
        )
    if snapshot.successor_already_published:
        emit("FAIL", DUPLICATE_SUCCESSOR_ATTEMPT)
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"{DUPLICATE_SUCCESSOR_ATTEMPT}: successor publication was already "
            "observed for this cycle",
            progress=tuple(events),
        )
    if snapshot.reentrant_wakeup:
        if (snapshot.active_workspace_id
                and snapshot.active_workspace_id == snapshot.wake_workspace_id):
            emit("DONE", REENTRANT_WAKEUP_COALESCED)
            return OwnerCycleOutcome(
                WAITING_WRITER,
                "reentrant wake-up coalesced onto the active physical workspace",
                progress=tuple(events),
            )
        emit("FAIL", REENTRANT_WAKEUP_AMBIGUOUS)
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"{REENTRANT_WAKEUP_AMBIGUOUS}: reentrant wake-up lacks one exact "
            "active physical workspace",
            progress=tuple(events),
        )

    results = snapshot.terminal_results
    if snapshot.terminal_result is not None:
        results = results + (snapshot.terminal_result,)
    if len(results) > 1:
        emit("FAIL", DUPLICATE_TERMINAL_RESULT)
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"{DUPLICATE_TERMINAL_RESULT}: more than one unconsumed terminal "
            "Result is visible",
            progress=tuple(events),
        )

    released = None
    effective_assignment = (active_assignment if active_assignment is not None
                            else snapshot.active_assignment)
    if results:
        result = results[0]
        try:
            _verify_result(result, effective_assignment)
        except OwnerCycleError as exc:
            emit("FAIL", str(exc))
            return OwnerCycleOutcome(HARD_FAIL_CLOSED, str(exc),
                                     progress=tuple(events))
        if consume_result is None:
            emit("FAIL", "MISSING_RESULT_CONSUME_CALLBACK")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "terminal Result has no canonical Store/CAS consume callback",
                progress=tuple(events),
            )
        if release_capacity is None:
            emit("FAIL", "MISSING_RELEASE_CALLBACK")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "terminal Result has no canonical release callback",
                progress=tuple(events),
            )
        try:
            readback = consume_result(result)
            if isinstance(readback, ResultConsumptionReadback):
                consumed_identity = readback.identity
                consumed = readback.consumed
            elif isinstance(readback, Mapping):
                consumed_identity = ResultIdentity(
                    str(readback.get("writer_id") or ""),
                    str(readback.get("workspace_id") or ""),
                    str(readback.get("lease_id") or ""),
                    int(readback.get("generation") or 0),
                )
                consumed = bool(readback.get("consumed"))
            else:
                raise OwnerCycleError(
                    "canonical Result consume callback returned unreadable readback")
            if not consumed or consumed_identity != result.identity:
                raise OwnerCycleError(
                    "canonical Result consume readback does not match exact generation")
        except Exception as exc:
            emit("FAIL", f"RESULT_CONSUME_FAILED:{exc}")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                f"canonical Result consume/readback failed: {exc}",
                progress=tuple(events),
            )
        emit("PHASE", "result-consumed-readback")
        try:
            release_capacity(result.identity)
        except Exception as exc:
            emit("FAIL", f"RELEASE_CAPACITY_FAILED:{exc}")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                f"canonical capacity release failed: {exc}",
                progress=tuple(events),
            )
        released = result.identity
        emit("PHASE", "capacity-released")

    if snapshot.ready_unbound:
        request = claim_request or snapshot.claim_request
        if request is None:
            emit("DONE", "dispatch-request-required")
            return OwnerCycleOutcome(
                DISPATCH_REQUEST_REQUIRED,
                "Ready work is unbound; Local claim request is required",
                released=released, progress=tuple(events),
            )
        try:
            request.validate()
        except Exception as exc:
            emit("FAIL", f"CLAIM_REQUEST_INVALID:{exc}")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED, str(exc), released=released,
                progress=tuple(events),
            )
        if claim_for_dispatch is None:
            emit("FAIL", "CLAIM_RESOLVER_UNAVAILABLE")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "Owner claim resolver is required before temporary binding",
                released=released, progress=tuple(events),
            )
        try:
            claimed = tuple(claim_for_dispatch(request, snapshot.candidates))
        except Exception as exc:
            emit("FAIL", f"CLAIM_BIND_FAILED:{exc}")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED, str(exc), released=released,
                progress=tuple(events),
            )
        if not claimed:
            emit("DONE", "claim-waiting-writer")
            return OwnerCycleOutcome(
                WAITING_WRITER,
                "claim request has no compatible available workspace",
                released=released, progress=tuple(events),
            )
        snapshot = replace(
            snapshot, candidates=claimed, ready_unbound=False,
            dispatch_requested=True, claim_request=request,
        )
        emit("PHASE", f"claim-accepted:{request.request_id}")
    if publish_successor is None or policies_by_issue is None or pr_bodies is None:
        emit("FAIL", "MISSING_OWNER_CYCLE_CALLBACK")
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            "Owner cycle requires Store publication and fresh packet facts",
            released=released,
            progress=tuple(events),
        )

    try:
        prepared, projections = orchestrator.prepare_one(
            snapshot.candidates,
            policies_by_issue=policies_by_issue,
            pr_bodies=pr_bodies,
        )
    except Exception as exc:
        emit("FAIL", str(exc))
        return OwnerCycleOutcome(HARD_FAIL_CLOSED, str(exc),
                                 released=released, progress=tuple(events))
    if prepared is None:
        statuses = {item.status for item in projections}
        waiting = OwnerCycleSnapshot(
            owner_decision_required=snapshot.owner_decision_required,
            external_capability_blocked=snapshot.external_capability_blocked,
            review_wait=dispatcher.WAITING_REVIEW in statuses,
            dependency_wait=dispatcher.WAITING_DEPENDENCY in statuses,
            writer_wait=dispatcher.WAITING_WRITER in statuses,
            conflict_wait=dispatcher.WAITING_CONFLICT in statuses,
        )
        status, reason = _wait_status(waiting)
        emit("DONE", status.lower())
        return OwnerCycleOutcome(status, reason, released=released,
                                 progress=tuple(events))

    try:
        publish_successor(prepared)
    except Exception as exc:
        emit("FAIL", f"PUBLISH_SUCCESSOR_FAILED:{exc}")
        return OwnerCycleOutcome(
            HARD_FAIL_CLOSED,
            f"successor publication failed: {exc}",
            released=released,
            progress=tuple(events),
        )
    emit("DONE", f"dispatched-issue-{prepared.issue}")
    return OwnerCycleOutcome(
        DISPATCHED,
        "one successor packet published by Owner CAS/readback",
        prepared=prepared, released=released, progress=tuple(events),
    )


def run_continuously(read_snapshot: Callable[[], OwnerCycleSnapshot], *,
                     active_assignment: ResultIdentity | None = None,
                     consume_result: Callable[[TerminalResult], object] | None = None,
                     release_capacity: Callable[[ResultIdentity], None] | None = None,
                     claim_request: ClaimRequest | None = None,
                     claim_for_dispatch: Callable[[ClaimRequest, tuple[Any, ...]], tuple[Any, ...]] | None = None,
                     publish_successor: Callable[[Any], object] | None = None,
                     policies_by_issue: Mapping[int, dispatcher.PacketPolicy] | None = None,
                     pr_bodies_for: Callable[[OwnerCycleSnapshot],
                                             Mapping[int, str]] | None = None,
                     max_cycles: int = 100,
                     deadline_seconds: float = 60.0,
                     progress: Callable[[str, str], None] | None = None) -> OwnerCycleOutcome:
    """Continue fresh Owner cycles until a real Gate or TASK_POOL_DRAINED."""
    if (isinstance(max_cycles, bool) or not isinstance(max_cycles, int)
            or max_cycles <= 0):
        raise OwnerCycleError("max_cycles must be a positive integer")
    if deadline_seconds <= 0:
        raise OwnerCycleError("deadline_seconds must be positive")

    started = monotonic()
    assignment = active_assignment
    for number in range(1, max_cycles + 1):
        if monotonic() - started >= deadline_seconds:
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "bounded Owner-cycle deadline/liveness failure",
                cycles=number,
            )
        snapshot = read_snapshot()
        effective_assignment = (assignment if assignment is not None
                                else snapshot.active_assignment)
        outcome = run_cycle(
            snapshot,
            active_assignment=effective_assignment,
            consume_result=consume_result,
            release_capacity=release_capacity,
            claim_request=claim_request or snapshot.claim_request,
            claim_for_dispatch=claim_for_dispatch,
            publish_successor=publish_successor,
            policies_by_issue=policies_by_issue,
            pr_bodies=(pr_bodies_for(snapshot) if pr_bodies_for else {}),
            progress=progress,
        )
        if outcome.status != DISPATCHED:
            return OwnerCycleOutcome(
                outcome.status, outcome.reason,
                prepared=outcome.prepared,
                released=outcome.released,
                cycles=number,
                progress=outcome.progress,
            )
        assignment = None

    return OwnerCycleOutcome(
        HARD_FAIL_CLOSED,
        "bounded Owner-cycle max_cycles exhausted before a terminal gate",
        cycles=max_cycles,
    )
