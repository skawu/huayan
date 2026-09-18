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
"""
from __future__ import annotations

from dataclasses import dataclass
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


def run_owner_cycle(
    read_snapshot,
    *,
    active_assignment=None,
    consume_result=None,
    release_capacity=None,
    claim_request=None,
    claim_for_dispatch=None,
    publish_successor=None,
    policies_by_issue=None,
    pr_bodies_for=None,
    max_cycles=100,
    deadline_seconds=60.0,
    progress=None,
):
    """Canonical Owner-Orchestrator entry for the bounded Owner cycle.

    The import is local to avoid a module cycle: owner_cycle delegates packet
    preparation back to this existing orchestrator, while this function is the
    production Owner entry that owns fresh snapshots, Result CAS readback,
    release and successor publication.
    """
    from agent_governance import owner_cycle

    return owner_cycle.run_continuously(
        read_snapshot,
        active_assignment=active_assignment,
        consume_result=consume_result,
        release_capacity=release_capacity,
        claim_request=claim_request,
        claim_for_dispatch=claim_for_dispatch,
        publish_successor=publish_successor,
        policies_by_issue=policies_by_issue,
        pr_bodies_for=pr_bodies_for,
        max_cycles=max_cycles,
        deadline_seconds=deadline_seconds,
        progress=progress,
    )


__all__ = [
    "OwnerCandidate", "OwnerResourceFacts", "PreparedDispatch",
    "OwnerDispatchOrchestrationError", "facts_from_candidate",
    "candidate_from_owner_readback", "collect_owner_candidates",
    "prepare_one", "prepare_many", "publish_prepared", "prepare_from_owner_read_path",
    "dispatch_from_owner_read_path", "run_owner_cycle",
]
