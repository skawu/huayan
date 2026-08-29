#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- Resolver v2 (#2443 §5, #2446 §4).

The ONLY production decision model in v2 is four top-level decisions:

    EXECUTE(mode=fresh|resume|correction)
    WAIT(reason=review|owner-action)
    SKIP(...)
    BLOCK(code, reason)

Frozen evaluation (strict, NO default fallthrough; unknown input => BLOCK):

    1. Issue OPEN; exactly-one valid v2 Owner Control; state==ready -> else
       SKIP/BLOCK (CLOSED+stale => SKIP; malformed/duplicate/dual => BLOCK;
       legacy-only => MIGRATION_REQUIRED BLOCK, never EXECUTE).
    2. Admission current PASS -> else BLOCK(ADMISSION).
    3. canonical branch + PR inventory: duplicate/wrong-base/unreadable
       => BLOCK(PR_BINDING).
    4. current-dispatch result: valid waiting-review + exact live PR/head
       => WAIT(review); blocked/needs-decision => BLOCK(RESULT); stale
       dispatch result ignored as history.
    5. mode=fresh: zero PR + Claim free/own/reclaimable => EXECUTE(fresh/
       resume); one PR + no current terminal result + claim own/reclaimable
       => EXECUTE(resume); foreign live Claim => SKIP; unexpected PR binding
       => BLOCK.
    6. mode=correction: exactly one PR REQUIRED; live PR number/head at start
       must equal Owner Control correction.pr/reviewed_head; Claim
       free/own/reclaimable => EXECUTE(correction); foreign Claim => SKIP;
       mismatch => BLOCK(CORRECTION_BINDING).
    7. No fallthrough; unknown input => BLOCK(UNKNOWN).

