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
class OwnerCycleSnapshot:
    candidates: tuple[Any, ...] = ()
    active_assignment: ResultIdentity | None = None
    # A head re-freeze is not allowed to ratify another writer while the same
    # assignment epoch still has a live mutation fence.
    is_head_refreeze: bool = False
    same_epoch_writer_live: bool = False
    ready_unbound: bool = False
    dispatch_requested: bool = False
    terminal_result: TerminalResult | None = None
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
    if not all(str(v).strip() for v in (identity.writer_id, identity.workspace_id,
                                         identity.lease_id)):
        raise OwnerCycleError("terminal Result has an incomplete assignment identity")
    if isinstance(identity.generation, bool) or not isinstance(identity.generation, int):
        raise OwnerCycleError("terminal Result generation is not an integer")
    if identity.generation <= 0:
        raise OwnerCycleError("terminal Result generation must be positive")


def _verify_result(result: TerminalResult,
                   active: ResultIdentity | None) -> None:
    if result.status not in TERMINAL_RESULT_STATUSES:
        raise OwnerCycleError(f"non-terminal Result status={result.status!r}")
    _check_identity(result.identity)
    if result.consumed:
        raise OwnerCycleError("terminal Result was already consumed")
    if result.hard_failed:
        raise OwnerCycleError("hard-failed generation cannot be retried to green")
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
              release_capacity: Callable[[ResultIdentity], None] | None = None,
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
            "same-epoch mutation writer is live; head re-freeze is refused",
            progress=tuple(events),
        )
    released = None
    effective_assignment = (active_assignment if active_assignment is not None
                            else snapshot.active_assignment)
    if snapshot.terminal_result is not None:
        result = snapshot.terminal_result
        try:
            _verify_result(result, effective_assignment)
        except OwnerCycleError as exc:
            emit("FAIL", str(exc))
            return OwnerCycleOutcome(HARD_FAIL_CLOSED, str(exc),
                                     progress=tuple(events))
        if release_capacity is None:
            raise OwnerCycleError("terminal Result requires the canonical release callback")
        release_capacity(result.identity)
        released = result.identity
        emit("PHASE", "result-consumed-and-capacity-released")

    if snapshot.ready_unbound and not snapshot.dispatch_requested:
        emit("DONE", "dispatch-request-required")
        return OwnerCycleOutcome(DISPATCH_REQUEST_REQUIRED,
                                 "Ready work is unbound; Owner resolver request is required",
                                 released=released, progress=tuple(events))
    if publish_successor is None or policies_by_issue is None or pr_bodies is None:
        raise OwnerCycleError("Owner cycle requires Store publication and fresh packet facts")

    try:
        prepared, projections = dispatcher.prepare_one(
            snapshot.candidates, policies_by_issue=policies_by_issue, pr_bodies=pr_bodies)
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

    publish_successor(prepared)
    emit("DONE", f"dispatched-issue-{prepared.issue}")
    return OwnerCycleOutcome(DISPATCHED,
                             "one successor packet published by Owner CAS/readback",
                             prepared=prepared, released=released,
                             progress=tuple(events))


def run_continuously(read_snapshot: Callable[[], OwnerCycleSnapshot], *,
                     active_assignment: ResultIdentity | None = None,
                     release_capacity: Callable[[ResultIdentity], None] | None = None,
                     publish_successor: Callable[[Any], object] | None = None,
                     policies_by_issue: Mapping[int, dispatcher.PacketPolicy] | None = None,
                     pr_bodies_for: Callable[[OwnerCycleSnapshot], Mapping[int, str]] | None = None,
                     max_cycles: int = 100, deadline_seconds: float = 60.0,
                     progress: Callable[[str, str], None] | None = None) -> OwnerCycleOutcome:
    """Continue fresh Owner cycles until a real Gate or TASK_POOL_DRAINED."""
    if isinstance(max_cycles, bool) or not isinstance(max_cycles, int) or max_cycles <= 0:
        raise OwnerCycleError("max_cycles must be a positive integer")
    if deadline_seconds <= 0:
        raise OwnerCycleError("deadline_seconds must be positive")
    started = monotonic()
    assignment = active_assignment
    for number in range(1, max_cycles + 1):
        if monotonic() - started >= deadline_seconds:
            return OwnerCycleOutcome(HARD_FAIL_CLOSED,
                                     "bounded Owner-cycle deadline/liveness failure",
                                     cycles=number)
        snapshot = read_snapshot()
        effective_assignment = (assignment if assignment is not None
                                else snapshot.active_assignment)
        outcome = run_cycle(
            snapshot, active_assignment=effective_assignment, release_capacity=release_capacity,
            publish_successor=publish_successor, policies_by_issue=policies_by_issue,
            pr_bodies=(pr_bodies_for(snapshot) if pr_bodies_for else {}),
            progress=progress)
        if outcome.status != DISPATCHED:
            return OwnerCycleOutcome(outcome.status, outcome.reason,
                                     prepared=outcome.prepared, released=outcome.released,
                                     cycles=number, progress=outcome.progress)
        # Never synthesize a new active lease locally; the next fresh read owns it.
        assignment = None
            repository="skawu/huayan", accepted_control_plane_commit="d" * 40,
            allowed_files=("tools/ai-governance/owner_cycle.py",),
        )

    def test_unbound_ready_requires_owner_request(self):
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(ready_unbound=True),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.DISPATCH_REQUEST_REQUIRED, out.status)

    def test_terminal_result_releases_exact_capacity_once(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        released = []
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            active_assignment=ident, release_capacity=released.append,
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.TASK_POOL_DRAINED, out.status)
        self.assertEqual([ident], released)

    def test_continuation_uses_fresh_snapshot_assignment_readback(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        released = []
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                active_assignment=ident,
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            release_capacity=released.append, publish_successor=mock.Mock(),
            policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.TASK_POOL_DRAINED, out.status)
        self.assertEqual([ident], released)

    def test_duplicate_result_is_fail_closed(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult(
                    "completed", ident, consumed=True)),
            active_assignment=ident, release_capacity=mock.Mock(),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)

    def test_hard_failed_generation_is_not_retried(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult(
                    "failed", ident, hard_failed=True)),
            active_assignment=ident, release_capacity=mock.Mock(),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)

    def test_continuous_drain_stops_at_explicit_empty_pool(self):
        snapshots = iter((
            owner_cycle.OwnerCycleSnapshot(candidates=(candidate(),)),
undefined