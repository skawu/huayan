#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 production resolver (#2374 frozen order) -- exhaustive, fail-closed.

#2399 TD19-WBS08-07.6 invariant E: the production resolver MUST mechanically
keep the frozen #2374 evaluation order:

    0. carrier classification
    1. Owner ready
    2. Runtime suppression / lifecycle consistency
    3. Admission PASS
    4. branch-first PR inventory + uniqueness + base/head binding
    5. PR + exactly-one active correction authority matching
    6. Claim occupancy

``WAITING_REVIEW`` can ONLY be produced after Admission PASS AND PR-binding
verification (PR #2398 review blocker 5: a runtime ``lifecycle=waiting-review``
returned before Admission/PR checks and masked stale/failed Admission or
wrong-base/duplicate-PR conditions).  The runtime lifecycle value is treated as
a plain FACT here -- it can never promote or bypass steps 3-5.

Every ``BLOCK_*`` / unknown / inconsistent path terminates BEFORE any Claim /
branch / source mutation, and never defaults to a fallthrough decision.

Legacy intake is an EXPLICIT migration state (invariant A): when the canonical
Owner Dispatch carrier is ABSENT but the legacy ``huayan-execution:v1`` payload
is Ready (pre-V3 publication), the resolver returns ``LEGACY_MIGRATION_REQUIRED``
-- it never silently promotes the legacy payload to canonical authority, and a
Developer NEVER migrates/rewrites an Owner carrier.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Dict, List, Optional

from agent_governance import carriers as C

# --------------------------------------------------------------------------- #
# Exhaustive decision enum
# --------------------------------------------------------------------------- #

FRESH_EXECUTION = "FRESH_EXECUTION"
RESUME_OWN_CLAIM = "RESUME_OWN_CLAIM"
CORRECTION_RESUME = "CORRECTION_RESUME"
WAITING_REVIEW = "WAITING_REVIEW"
RECLAIM_EXECUTION = "RECLAIM_EXECUTION"
COMPLETED = "COMPLETED"
NO_ELIGIBLE = "NO_ELIGIBLE"

BLOCK_CARRIER_INVALID = "BLOCK_CARRIER_INVALID"
BLOCK_CARRIER_DUPLICATE = "BLOCK_CARRIER_DUPLICATE"
BLOCK_NOT_READY = "BLOCK_NOT_READY"
BLOCK_SUPPRESSED = "BLOCK_SUPPRESSED"
BLOCK_LIFECYCLE_INCONSISTENT = "BLOCK_LIFECYCLE_INCONSISTENT"
BLOCK_ADMISSION_FAILED = "BLOCK_ADMISSION_FAILED"
BLOCK_PR_INVALID = "BLOCK_PR_INVALID"
BLOCK_AUTHORITY_INVALID = "BLOCK_AUTHORITY_INVALID"
BLOCK_CLAIMED_BY_OTHER = "BLOCK_CLAIMED_BY_OTHER"
LEGACY_MIGRATION_REQUIRED = "LEGACY_MIGRATION_REQUIRED"

# Decisions that authorize forward mutation (never produced by a BLOCK path).
MUTATING_DECISIONS = frozenset({
    FRESH_EXECUTION, RESUME_OWN_CLAIM, CORRECTION_RESUME, RECLAIM_EXECUTION,
})
BLOCKING_DECISIONS = frozenset({
    BLOCK_CARRIER_INVALID, BLOCK_CARRIER_DUPLICATE, BLOCK_NOT_READY,
    BLOCK_SUPPRESSED, BLOCK_LIFECYCLE_INCONSISTENT, BLOCK_ADMISSION_FAILED,
    BLOCK_PR_INVALID, BLOCK_AUTHORITY_INVALID, BLOCK_CLAIMED_BY_OTHER,
})
ALL_DECISIONS = frozenset({
    FRESH_EXECUTION, RESUME_OWN_CLAIM, CORRECTION_RESUME, WAITING_REVIEW,
    RECLAIM_EXECUTION, COMPLETED, NO_ELIGIBLE, LEGACY_MIGRATION_REQUIRED,
}) | BLOCKING_DECISIONS


