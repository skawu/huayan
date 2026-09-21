#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Thin Owner-side orchestration for the #2770 Local Execution dispatcher.

Canonical Work Control and live carrier/dependency/review/writer facts are
supplied by the existing Owner read path. This module converts those facts,
selects one legal dispatch, prepares the exact PR-body replacement, and can
publish it through the ONE existing writable GitHub Store CAS/readback method.

GitHub Pull Requests are issue resources for body mutation in the REST API, so
publication deliberately reuses ``GitHubStore.patch_issue_body(pr_number, ...)``
instead of adding a second PR-body transport/CAS implementation.

This module is also the ONE connected Owner-cycle entry (#2789): it sequences
fresh Owner reads, exact terminal-Result consumption/readback, exact capacity
release, dependency recomputation and at most one successor publication. It owns
no queue, no Result store, no scheduler, no daemon and no Local lifecycle; every
canonical fact arrives through a fresh read callback and every mutation goes
through an injected canonical Store/CAS callback.
"""
from __future__ import annotations

from dataclasses import dataclass, replace
from time import monotonic
from typing import Any, Callable, Mapping, Sequence

import native_v2
import owner_dispatcher as dispatcher
import owner_v2
from agent_governance import work_control_v2 as wc


class OwnerDispatchOrchestrationError(RuntimeError):
    """Fail-closed error in Owner-side preparation, never a Local decision."""


@dataclass(frozen=True)
class OwnerCandidate:
    """One canonical Work Control plus Owner-proven live scheduling facts."""

    control: wc.WorkControlV2
    dependencies_satisfied: bool
    admission_ok: bool = True
    admission_reason: str = ""
    pending_review: bool = False
    source_conflict: bool = False
    writer_available: bool = False
    writer_id: str = ""
    workspace_id: str = ""
    lease_id: str = ""
    carrier: dispatcher.CarrierFacts | None = None


@dataclass(frozen=True)
class OwnerResourceFacts:
    """Owner allocator facts for one task and one pre-provisioned writer slot."""

    writer_available: bool
    source_conflict: bool = False
    writer_id: str = ""
    workspace_id: str = ""
    lease_id: str = ""


@dataclass(frozen=True)
class PreparedDispatch:
    """Exactly one selected dispatch and its PR-body CAS preparation."""

    issue: int
    pr: int
    packet: dict
    expected_pr_body: str
    updated_pr_body: str
    selected: dispatcher.DispatchProjection
    projections: tuple[dispatcher.DispatchProjection, ...]


def facts_from_candidate(candidate: OwnerCandidate) -> dispatcher.DispatchFacts:
    """Project canonical WC fields; never restate lifecycle/gate/generation."""
    control = candidate.control
    return dispatcher.DispatchFacts(
        issue=control.issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        state=control.state,
        priority=control.priority,
        queue_order=control.queue_order,
        owner_gate=control.owner_gate,
        dispatch_id=control.dispatch_id,
        round=control.round,
        dependencies_satisfied=bool(candidate.dependencies_satisfied),
        admission_ok=bool(candidate.admission_ok),
        admission_reason=str(candidate.admission_reason or ""),
        pending_review=bool(candidate.pending_review),
        source_conflict=bool(candidate.source_conflict),
        writer_available=bool(candidate.writer_available),
        writer_id=str(candidate.writer_id or ""),
        workspace_id=str(candidate.workspace_id or ""),
        lease_id=str(candidate.lease_id or ""),
        carrier=candidate.carrier,
        details={
            "mode": control.mode,
            "executor_profile": control.executor_profile,
            "route": control.route,
            "planned_exit": control.planned_exit,
        },
    )




def _carrier_from_resolver(resolver: wc.ResolverInput
                           ) -> dispatcher.CarrierFacts | None:
    """Project exactly-one canonical OPEN carrier from the existing resolver."""
    if not resolver.pr_facts_readable:
        raise OwnerDispatchOrchestrationError(
            "canonical carrier PR facts are unreadable")
    open_prs = list(resolver.open_prs or ())
    if not open_prs:
        return None
    if len(open_prs) != 1:
        raise OwnerDispatchOrchestrationError(
            f"canonical carrier count={len(open_prs)}; expected at most one")
    raw = open_prs[0]
    branch = str(raw.get("head") or "")
    base = str(raw.get("base") or "")
    expected_branch = str(resolver.canonical_branch or "")
    expected_base = str(resolver.default_branch or "main")
    if branch != expected_branch or base != expected_base:
        raise OwnerDispatchOrchestrationError(
            "carrier PR does not match canonical branch/base")
    carrier = dispatcher.CarrierFacts(
        pr=int(raw.get("number") or 0),
        branch=branch,
        head_sha=str(raw.get("head_sha") or "").lower(),
    )
    carrier.validate()
    return carrier


def candidate_from_owner_readback(
    item: owner_v2.OwnerItem,
    resolver: wc.ResolverInput,
    resources: OwnerResourceFacts,
) -> OwnerCandidate:
    """Bind existing Owner scan + resolver facts without re-reading a queue."""
    control = resolver.control
    if resolver.control_code != wc.WC2_OK or control is None:
        raise OwnerDispatchOrchestrationError(
            f"#{item.issue} Work Control became unreadable after Owner scan")
    if (int(item.issue) != int(control.issue)
            or str(item.dispatch_id) != str(control.dispatch_id)
            or str(item.work_goal_id) != str(control.work_goal_id)
            or str(item.package_id) != str(control.package_id)):
        raise OwnerDispatchOrchestrationError(
            f"#{item.issue} Owner scan/resolver generation identity drift")
    if not resolver.dependency_facts_readable:
        raise OwnerDispatchOrchestrationError(
            f"#{item.issue} dependency facts are unreadable")
    if not resolver.result_facts_readable:
        raise OwnerDispatchOrchestrationError(
            f"#{item.issue} Result facts are unreadable")
    if not isinstance(resources, OwnerResourceFacts):
        raise OwnerDispatchOrchestrationError(
            f"#{item.issue} Owner resource allocator returned invalid facts")

    admission = resolver.admission
    admission_ok = bool(admission is not None and admission.ok)
    admission_reason = "" if admission_ok else str(
        getattr(admission, "reason", "")
        or getattr(admission, "code", "")
        or "canonical Project admission is missing/unreadable"
    )
    # Any current-generation Result means this exact generation has already
    # reached Owner intake and must not be dispatched again. The Owner transition
    # creates the successor generation; the Local worker never infers that step.
    pending_review = bool(
        control.state == wc.STATE_READY
        and (item.result_status is not None or item.pending_action is not None)
    )
    return OwnerCandidate(
        control=control,
        dependencies_satisfied=bool(resolver.dependencies_met),
        admission_ok=admission_ok,
        admission_reason=admission_reason,
        pending_review=pending_review,
        source_conflict=bool(resources.source_conflict),
        writer_available=bool(resources.writer_available),
        writer_id=str(resources.writer_id or ""),
        workspace_id=str(resources.workspace_id or ""),
        lease_id=str(resources.lease_id or ""),
        carrier=_carrier_from_resolver(resolver),
    )


def collect_owner_candidates(
    gh_json: Callable[[list[str], str], Any],
    read_issue: Callable[[int], dict],
    read_comments: Callable[[int], list[dict]],
    *,
    executor_profile: str,
    resource_facts_for: Callable[
        [owner_v2.OwnerItem, wc.ResolverInput], OwnerResourceFacts],
    max_comment_reads: int | None = None,
    scan_owner: Callable[..., list[owner_v2.OwnerItem]] = owner_v2.scan,
    resolver_builder: Callable[..., wc.ResolverInput] = native_v2.build_resolver_input,
) -> tuple[tuple[OwnerCandidate, ...], tuple[owner_v2.OwnerItem, ...]]:
    """Use the existing Owner task-pool and canonical resolver read paths."""
    items = tuple(scan_owner(
        gh_json, read_issue, read_comments,
        max_comment_reads=max_comment_reads,
    ))
    candidates: list[OwnerCandidate] = []
    for item in items:
        resolver = resolver_builder(
            item.issue,
            agent_id="owner-dispatcher",
            executor_profile=executor_profile,
            stage=wc.STAGE_PRE_CLAIM,
            gh_json=gh_json,
        )
        resources = resource_facts_for(item, resolver)
        candidates.append(
            candidate_from_owner_readback(item, resolver, resources))
    return tuple(candidates), items


def prepare_one(
    candidates: Sequence[OwnerCandidate],
    *,
    policies_by_issue: Mapping[int, dispatcher.PacketPolicy],
    pr_bodies: Mapping[int, str],
) -> tuple[PreparedDispatch | None, tuple[dispatcher.DispatchProjection, ...]]:
    """Prepare one legal dispatch for one currently available writer slot.

    Selection is delegated to the pure dispatcher. This function does not create
    carriers, repair workspaces, write GitHub, Claim tasks, or mutate Work
    Control. If there is no READY_DISPATCH projection, `(None, projections)` is
    returned so the Owner can report the exact waiting reasons rather than a
    false "0 executable tasks".
    """
    facts = [facts_from_candidate(candidate) for candidate in candidates]
    selected, projections_list = dispatcher.select_one(facts)
    projections = tuple(projections_list)
    if selected is None:
        return None, projections

    issue = selected.issue
    policy = policies_by_issue.get(issue)
    if policy is None:
        raise OwnerDispatchOrchestrationError(
            f"selected issue #{issue} has no Owner packet policy"
        )
    carrier = selected.facts.carrier
    if carrier is None:  # defensive: READY_DISPATCH proves one
        raise OwnerDispatchOrchestrationError(
            f"selected issue #{issue} has no carrier"
        )
    if carrier.pr not in pr_bodies:
        raise OwnerDispatchOrchestrationError(
            f"selected carrier PR #{carrier.pr} has no fresh body read basis"
        )

    expected = str(pr_bodies[carrier.pr] or "")
    packet = dispatcher.build_packet(selected, policy)
    updated = dispatcher.replace_current_packet(expected, packet)
    if dispatcher.packet_marker_count(updated) != 1:
        raise OwnerDispatchOrchestrationError(
            "prepared carrier body does not contain exactly one packet marker"
        )

    return (
        PreparedDispatch(
            issue=issue,
            pr=carrier.pr,
            packet=packet,
            expected_pr_body=expected,
            updated_pr_body=updated,
            selected=selected,
            projections=projections,
        ),
        projections,
    )


def prepare_many(
    candidates: Sequence[OwnerCandidate],
    *,
    writer_slots: int,
    policies_by_issue: Mapping[int, dispatcher.PacketPolicy],
    pr_bodies: Mapping[int, str],
) -> tuple[tuple[PreparedDispatch, ...], tuple[dispatcher.DispatchProjection, ...]]:
    """Prepare at most one packet per distinct pre-provisioned writer slot.

    This is Owner-side fan-out only. It performs no carrier creation, Claim,
    workspace repair or Local continuation. Each carrier body remains an
    independent exact-basis CAS publication handled by the existing Store.
    """
    facts = [facts_from_candidate(candidate) for candidate in candidates]
    selected_list, projections_list = dispatcher.select_many(facts, writer_slots)
    projections = tuple(projections_list)
    prepared: list[PreparedDispatch] = []
    seen_prs: set[int] = set()
    for selected in selected_list:
        issue = selected.issue
        policy = policies_by_issue.get(issue)
        if policy is None:
            raise OwnerDispatchOrchestrationError(
                f"selected issue #{issue} has no Owner packet policy")
        carrier = selected.facts.carrier
        if carrier is None:
            raise OwnerDispatchOrchestrationError(
                f"selected issue #{issue} has no carrier")
        if carrier.pr in seen_prs:
            raise OwnerDispatchOrchestrationError(
                f"carrier PR #{carrier.pr} selected more than once")
        if carrier.pr not in pr_bodies:
            raise OwnerDispatchOrchestrationError(
                f"selected carrier PR #{carrier.pr} has no fresh body read basis")
        expected = str(pr_bodies[carrier.pr] or "")
        packet = dispatcher.build_packet(selected, policy)
        updated = dispatcher.replace_current_packet(expected, packet)
        if dispatcher.packet_marker_count(updated) != 1:
            raise OwnerDispatchOrchestrationError(
                f"prepared carrier PR #{carrier.pr} has invalid packet marker count")
        seen_prs.add(carrier.pr)
        prepared.append(PreparedDispatch(
            issue=issue,
            pr=carrier.pr,
            packet=packet,
            expected_pr_body=expected,
            updated_pr_body=updated,
            selected=selected,
            projections=projections,
        ))
    return tuple(prepared), projections


def publish_prepared(store: Any, prepared: PreparedDispatch):
    """Publish one prepared carrier body through the ONE Store CAS boundary.

    ``GitHubStore.patch_issue_body`` is intentionally reused for the PR number:
    a Pull Request is an Issue resource for body reads/writes in GitHub REST.
    The Store performs fresh-basis fingerprint comparison, PATCH, and exact body
    readback.  This seam then re-proves the marker/packet identity so a write
    that somehow returned the wrong body cannot be declared dispatch-ready.
    """
    patch = getattr(store, "patch_issue_body", None)
    if not callable(patch):
        raise OwnerDispatchOrchestrationError(
            "canonical writable Store lacks patch_issue_body CAS capability"
        )

    readback = patch(
        prepared.pr,
        prepared.updated_pr_body,
        expected_basis=prepared.expected_pr_body,
    )
    payload = getattr(readback, "payload", None)
    if not isinstance(payload, dict):
        raise OwnerDispatchOrchestrationError(
            "Store PR-body CAS returned unreadable readback payload"
        )
    live_body = str(payload.get("body") or "")
    if live_body != prepared.updated_pr_body:
        raise OwnerDispatchOrchestrationError(
            "Store PR-body readback does not equal prepared CURRENT packet body"
        )
    if dispatcher.packet_marker_count(live_body) != 1:
        raise OwnerDispatchOrchestrationError(
            "Store readback does not contain exactly one CURRENT packet marker"
        )
    if str(prepared.packet.get("packet_id") or "") not in live_body:
        raise OwnerDispatchOrchestrationError(
            "Store readback does not contain the selected packet identity"
        )
    return readback



def prepare_from_owner_read_path(
    gh_json: Callable[[list[str], str], Any],
    read_issue: Callable[[int], dict],
    read_comments: Callable[[int], list[dict]],
    *,
    executor_profile: str,
    resource_facts_for: Callable[
        [owner_v2.OwnerItem, wc.ResolverInput], OwnerResourceFacts],
    policies_by_issue: Mapping[int, dispatcher.PacketPolicy],
    max_comment_reads: int | None = None,
    scan_owner: Callable[..., list[owner_v2.OwnerItem]] = owner_v2.scan,
    resolver_builder: Callable[..., wc.ResolverInput] = native_v2.build_resolver_input,
) -> tuple[
    PreparedDispatch | None,
    tuple[dispatcher.DispatchProjection, ...],
    tuple[owner_v2.OwnerItem, ...],
]:
    """Prepare one dispatch directly from canonical Owner read paths.

    The selected carrier is re-read immediately before body preparation and must
    still be OPEN with the exact branch/head/base proved by the resolver.
    """
    candidates, items = collect_owner_candidates(
        gh_json, read_issue, read_comments,
        executor_profile=executor_profile,
        resource_facts_for=resource_facts_for,
        max_comment_reads=max_comment_reads,
        scan_owner=scan_owner,
        resolver_builder=resolver_builder,
    )
    facts = [facts_from_candidate(candidate) for candidate in candidates]
    selected, projections_list = dispatcher.select_one(facts)
    projections = tuple(projections_list)
    if selected is None:
        return None, projections, items
    carrier = selected.facts.carrier
    if carrier is None:
        raise OwnerDispatchOrchestrationError(
            "READY dispatch lost its canonical carrier")
    live = gh_json(
        ["gh", "api", f"repos/{native_v2.REPO}/pulls/{carrier.pr}"],
        f"dispatcher fresh carrier PR #{carrier.pr}",
    )
    live_head = live.get("head") or {}
    live_base = live.get("base") or {}
    if (str(live.get("state") or "") != "open"
            or str(live_head.get("ref") or "") != carrier.branch
            or str(live_head.get("sha") or "").lower() != carrier.head_sha
            or str(live_base.get("ref") or "") != "main"):
        raise OwnerDispatchOrchestrationError(
            f"carrier PR #{carrier.pr} drifted after Owner fact collection")
    prepared, prepared_projections = prepare_one(
        candidates,
        policies_by_issue=policies_by_issue,
        pr_bodies={carrier.pr: str(live.get("body") or "")},
    )
    return prepared, prepared_projections, items


def dispatch_from_owner_read_path(
    store: Any,
    gh_json: Callable[[list[str], str], Any],
    read_issue: Callable[[int], dict],
    read_comments: Callable[[int], list[dict]],
    **kwargs,
):
    """Prepare + CAS publish one CURRENT packet; return exact readback facts."""
    prepared, projections, items = prepare_from_owner_read_path(
        gh_json, read_issue, read_comments, **kwargs)
    if prepared is None:
        return None, None, projections, items
    readback = publish_prepared(store, prepared)
    return readback, prepared, projections, items


# --------------------------------------------------------------------------- #
# Connected bounded Owner cycle (#2789)
# --------------------------------------------------------------------------- #

DISPATCHED = "DISPATCHED"
DISPATCH_REQUEST_REQUIRED = "DISPATCH_REQUEST_REQUIRED"
IN_FLIGHT = "IN_FLIGHT"
TASK_POOL_DRAINED = "TASK_POOL_DRAINED"
OWNER_DECISION_REQUIRED = "OWNER_DECISION_REQUIRED"
WAITING_EXTERNAL_CAPABILITY = "WAITING_EXTERNAL_CAPABILITY"
WAITING_REVIEW = dispatcher.WAITING_REVIEW
WAITING_DEPENDENCY = dispatcher.WAITING_DEPENDENCY
WAITING_WRITER = dispatcher.WAITING_WRITER
WAITING_CONFLICT = dispatcher.WAITING_CONFLICT
HARD_FAIL_CLOSED = "HARD_FAIL_CLOSED"

#: Fail-closed Owner-cycle reasons (projection reasons, never new lifecycles).
SAME_EPOCH_WRITER_LIVE = "SAME_EPOCH_WRITER_LIVE"
DUPLICATE_TERMINAL_RESULT = "DUPLICATE_TERMINAL_RESULT"
DUPLICATE_AUTHORITY = "DUPLICATE_AUTHORITY"
DUPLICATE_SUCCESSOR_ATTEMPT = "DUPLICATE_SUCCESSOR_ATTEMPT"
REENTRANT_WAKEUP_AMBIGUOUS = "REENTRANT_WAKEUP_AMBIGUOUS"
REENTRANT_WAKEUP_COALESCED = "REENTRANT_WAKEUP_COALESCED"

#: Projections that end a bounded Owner drain (everything except DISPATCHED).
OWNER_CYCLE_STOP_STATES = frozenset({
    DISPATCH_REQUEST_REQUIRED,
    IN_FLIGHT,
    TASK_POOL_DRAINED,
    OWNER_DECISION_REQUIRED,
    WAITING_EXTERNAL_CAPABILITY,
    WAITING_REVIEW,
    WAITING_DEPENDENCY,
    WAITING_WRITER,
    WAITING_CONFLICT,
    HARD_FAIL_CLOSED,
})

TERMINAL_RESULT_STATUSES = frozenset({"completed", "failed", "blocked", "cancelled"})

#: Internal bounded-drain continuation marker.  It is deliberately NOT a public
#: Owner projection: ``drain_owner_cycles`` turns it into the next bounded cycle
#: and never returns it, and it is absent from ``__all__``.
_CONTINUE_NEXT_CYCLE = "_CONTINUE_NEXT_CYCLE"


class OwnerCycleError(OwnerDispatchOrchestrationError):
    """Fail-closed Owner-cycle contract violation."""


@dataclass(frozen=True)
class ResultIdentity:
    """Exact active assignment identity a terminal Result must match."""

    writer_id: str
    workspace_id: str
    lease_id: str
    generation: int


@dataclass(frozen=True)
class TerminalResult:
    """One terminal Local Result offered to the Owner read path."""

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
        if (not self.request_id.strip() or not self.writer_id.strip()
                or not self.workspace_id.strip()):
            raise OwnerCycleError(
                "claim request requires request_id, writer_id and workspace_id")


@dataclass(frozen=True)
class OwnerCycleSnapshot:
    """Fresh Owner read for one cycle; carries no Local lifecycle state."""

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
    """One bounded Owner-cycle projection plus its evidence.

    ``released`` is the identity released by the returning cycle;
    ``released_identities`` is the drain-level ledger of every exact release that
    happened before the returning projection.
    """

    status: str
    reason: str
    prepared: Any | None = None
    released: ResultIdentity | None = None
    cycles: int = 1
    progress: tuple[str, ...] = ()
    released_identities: tuple[ResultIdentity, ...] = ()
    #: Drain-internal continuation buffer: the exact canonical fresh read that
    #: must seed the NEXT bounded cycle (populated only together with the private
    #: ``_CONTINUE_NEXT_CYCLE`` marker).
    resume_snapshot: OwnerCycleSnapshot | None = None


def _check_result_identity(identity: ResultIdentity) -> None:
    if not all(str(v).strip() for v in
               (identity.writer_id, identity.workspace_id, identity.lease_id)):
        raise OwnerCycleError(
            "terminal Result has an incomplete assignment identity")
    if isinstance(identity.generation, bool) or not isinstance(identity.generation, int):
        raise OwnerCycleError("terminal Result generation is not an integer")
    if identity.generation <= 0:
        raise OwnerCycleError("terminal Result generation must be positive")


def _verify_terminal_result(result: TerminalResult,
                            active: ResultIdentity | None) -> None:
    """Only an exact current-generation active assignment may be consumed."""
    if result.status not in TERMINAL_RESULT_STATUSES:
        raise OwnerCycleError(f"non-terminal Result status={result.status!r}")
    _check_result_identity(result.identity)
    if result.consumed:
        raise OwnerCycleError("terminal Result was already consumed")
    if result.hard_failed:
        raise OwnerCycleError("hard-failed generation cannot be retried")
    if active is None or result.identity != active:
        raise OwnerCycleError(
            "terminal Result does not match the active assignment")


def _cycle_wait_status(waiting: OwnerCycleSnapshot) -> tuple[str, str]:
    if waiting.owner_decision_required:
        return OWNER_DECISION_REQUIRED, "Owner decision is required"
    if waiting.external_capability_blocked:
        return WAITING_EXTERNAL_CAPABILITY, "external capability is blocked"
    if waiting.review_wait:
        return WAITING_REVIEW, "Owner review/acceptance is pending"
    if waiting.dependency_wait:
        return WAITING_DEPENDENCY, "canonical dependencies are not satisfied"
    if waiting.conflict_wait:
        return WAITING_CONFLICT, "source/build conflict is local to this task"
    if waiting.writer_wait:
        return WAITING_WRITER, "no compatible physical writer capacity is available"
    return TASK_POOL_DRAINED, "no admissible unbound task remains"


def _terminal_results(snapshot: OwnerCycleSnapshot) -> tuple[TerminalResult, ...]:
    """Every terminal Result visible in one fresh Owner read."""
    results = snapshot.terminal_results
    if snapshot.terminal_result is not None:
        results = results + (snapshot.terminal_result,)
    return results


def _guarded_verdict(snapshot: OwnerCycleSnapshot
                     ) -> tuple[str, str, str] | None:
    """Shared fail-closed guards, re-evaluated after every fresh Owner read.

    Returns ``(status, reason, detail)`` when the snapshot cannot proceed, else
    ``None``.  Duplicate authority, same-epoch live writer with head re-freeze,
    already-published successor, ambiguous reentrant wake-up and duplicate
    terminal Result are all derived from the read that is being evaluated, so a
    fresh read can only tighten this verdict, never relax it.
    """
    if snapshot.is_head_refreeze and snapshot.same_epoch_writer_live:
        return (HARD_FAIL_CLOSED,
                f"{SAME_EPOCH_WRITER_LIVE}: same-epoch mutation writer is live; "
                "head re-freeze is refused",
                SAME_EPOCH_WRITER_LIVE)
    if snapshot.duplicate_authority:
        return (HARD_FAIL_CLOSED,
                f"{DUPLICATE_AUTHORITY}: duplicate mutation authority is "
                "visible; no successor mutation",
                DUPLICATE_AUTHORITY)
    if snapshot.successor_already_published:
        return (HARD_FAIL_CLOSED,
                f"{DUPLICATE_SUCCESSOR_ATTEMPT}: successor publication was "
                "already observed for this cycle",
                DUPLICATE_SUCCESSOR_ATTEMPT)
    if snapshot.reentrant_wakeup:
        if (snapshot.active_workspace_id
                and snapshot.active_workspace_id == snapshot.wake_workspace_id):
            return (WAITING_WRITER,
                    "reentrant wake-up coalesced onto the active physical "
                    "workspace",
                    REENTRANT_WAKEUP_COALESCED)
        return (HARD_FAIL_CLOSED,
                f"{REENTRANT_WAKEUP_AMBIGUOUS}: reentrant wake-up lacks one "
                "exact active physical workspace",
                REENTRANT_WAKEUP_AMBIGUOUS)
    if len(_terminal_results(snapshot)) > 1:
        return (HARD_FAIL_CLOSED,
                f"{DUPLICATE_TERMINAL_RESULT}: more than one unconsumed terminal "
                "Result is visible",
                DUPLICATE_TERMINAL_RESULT)
    return None


def run_owner_cycle(snapshot: OwnerCycleSnapshot, *,
                    active_assignment: ResultIdentity | None = None,
                    consume_result: Callable[[TerminalResult], object] | None = None,
                    release_capacity: Callable[[ResultIdentity], None] | None = None,
                    read_snapshot: Callable[[], OwnerCycleSnapshot] | None = None,
                    claim_request: ClaimRequest | None = None,
                    claim_for_dispatch: Callable[
                        [ClaimRequest, tuple[Any, ...]], tuple[Any, ...]] | None = None,
                    publish_successor: Callable[[Any], object] | None = None,
                    policies_by_issue: Mapping[int, dispatcher.PacketPolicy] | None = None,
                    pr_bodies: Mapping[int, str] | None = None,
                    pr_bodies_for: Callable[
                        [OwnerCycleSnapshot], Mapping[int, str]] | None = None,
                    progress: Callable[[str, str], None] | None = None
                    ) -> OwnerCycleOutcome:
    """Run exactly one bounded Owner cycle on fresh canonical facts.

    Frozen order: fail-closed guards -> exact terminal-Result validation ->
    canonical consume -> exact consume readback -> exact capacity release ->
    **post-release fresh canonical Owner read** -> recompute dependencies,
    conflicts, capacity, readiness, candidate set and carrier body basis -> at
    most one successor publication.

    A released snapshot's candidates and PR-body basis are never reused: the
    successor decision always runs on facts read AFTER the release, through the
    same reader the drain owns (no second reader).  At most one terminal Result
    is consumed per bounded cycle; when the post-release read already carries the
    NEXT terminal Result, that exact read is buffered for the next bounded cycle
    (``resume_snapshot`` + the private continuation marker) so a continuous drain
    keeps making progress without dropping the Result, without projecting
    IN_FLIGHT and without a Human relay.  Capacity is released only after a
    successful consume/readback, a failed consume or release is never followed by
    a fresh read or a publication, and any failure publishes no successor.
    """
    events: list[str] = []

    def emit(stage: str, detail: str) -> None:
        events.append(f"{stage}:{detail}")
        if progress:
            progress(stage, detail)

    emit("START", "owner-cycle")
    guard = _guarded_verdict(snapshot)
    if guard is not None:
        status, reason, detail = guard
        emit("FAIL" if status == HARD_FAIL_CLOSED else "DONE", detail)
        return OwnerCycleOutcome(status, reason, progress=tuple(events))

    results = _terminal_results(snapshot)

    released = None
    effective_assignment = (active_assignment if active_assignment is not None
                            else snapshot.active_assignment)
    in_flight = False
    if results:
        result = results[0]
        try:
            _verify_terminal_result(result, effective_assignment)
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
    elif effective_assignment is not None:
        # An active assignment without a terminal Result is still in flight:
        # remote-head silence is never evidence that the task ended.
        in_flight = True

    if released is not None:
        # RC-1: capacity has been released, so the successor/wait decision must
        # come from a NEW canonical Owner read.  Pre-release candidates and the
        # pre-release PR-body basis are never reused.
        if read_snapshot is None:
            emit("FAIL", "POST_RELEASE_FRESH_READ_REQUIRED")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "post-release successor selection requires a fresh canonical "
                "Owner read",
                released=released, progress=tuple(events),
            )
        try:
            fresh = read_snapshot()
        except Exception as exc:
            emit("FAIL", f"POST_RELEASE_FRESH_READ_FAILED:{exc}")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                f"post-release fresh Owner read failed: {exc}",
                released=released, progress=tuple(events),
            )
        if not isinstance(fresh, OwnerCycleSnapshot):
            emit("FAIL", "POST_RELEASE_FRESH_READ_INVALID")
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "post-release fresh Owner read returned an illegal snapshot",
                released=released, progress=tuple(events),
            )
        emit("PHASE", "post-release-fresh-read")
        guard = _guarded_verdict(fresh)
        if guard is not None:
            status, reason, detail = guard
            emit("FAIL" if status == HARD_FAIL_CLOSED else "DONE", detail)
            return OwnerCycleOutcome(status, reason, released=released,
                                     progress=tuple(events))
        if _terminal_results(fresh):
            # Liveness (§6/§8): the next generation Result is ALREADY terminal in
            # the post-release read, but one bounded cycle consumes at most one
            # Result.  Buffer this exact canonical read for the next bounded
            # cycle instead of dropping it, projecting IN_FLIGHT, or publishing a
            # successor on pre-terminal facts.
            emit("PHASE", "fresh-terminal-result-buffered")
            return OwnerCycleOutcome(
                _CONTINUE_NEXT_CYCLE,
                "post-release read already carries the next terminal Result; "
                "handed to the next bounded cycle",
                released=released, progress=tuple(events),
                resume_snapshot=fresh,
            )
        snapshot = fresh
        if pr_bodies_for is not None:
            # RC-2: the published packet must use the body basis of the very
            # snapshot that decided the successor.
            try:
                pr_bodies = pr_bodies_for(snapshot)
            except Exception as exc:
                emit("FAIL", f"FRESH_BODY_BASIS_FAILED:{exc}")
                return OwnerCycleOutcome(
                    HARD_FAIL_CLOSED,
                    f"fresh carrier-body basis failed: {exc}",
                    released=released, progress=tuple(events),
                )
            emit("PHASE", "fresh-body-read")
        in_flight = snapshot.active_assignment is not None

    if in_flight:
        emit("DONE", "in-flight")
        return OwnerCycleOutcome(
            IN_FLIGHT,
            "one active assignment is in flight without a terminal Result",
            released=released, progress=tuple(events),
        )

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
        prepared, projections = prepare_one(
            snapshot.candidates,
            policies_by_issue=policies_by_issue,
            pr_bodies=pr_bodies,
        )
    except Exception as exc:
        emit("FAIL", str(exc))
        return OwnerCycleOutcome(HARD_FAIL_CLOSED, str(exc),
                                 released=released, progress=tuple(events))
    if prepared is None:
        # Waiting projections come from the existing dispatcher projections;
        # the fresh Owner snapshot may add its own waiting facts but never
        # removes a canonical one.
        statuses = {item.status for item in projections}
        waiting = OwnerCycleSnapshot(
            owner_decision_required=snapshot.owner_decision_required,
            external_capability_blocked=snapshot.external_capability_blocked,
            review_wait=(snapshot.review_wait
                         or dispatcher.WAITING_REVIEW in statuses),
            dependency_wait=(snapshot.dependency_wait
                             or dispatcher.WAITING_DEPENDENCY in statuses),
            writer_wait=(snapshot.writer_wait
                         or dispatcher.WAITING_WRITER in statuses),
            conflict_wait=(snapshot.conflict_wait
                           or dispatcher.WAITING_CONFLICT in statuses),
        )
        status, reason = _cycle_wait_status(waiting)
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


def drain_owner_cycles(read_snapshot: Callable[[], OwnerCycleSnapshot], *,
                       active_assignment: ResultIdentity | None = None,
                       consume_result: Callable[[TerminalResult], object] | None = None,
                       release_capacity: Callable[[ResultIdentity], None] | None = None,
                       claim_request: ClaimRequest | None = None,
                       claim_for_dispatch: Callable[
                           [ClaimRequest, tuple[Any, ...]], tuple[Any, ...]] | None = None,
                       publish_successor: Callable[[Any], object] | None = None,
                       policies_by_issue: Mapping[int, dispatcher.PacketPolicy] | None = None,
                       pr_bodies_for: Callable[
                           [OwnerCycleSnapshot], Mapping[int, str]] | None = None,
                       max_cycles: int = 100,
                       deadline_seconds: float = 60.0,
                       progress: Callable[[str, str], None] | None = None
                       ) -> OwnerCycleOutcome:
    """Continue fresh Owner cycles until a real stop projection.

    Bounded by construction: ``max_cycles`` and ``deadline_seconds`` both stop
    the drain deterministically, so a normal path never needs a Human "continue"
    relay between tasks.
    """
    if (isinstance(max_cycles, bool) or not isinstance(max_cycles, int)
            or max_cycles <= 0):
        raise OwnerCycleError("max_cycles must be a positive integer")
    if deadline_seconds <= 0:
        raise OwnerCycleError("deadline_seconds must be positive")

    started = monotonic()
    assignment = active_assignment
    released_total: tuple[ResultIdentity, ...] = ()
    pending: OwnerCycleSnapshot | None = None
    for number in range(1, max_cycles + 1):
        if monotonic() - started >= deadline_seconds:
            return OwnerCycleOutcome(
                HARD_FAIL_CLOSED,
                "bounded Owner-cycle deadline/liveness failure",
                cycles=number,
                released_identities=released_total,
            )
        snapshot = pending if pending is not None else read_snapshot()
        pending = None
        effective_assignment = (assignment if assignment is not None
                                else snapshot.active_assignment)
        outcome = run_owner_cycle(
            snapshot,
            active_assignment=effective_assignment,
            consume_result=consume_result,
            release_capacity=release_capacity,
            # the drain owns exactly ONE reader: the post-release successor
            # decision reuses it instead of introducing a second read path.
            read_snapshot=read_snapshot,
            claim_request=claim_request or snapshot.claim_request,
            claim_for_dispatch=claim_for_dispatch,
            publish_successor=publish_successor,
            policies_by_issue=policies_by_issue,
            pr_bodies=(pr_bodies_for(snapshot) if pr_bodies_for else {}),
            # the fresh body basis for the successor decision
            pr_bodies_for=pr_bodies_for,
            progress=progress,
        )
        if outcome.released is not None:
            released_total = released_total + (outcome.released,)
        if outcome.status == _CONTINUE_NEXT_CYCLE:
            # Liveness (§6/§8): the post-release read already carried the next
            # terminal Result, so the buffered canonical snapshot seeds the next
            # bounded cycle directly -- no lost Result, no redundant read, no
            # Human relay and no new public projection.
            pending = outcome.resume_snapshot
            assignment = None
            continue
        if outcome.status != DISPATCHED:
            return OwnerCycleOutcome(
                outcome.status, outcome.reason,
                prepared=outcome.prepared,
                released=outcome.released,
                cycles=number,
                progress=outcome.progress,
                released_identities=released_total,
            )
        assignment = None

    return OwnerCycleOutcome(
        HARD_FAIL_CLOSED,
        "bounded Owner-cycle max_cycles exhausted before a terminal gate",
        cycles=max_cycles,
        released_identities=released_total,
    )


__all__ = [
    "OwnerCandidate", "OwnerResourceFacts", "PreparedDispatch",
    "OwnerDispatchOrchestrationError", "facts_from_candidate",
    "candidate_from_owner_readback", "collect_owner_candidates",
    "prepare_one", "prepare_many", "publish_prepared", "prepare_from_owner_read_path",
    "dispatch_from_owner_read_path",
    # connected bounded Owner cycle (#2789)
    "OwnerCycleError", "ResultIdentity", "TerminalResult",
    "ResultConsumptionReadback", "ClaimRequest", "OwnerCycleSnapshot",
    "OwnerCycleOutcome", "run_owner_cycle", "drain_owner_cycles",
    "DISPATCHED", "DISPATCH_REQUEST_REQUIRED", "IN_FLIGHT", "TASK_POOL_DRAINED",
    "OWNER_DECISION_REQUIRED", "WAITING_EXTERNAL_CAPABILITY", "WAITING_REVIEW",
    "WAITING_DEPENDENCY", "WAITING_WRITER", "WAITING_CONFLICT",
    "HARD_FAIL_CLOSED", "TERMINAL_RESULT_STATUSES", "OWNER_CYCLE_STOP_STATES",
]
