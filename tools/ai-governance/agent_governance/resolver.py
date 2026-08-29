#!/usr/bin/env python3
"""V3 Control Plane sole exhaustive production resolver (Issue #2374).

One resolver, one decision per production path.  Every BLOCK terminates BEFORE
Claim / branch / source mutation; ``unknown``/unhandled is impossible at the
type boundary and is treated as a hard BLOCK at runtime.

Evaluation order is frozen by #2374 §4 and must not be reordered.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone
from enum import Enum
from typing import Any

from .carriers import CarrierKind, CarrierPresence, CarrierState


class Decision(str, Enum):
    FRESH_EXECUTION = "FRESH_EXECUTION"
    CORRECTION_RESUME = "CORRECTION_RESUME"
    WAITING_REVIEW = "WAITING_REVIEW"
    SKIP_OCCUPIED = "SKIP_OCCUPIED"
    BLOCK_OWNER_STATE = "BLOCK_OWNER_STATE"
    BLOCK_RUNTIME_SUPPRESSED = "BLOCK_RUNTIME_SUPPRESSED"
    BLOCK_CARRIER_INVALID = "BLOCK_CARRIER_INVALID"
    BLOCK_AUTHORITY_INVALID = "BLOCK_AUTHORITY_INVALID"
    BLOCK_PR_BINDING = "BLOCK_PR_BINDING"
    BLOCK_ADMISSION = "BLOCK_ADMISSION"
    BLOCK_FACTS_UNREADABLE = "BLOCK_FACTS_UNREADABLE"


BLOCKING_DECISIONS = frozenset(d for d in Decision if d.name.startswith("BLOCK_"))

#: Side-effect matrix (#2374 §5).  ``may_claim`` / ``may_branch`` /
#: ``may_mutate_source`` are the ONLY permitted side effects.
SIDE_EFFECTS: dict[Decision, dict[str, bool]] = {
    Decision.FRESH_EXECUTION: {
        "may_claim": True, "may_branch": True, "may_mutate_source": True},
    Decision.CORRECTION_RESUME: {
        "may_claim": True, "may_branch": True, "may_mutate_source": True},
    Decision.WAITING_REVIEW: {
        "may_claim": False, "may_branch": False, "may_mutate_source": False},
    Decision.SKIP_OCCUPIED: {
        "may_claim": False, "may_branch": False, "may_mutate_source": False},
}
for _decision in BLOCKING_DECISIONS:
    SIDE_EFFECTS[_decision] = {
        "may_claim": False, "may_branch": False, "may_mutate_source": False}


class ResolverError(Exception):
    """Fail-closed resolver error."""


@dataclass(frozen=True)
class LiveFacts:
    """One decision snapshot (#2374 §2).  All facts share ``observed_at``."""

    issue: int
    work_goal_id: str | None
    dispatch_epoch: str | None
    canonical_branch: str
    owner_dispatch: CarrierState
    developer_runtime: CarrierState
    correction_authority: CarrierState
    #: ``{"ok": bool, "code": str}`` from the #2338 live read-back receipt.
    admission: dict[str, Any] | None = None
    #: Open PRs on the canonical branch: ``{number, base, head_ref, head_sha}``.
    open_prs: tuple[dict[str, Any], ...] = ()
    #: ``own`` / ``free`` / ``reclaimable`` / ``other`` / ``None``.
    claim_occupancy: str | None = None
    #: Base branch every canonical PR must target.
    required_base: str = "main"
    readable: bool = True
    unreadable_sources: tuple[str, ...] = ()
    observed_at: str = field(
        default_factory=lambda: datetime.now(timezone.utc).isoformat())


@dataclass(frozen=True)
class Resolution:
    decision: Decision
    reason: str
    side_effects: dict[str, bool]
    observed_at: str

    @property
    def may_claim(self) -> bool:
        return self.side_effects["may_claim"]

    @property
    def may_mutate_source(self) -> bool:
        return self.side_effects["may_mutate_source"]

    @property
    def is_block(self) -> bool:
        return self.decision in BLOCKING_DECISIONS


def side_effects_for(decision: Decision) -> dict[str, bool]:
    return dict(SIDE_EFFECTS[decision])


def resolve_execution_decision(facts: LiveFacts) -> Resolution:
    """Resolve exactly one decision from one live snapshot."""
    observed = facts.observed_at

    def out(decision: Decision, reason: str) -> Resolution:
        return Resolution(decision=decision, reason=reason,
                          side_effects=side_effects_for(decision),
                          observed_at=observed)

    # --- 2. freshness: any unreadable required source is fail-closed --------
    if not facts.readable or facts.unreadable_sources:
        return out(Decision.BLOCK_FACTS_UNREADABLE,
                   "required live facts unreadable: %s"
                   % ", ".join(facts.unreadable_sources) or "facts unreadable")

    # --- 0. carrier classification: present-invalid / duplicate => BLOCK ----
    for state in (facts.owner_dispatch, facts.developer_runtime,
                  facts.correction_authority):
        if state.presence in (CarrierPresence.PRESENT_INVALID,
                              CarrierPresence.DUPLICATE):
            return out(Decision.BLOCK_CARRIER_INVALID,
                       "%s carrier is %s: %s"
                       % (state.kind.value, state.presence.value, state.error))
        if state.presence is CarrierPresence.STALE:
            return out(Decision.BLOCK_CARRIER_INVALID,
                       "%s carrier is STALE: %s"
                       % (state.kind.value, state.error))

    # --- 1. Owner Dispatch must be ready ------------------------------------
    dispatch = facts.owner_dispatch
    if not dispatch.is_valid:
        return out(Decision.BLOCK_OWNER_STATE,
                   "Owner Dispatch carrier is %s (execution eligibility absent)"
                   % dispatch.presence.value)
    if dispatch.data.get("state") != "ready":
        return out(Decision.BLOCK_OWNER_STATE,
                   "Owner Dispatch state is %r, not 'ready'"
                   % dispatch.data.get("state"))

    # --- 2. Developer Runtime suppression -----------------------------------
    runtime = facts.developer_runtime
    if runtime.is_valid:
        suppression = runtime.data.get("dispatch_suppression", "none")
        if suppression != "none":
            return out(Decision.BLOCK_RUNTIME_SUPPRESSED,
                       "Developer Runtime dispatch_suppression=%r (reason=%s)"
                       % (suppression, runtime.data.get("suppression_reason")))
        lifecycle = runtime.data.get("lifecycle", runtime.data.get("status"))
        if lifecycle == "waiting-review":
            return out(Decision.WAITING_REVIEW,
                       "Developer Runtime lifecycle is waiting-review")

    # --- 3. Ready Admission must be a current PASS ---------------------------
    if facts.admission is None:
        return out(Decision.BLOCK_ADMISSION,
                   "Ready Admission receipt missing")
    if not facts.admission.get("ok"):
        return out(Decision.BLOCK_ADMISSION,
                   "Ready Admission not PASS: [%s] %s"
                   % (facts.admission.get("code"), facts.admission.get("reason")))

    # --- 4/5. branch-first PR inventory --------------------------------------
    prs = tuple(facts.open_prs or ())
    if len(prs) > 1:
        return out(Decision.BLOCK_PR_BINDING,
                   "%d open PRs on canonical branch %r (duplicate delivery)"
                   % (len(prs), facts.canonical_branch))
    if len(prs) == 1:
        pr = prs[0]
        if pr.get("base") != facts.required_base:
            return out(Decision.BLOCK_PR_BINDING,
                       "canonical PR #%s base is %r, required %r"
                       % (pr.get("number"), pr.get("base"),
                          facts.required_base))
        if pr.get("head_ref") != facts.canonical_branch:
            return out(Decision.BLOCK_PR_BINDING,
                       "canonical PR #%s head is %r, expected canonical branch %r"
                       % (pr.get("number"), pr.get("head_ref"),
                          facts.canonical_branch))
    authority = facts.correction_authority

    if not prs:
        # Zero PR: no active authority may exist without a bound PR.
        if authority.is_valid and authority.data.get("authority_state") == "active":
            return out(Decision.BLOCK_AUTHORITY_INVALID,
                       "active Correction Authority has no bound open PR")
        if facts.claim_occupancy == "other":
            return out(Decision.SKIP_OCCUPIED,
                       "foreign valid claim occupancy blocks this candidate")
        if facts.claim_occupancy is None:
            return out(Decision.BLOCK_FACTS_UNREADABLE,
                       "claim occupancy unreadable")
        return out(Decision.FRESH_EXECUTION,
                   "Owner ready + admission PASS + no canonical PR")

    pr = prs[0]
    if not authority.is_valid:
        return out(Decision.WAITING_REVIEW,
                   "canonical PR #%s open with no current Correction Authority"
                   % pr.get("number"))
    if authority.data.get("authority_state") != "active":
        return out(Decision.WAITING_REVIEW,
                   "Correction Authority state is %r"
                   % authority.data.get("authority_state"))

    mismatch = _authority_mismatch(facts, pr, authority.data)
    if mismatch:
        return out(Decision.BLOCK_AUTHORITY_INVALID, mismatch)

    if facts.claim_occupancy == "other":
        return out(Decision.SKIP_OCCUPIED,
                   "foreign valid claim occupancy blocks correction resume")
    if facts.claim_occupancy is None:
        return out(Decision.BLOCK_FACTS_UNREADABLE,
                   "claim occupancy unreadable")
    return out(Decision.CORRECTION_RESUME,
               "Correction Authority matches live PR #%s head %s"
               % (pr.get("number"), pr.get("head_sha")))


def _authority_mismatch(facts: LiveFacts, pr: dict[str, Any],
                        authority: dict[str, Any]) -> str | None:
    """Return a reason when the active authority does not match live facts."""
    if facts.work_goal_id and authority.get("work_goal_id") != facts.work_goal_id:
        return "authority work_goal_id %r != live %r" % (
            authority.get("work_goal_id"), facts.work_goal_id)
    if facts.dispatch_epoch and authority.get("dispatch_epoch") not in (
            None, facts.dispatch_epoch):
        return "authority dispatch_epoch %r != live %r" % (
            authority.get("dispatch_epoch"), facts.dispatch_epoch)
    if authority.get("pr") is not None and authority.get("pr") != pr.get("number"):
        return "authority pr %r != live PR #%s" % (
            authority.get("pr"), pr.get("number"))
    if (authority.get("reviewed_head") is not None
            and authority.get("reviewed_head") != pr.get("head_sha")):
        return "authority reviewed_head %r != live PR head %r" % (
            authority.get("reviewed_head"), pr.get("head_sha"))
    if (authority.get("canonical_branch") is not None
            and authority.get("canonical_branch") != facts.canonical_branch):
        return "authority canonical_branch %r != live %r" % (
            authority.get("canonical_branch"), facts.canonical_branch)
    max_rounds = (facts.owner_dispatch.data or {}).get("max_rounds")
    round_no = authority.get("correction_round")
    if isinstance(max_rounds, int) and isinstance(round_no, int):
        if round_no > max_rounds:
            return "authority correction_round %d exceeds max_rounds %d" % (
                round_no, max_rounds)
    return None