# --------------------------------------------------------------------------- #
# Live facts (canonical inputs, all collected live by the caller)
# --------------------------------------------------------------------------- #

@dataclass
class LiveFacts:
    """Canonical resolver inputs; each carrier input is a CLASSIFICATION."""
    owner_dispatch: C.CarrierClassification
    developer_runtime: C.CarrierClassification
    correction_authority: C.CarrierClassification
    admission_pass: Optional[bool]           # live read-back verified result
    canonical_branch: str
    branch_exists: bool
    # Branch-first PR inventory for the canonical branch (ANY base -- wrong-base
    # PRs must be visible so they can be BLOCKed, #2346 replay).
    open_prs: List[Dict[str, Any]] = field(default_factory=list)
    claim_occupancy: Optional[str] = None    # free | own | other | reclaimable
    legacy_ready: bool = False               # legacy huayan-execution state==ready
    legacy_ready_epoch: Optional[str] = None  # from Owner ready-publication receipt
    issue_open: bool = True                  # CLOSED issues are never eligible


@dataclass(frozen=True)
class Resolution:
    decision: str
    code: str
    reason: str
    order_trace: List[str] = field(default_factory=list)


def _r(decision: str, code: str, reason: str, trace: List[str]) -> Resolution:
    return Resolution(decision=decision, code=code, reason=reason,
                      order_trace=list(trace))


# --------------------------------------------------------------------------- #
# Frozen order resolver
# --------------------------------------------------------------------------- #

