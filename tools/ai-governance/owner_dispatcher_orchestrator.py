#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Thin Owner-side orchestration for the #2770 Local Execution dispatcher.

This module deliberately performs ZERO GitHub I/O.  Canonical Work Control and
live carrier/dependency/review/writer facts are supplied by the existing Owner
read path; this seam only converts those facts, selects one legal dispatch, and
prepares the exact PR-body replacement that the ONE writable GitHub Store must
publish under CAS/readback.
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Mapping, Sequence

import owner_dispatcher as dispatcher
from agent_governance import work_control_v2 as wc


class OwnerDispatchOrchestrationError(RuntimeError):
    """Fail-closed error in Owner-side preparation, never a Local decision."""


@dataclass(frozen=True)
class OwnerCandidate:
    """One canonical Work Control plus Owner-proven live scheduling facts."""

    control: wc.WorkControlV2
    dependencies_satisfied: bool
    pending_review: bool = False
    source_conflict: bool = False
    writer_available: bool = False
    carrier: dispatcher.CarrierFacts | None = None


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
        pending_review=bool(candidate.pending_review),
        source_conflict=bool(candidate.source_conflict),
        writer_available=bool(candidate.writer_available),
        carrier=candidate.carrier,
        details={
            "mode": control.mode,
            "executor_profile": control.executor_profile,
            "route": control.route,
            "planned_exit": control.planned_exit,
        },
    )


def prepare_one(
    candidates: Sequence[OwnerCandidate],
    *,
    policies_by_issue: Mapping[int, dispatcher.PacketPolicy],
    pr_bodies: Mapping[int, str],
) -> tuple[PreparedDispatch | None, tuple[dispatcher.DispatchProjection, ...]]:
    """Prepare one legal dispatch for one currently available writer slot.

    Selection is delegated to the pure dispatcher.  This function does not
    create carriers, repair workspaces, write GitHub, Claim tasks, or mutate Work
    Control.  If there is no READY_DISPATCH projection, `(None, projections)` is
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


__all__ = [
    "OwnerCandidate", "PreparedDispatch", "OwnerDispatchOrchestrationError",
    "facts_from_candidate", "prepare_one",
]