Inputs are ONLY: Owner Control, live Admission, live Claim comments, canonical
branch + live open PR inventory, latest valid result for current dispatch_id.
Historical review/comment text is NOT runtime authority.
"""
from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Dict, List, Optional, Sequence, Tuple

from agent_governance import work_control_v2 as WC
from agent_governance import claim_v2 as CLAIM
from agent_governance import result_v2 as RV2

# Top-level decisions.
EXECUTE = "EXECUTE"
WAIT = "WAIT"
SKIP = "SKIP"
BLOCK = "BLOCK"

MODES = ("fresh", "resume", "correction")

# BLOCK codes (mechanically replayed in acceptance B).
MIGRATION_REQUIRED = "MIGRATION_REQUIRED"
DUAL_AUTHORITY = "DUAL_AUTHORITY"
CONTROL_INVALID = "CONTROL_INVALID"
ADMISSION = "ADMISSION"
PR_BINDING = "PR_BINDING"
RESULT = "RESULT"
RESULT_CONFLICT = "RESULT_CONFLICT"
CORRECTION_BINDING = "CORRECTION_BINDING"
HEAD_PROVENANCE = "HEAD_PROVENANCE"
UNKNOWN = "UNKNOWN"
OWNER_COMPLETED_PENDING_CLOSURE = "OWNER_COMPLETED_PENDING_CLOSURE"
STALE_READY = "STALE_READY"


@dataclass(frozen=True)
class Resolution:
    decision: str
    code: str = ""
    mode: Optional[str] = None
    reason: str = ""
    order_trace: List[str] = field(default_factory=list)
    detail: Dict[str, Any] = field(default_factory=dict)


def _exec(mode, reason, trace) -> Resolution:
    return Resolution(decision=EXECUTE, code="OK", mode=mode, reason=reason,
                      order_trace=list(trace))


def _wait(reason, trace) -> Resolution:
    return Resolution(decision=WAIT, reason=reason, order_trace=list(trace))


def _skip(code, reason, trace) -> Resolution:
    return Resolution(decision=SKIP, code=code, reason=reason,
                      order_trace=list(trace))


def _block(code, reason, trace, detail=None) -> Resolution:
    return Resolution(decision=BLOCK, code=code, reason=reason,
                      order_trace=list(trace), detail=detail or {})


@dataclass
class LiveFacts:
    """Canonical resolver-v2 inputs (all collected LIVE by the caller)."""
    issue_open: bool = True
    control: WC.ControlClassification = WC.ControlClassification(state="ABSENT")
    dual_authority: bool = False
    legacy_present: bool = False
    admission_pass: Optional[bool] = None
    canonical_branch: str = ""
    branch_exists: bool = False
    open_prs: List[Dict[str, Any]] = field(default_factory=list)
    claims: List[CLAIM.ClaimRecord] = field(default_factory=list)
    results: List[RESULT.ResultRecord] = field(default_factory=list)
    agent_id: str = ""
    # Provenance fact: ancestor graph of the live head (for HEAD_PROVENANCE).
    head_ancestors: Dict[str, List[str]] = field(default_factory=dict)
    live_head: Optional[str] = None
    now_iso: str = ""


def _occupancy(facts: LiveFacts, dispatch_id: str, package_id: str) -> str:
    if facts.now_iso:
        return CLAIM.occupancy(facts.claims, facts.agent_id, package_id,
                               dispatch_id, facts.now_iso)
    # Without a live now, a non-expired claim counts by agent identity only.
    relevant = [c for c in facts.claims
                if c.package_id == package_id and c.dispatch_id == dispatch_id]
    if not relevant:
        return "free"
    latest = relevant[-1]
    return "own" if latest.agent_id == facts.agent_id else "other"


def _single_open_pr(facts: LiveFacts) -> Optional[Tuple[str, Optional[str]]]:
    """Return (number, base) when exactly one open PR exists; else None.

    Duplicate/wrong-base detection is done by the caller against this helper's
    raw inventory; here we only guarantee the simple single-PR shape.
    """
    if len(facts.open_prs) != 1:
        return None
    pr = facts.open_prs[0]
    return pr.get("number"), pr.get("base")


def resolve_v2(facts: LiveFacts) -> Resolution:
    """Evaluate the frozen #2443 §5 order and produce EXACTLY ONE decision."""
    trace: List[str] = []

    # --- 1. Issue OPEN + exactly-one valid Control + state==ready ----------
    trace.append("1:issue-control")
    if not facts.issue_open:
        # CLOSED + stale v1 ready / local branch => SKIP (never EXECUTE).
        return _skip("CLOSED_ISSUE",
                     "Issue is CLOSED; stale ready/branch cannot authorize",
                     trace)
    ctrl = facts.control
    if ctrl.state == "ABSENT":
        if facts.dual_authority:
            return _block(DUAL_AUTHORITY,
                          "v2 Control ABSENT but dual-authority detected", trace)
        if facts.legacy_present:
            return _block(MIGRATION_REQUIRED,
                          "legacy-only task; Owner must migrate to v2 Control",
                          trace)
        return _block(CONTROL_INVALID,
                      "no Owner Control v2 and no legacy authority", trace)
    if ctrl.hard_block:
        return _block(CONTROL_INVALID,
                      "Owner Control v2 %s: %s" % (ctrl.state, ctrl.error), trace)
    if facts.dual_authority:
        return _block(DUAL_AUTHORITY,
                      "legacy executable block coexists with v2 Control; "
                      "no v1/v2 parallel interpretation", trace)
    state = ctrl.payload.get("state")
    if state == "completed":
        return _skip(OWNER_COMPLETED_PENDING_CLOSURE,
                     "Owner Control state=completed while Issue still open; "
                     "pending closure", trace)
    if state != "ready":
        return _skip("CONTROL_NOT_READY",
                     "Owner Control state=%r is not ready" % (state,), trace)
    dispatch_id = ctrl.payload.get("dispatch_id")
    package_id = ctrl.payload.get("package_id")

    # --- 2. Admission current PASS ------------------------------------------
    trace.append("2:admission")
    if facts.admission_pass is not True:
        return _block(ADMISSION,
                      "Admission is not a live-verified PASS (%r)"
                      % (facts.admission_pass,), trace)

    # --- 3. canonical branch + PR inventory ---------------------------------
    trace.append("3:pr-inventory")
    if len(facts.open_prs) > 1:
        return _block(PR_BINDING,
                      "multiple open PRs (%s) for canonical branch %r"
                      % ([p.get("number") for p in facts.open_prs],
                         facts.canonical_branch), trace)
    wrong_base = [p for p in facts.open_prs if p.get("base") not in (None, "main")]
    if wrong_base:
        return _block(PR_BINDING,
                      "open PR #%s targets base %r (not main)"
                      % (wrong_base[0].get("number"), wrong_base[0].get("base")),
                      trace)
    open_pr = facts.open_prs[0] if facts.open_prs else None
    if open_pr and not facts.branch_exists:
        return _block(PR_BINDING,
                      "open PR #%s exists but canonical branch is absent"
                      % open_pr.get("number"), trace)
    if open_pr and not open_pr.get("head_sha"):
        return _block(PR_BINDING,
                      "open PR #%s has no verifiable head" % open_pr.get("number"),
                      trace)

    # --- 4. current-dispatch result ------------------------------------------
    trace.append("4:current-result")
    conflict = RV2.detect_conflict(facts.results, dispatch_id, package_id)
    if conflict:
        return _block(RESULT_CONFLICT, conflict, trace)
    current_result = RV2.latest_for_dispatch(facts.results, dispatch_id,
                                             package_id)
    if current_result is not None:
        status = current_result.status
        if status == "waiting-review":
            if open_pr is not None \
                    and open_pr.get("number") == current_result.active_pr \
                    and open_pr.get("head_sha") == current_result.head_sha:
                return _wait("review: valid waiting-review result matches "
                             "live PR/head", trace)
            return _block(PR_BINDING,
                          "waiting-review result does not match live PR/head",
                          trace)
        if status in ("blocked", "needs-decision"):
            return _block(RESULT,
                          "current-dispatch result=%s" % status, trace)

    # --- 5/6. mode-driven execution + Claim occupancy + provenance ----------
    mode = ctrl.payload.get("mode")
    claim_occ = _occupancy(facts, dispatch_id, package_id)

    # HEAD provenance: live head must equal-or-descend-from Claim start_sha
    # when a current-dispatch claim exists with a start_sha (HEAD_PROVENANCE).
    current_claims = [c for c in facts.claims
                      if c.package_id == package_id
                      and c.dispatch_id == dispatch_id]
    if current_claims:
        start_sha = current_claims[-1].start_sha
        live = facts.live_head or (open_pr.get("head_sha") if open_pr else None)
        if live and start_sha:
            if not CLAIM.head_descends_from(live, start_sha,
                                            facts.head_ancestors):
                return _block(HEAD_PROVENANCE,
                              "live head %r does not descend from Claim "
                              "start_sha %r" % (live, start_sha), trace)

    if mode == "fresh":
        trace.append("5:fresh")
        if claim_occ == "other":
            return _skip("CLAIM_FOREIGN",
                         "foreign live Claim blocks fresh execution", trace)
        if open_pr is None:
            return _exec("fresh" if claim_occ == "free" else "resume",
                         "no open PR; claim=%s" % claim_occ, trace)
        # one PR + no current terminal result + claim own/reclaimable.
        # #2446 Round-2 blocker 6: resume on an EXISTING PR requires a
        # live/expired own claim (own/reclaimable), NEVER claim_occ=free.  A
        # 'free' occupancy with an open PR is an unexpected PR binding (the
        # open PR implies a prior dispatch started the work); BLOCK, don't
        # silently resume.
        if claim_occ in ("own", "reclaimable"):
            return _exec("resume",
                         "open PR with no terminal result; claim=%s"
                         % claim_occ, trace)
        return _block(PR_BINDING,
                      "unexpected PR binding for fresh mode (claim=%s; an "
                      "existing PR requires own/reclaimable, not free)"
                      % claim_occ, trace)

    if mode == "correction":
        trace.append("6:correction")
        if open_pr is None:
            return _block(CORRECTION_BINDING,
                          "correction mode requires exactly one open PR", trace)
        correction = ctrl.payload.get("correction") or {}
        if open_pr.get("number") != correction.get("pr") \
                or open_pr.get("head_sha") != correction.get("reviewed_head"):
            return _block(CORRECTION_BINDING,
                          "live PR/head does not match Owner Control "
                          "correction binding", trace)
        if claim_occ == "other":
            return _skip("CLAIM_FOREIGN",
                         "foreign live Claim blocks correction", trace)
        return _exec("correction",
                     "live PR/head matches correction binding; claim=%s"
                     % claim_occ, trace)

    # --- 7. unknown ---------------------------------------------------------
    trace.append("7:unknown")
    return _block(UNKNOWN,
                  "unrecognized mode %r (no fallthrough)" % (mode,), trace)