def resolve_v3(facts: LiveFacts) -> Resolution:
    """Evaluate the frozen #2374 order and produce exactly ONE decision."""
    trace: List[str] = []

    # --- 0. carrier classification (hard BLOCK before everything) ----------
    trace.append("0:carrier-classification")
    for name, cls in (("owner-dispatch", facts.owner_dispatch),
                      ("developer-runtime", facts.developer_runtime),
                      ("correction-authority", facts.correction_authority)):
        if cls.state == "DUPLICATE":
            return _r(BLOCK_CARRIER_DUPLICATE, "DUP-%s" % name,
                      "%s carrier DUPLICATE: %s" % (name, cls.error), trace)
        if cls.state == "PRESENT_INVALID":
            return _r(BLOCK_CARRIER_INVALID, "INV-%s" % name,
                      "%s carrier PRESENT_INVALID: %s (never collapses to "
                      "ABSENT/VALID)" % (name, cls.error), trace)

    # CLOSED Issue => ineligible regardless of any stale legacy carrier
    # (production incident replay: stale ready/active carriers on CLOSED tasks).
    if not facts.issue_open:
        return _r(NO_ELIGIBLE, "ISSUE-CLOSED",
                  "Issue is CLOSED: no execution authority from any carrier "
                  "state", trace)

    # --- 1. Owner ready ------------------------------------------------------
    trace.append("1:owner-ready")
    if facts.owner_dispatch.is_valid:
        owner_state = facts.owner_dispatch.payload.get("state")
        if owner_state == "completed":
            return _r(COMPLETED, "OWNER-COMPLETED",
                      "Owner Dispatch state=completed", trace)
        if owner_state in ("blocked", "needs-decision", "cancelled", "superseded"):
            return _r(BLOCK_NOT_READY, "OWNER-%s" % owner_state.upper(),
                      "Owner Dispatch state=%s is not executable" % owner_state,
                      trace)
        if owner_state != "ready":
            return _r(BLOCK_NOT_READY, "OWNER-STATE-%s" % owner_state,
                      "Owner Dispatch state=%r is not ready" % owner_state, trace)
        dispatch_epoch = facts.owner_dispatch.payload.get("dispatch_epoch")
    elif facts.owner_dispatch.state == "ABSENT":
        # Explicit legacy migration intake (invariant A): never a silent choice.
        if not facts.legacy_ready:
            return _r(NO_ELIGIBLE, "OWNER-ABSENT-NO-LEGACY",
                      "no canonical Owner Dispatch and no legacy Ready intake",
                      trace)
        trace.append("1:legacy-migration-intake")
        dispatch_epoch = facts.legacy_ready_epoch
        if not dispatch_epoch:
            return _r(LEGACY_MIGRATION_REQUIRED, "LEGACY-NO-EPOCH",
                      "legacy Ready intake lacks an Owner-published epoch; "
                      "canonical migration required before execution", trace)
    else:  # unreachable: hard blocks returned above
        return _r(BLOCK_CARRIER_INVALID, "OWNER-UNKNOWN-CLASS",
                  "unreachable owner-dispatch classification %s"
                  % facts.owner_dispatch.state, trace)

    # --- 2. Runtime suppression / lifecycle consistency ---------------------
    trace.append("2:runtime-consistency")
    if facts.developer_runtime.is_valid:
        payload = facts.developer_runtime.payload
        suppression = payload.get("dispatch_suppression")
        if suppression and suppression != "none":
            return _r(BLOCK_SUPPRESSED, "RUNTIME-SUPPRESSED",
                      "Developer Runtime suppression=%s" % suppression, trace)
        # Runtime state cannot promote Owner state and lifecycle must stay
        # consistent with live delivery facts (no ghost waiting-review).
        if payload.get("lifecycle") == "waiting-review" and not facts.open_prs:
            return _r(BLOCK_LIFECYCLE_INCONSISTENT, "RUNTIME-GHOST-WAITING",
                      "runtime lifecycle=waiting-review but no open PR exists",
                      trace)
        runtime_epoch = payload.get("dispatch_epoch")
        if runtime_epoch and dispatch_epoch and runtime_epoch != dispatch_epoch:
            return _r(BLOCK_LIFECYCLE_INCONSISTENT, "RUNTIME-EPOCH-DRIFT",
                      "runtime dispatch_epoch=%r != Owner %r"
                      % (runtime_epoch, dispatch_epoch), trace)

    # --- 3. Admission PASS (BEFORE any waiting-review, blocker 5) -----------
    trace.append("3:admission")
    if facts.admission_pass is not True:
        return _r(BLOCK_ADMISSION_FAILED, "ADMISSION-NOT-PASS",
                  "Admission is not a live-verified PASS (%r)"
                  % (facts.admission_pass,), trace)

    # --- 4. branch-first PR inventory + uniqueness + base/head binding ------
    trace.append("4:pr-inventory")
    prs = facts.open_prs or []
    if len(prs) > 1:
        return _r(BLOCK_PR_INVALID, "PR-DUPLICATE",
                  "multiple open PRs (%s) for canonical branch %r"
                  % ([p.get("number") for p in prs], facts.canonical_branch),
                  trace)
    wrong_base = [p for p in prs if p.get("base") not in (None, "main")]
    if wrong_base:
        return _r(BLOCK_PR_INVALID, "PR-WRONG-BASE",
                  "open PR #%s for canonical branch targets base %r (not main)"
                  % (wrong_base[0].get("number"), wrong_base[0].get("base")),
                  trace)
    open_pr = prs[0] if prs else None
    if open_pr and not open_pr.get("head_sha"):
        return _r(BLOCK_PR_INVALID, "PR-NO-HEAD",
                  "open PR #%s has no verifiable head" % open_pr.get("number"),
                  trace)
    if open_pr and not facts.branch_exists:
        return _r(BLOCK_PR_INVALID, "PR-WITHOUT-BRANCH",
                  "open PR #%s exists but canonical branch is absent"
                  % open_pr.get("number"), trace)

    # --- 5. PR + exactly-one active correction authority matching -----------
    trace.append("5:correction-authority")
    active_authority: Optional[Dict[str, Any]] = None
    if facts.correction_authority.is_valid:
        payload = facts.correction_authority.payload
        if payload.get("authority_state") == "active":
            active_authority = payload
    elif facts.correction_authority.state == "ABSENT":
        active_authority = None
    else:  # unreachable
        return _r(BLOCK_CARRIER_INVALID, "AUTH-UNKNOWN-CLASS",
                  "unreachable correction-authority classification", trace)

    if open_pr is not None and active_authority is not None:
        # Exactly-one ACTIVE authority must match the live PR facts completely
        # (invariant D).  Any mismatch => BLOCK_AUTHORITY_INVALID, never resume.
        mismatches = []
        if active_authority.get("pr") != open_pr.get("number"):
            mismatches.append("pr=%r != live %r"
                              % (active_authority.get("pr"), open_pr.get("number")))
        if active_authority.get("reviewed_head") != open_pr.get("head_sha"):
            mismatches.append("reviewed_head=%r != live head %r"
                              % (active_authority.get("reviewed_head"),
                                 open_pr.get("head_sha")))
        if active_authority.get("canonical_branch") != facts.canonical_branch:
            mismatches.append("canonical_branch=%r != %r"
                              % (active_authority.get("canonical_branch"),
                                 facts.canonical_branch))
        if dispatch_epoch and active_authority.get("dispatch_epoch") != dispatch_epoch:
            mismatches.append("dispatch_epoch=%r != %r"
                              % (active_authority.get("dispatch_epoch"),
                                 dispatch_epoch))
        if mismatches:
            return _r(BLOCK_AUTHORITY_INVALID, "AUTH-BINDING-MISMATCH",
                      "ACTIVE correction authority binding mismatch: %s"
                      % "; ".join(mismatches), trace)
    if open_pr is not None and active_authority is None:
        # Open PR without an active authority => waiting for independent review.
        # This decision point is reached ONLY after Admission PASS + PR binding
        # checks (frozen order), so it can never mask a failed Admission or a
        # wrong-base/duplicate PR.
        return _r(WAITING_REVIEW, "WAITING-INDEPENDENT-REVIEW",
                  "open PR #%s with no active correction authority; Admission "
                  "PASS and PR binding verified"
                  % (open_pr.get("number"),), trace)
    if open_pr is None and active_authority is not None:
        return _r(BLOCK_AUTHORITY_INVALID, "AUTH-WITHOUT-PR",
                  "ACTIVE correction authority exists but no open PR", trace)

    # --- 6. Claim occupancy --------------------------------------------------
    trace.append("6:claim-occupancy")
    occ = facts.claim_occupancy
    if occ == "other":
        return _r(BLOCK_CLAIMED_BY_OTHER, "CLAIM-OTHER",
                  "package is actively claimed by another agent", trace)
    if occ == "free":
        return _r(FRESH_EXECUTION, "FRESH-EXEC",
                  "canonical Ready + Admission PASS + no open PR + no claim",
                  trace)
    if occ == "reclaimable":
        return _r(RECLAIM_EXECUTION, "RECLAIM-EXEC",
                  "expired claim; reclaim allowed under the same canonical "
                  "branch/PR", trace)
    if occ == "own":
        if open_pr is not None:
            # unreachable: open PR + own claim would have returned at step 5
            return _r(CORRECTION_RESUME, "CORRECTION-RESUME",
                      "own claim + open PR + exactly-one matching ACTIVE "
                      "correction authority", trace)
        return _r(RESUME_OWN_CLAIM, "RESUME-OWN",
                  "own active claim; resume the same execution", trace)
    return _r(BLOCK_LIFECYCLE_INCONSISTENT, "CLAIM-UNKNOWN",
              "claim occupancy %r is not a canonical value" % (occ,), trace)
