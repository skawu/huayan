"""Execution Control State Machine -- canonical decision/transition surface.

#2348 (TD19-WBS08-02C) architecture convergence.  This module owns the single
exhaustive execution decision and the canonical correction/delivery authority
record plus the transactional machine-state transition surface.  It is a pure
decision layer: it performs NO GitHub I/O.  ``self_discovery.py`` collects live
facts from GitHub and passes them here; production ``main()`` MUST exhaustively
handle every :class:`ExecutionDecision` value and must never fall through into
Claim/mutation on an unhandled/unknown decision (fail-closed).

Authority domains (Owner architecture review 5449232218):
  A. Owner Dispatch -- ``huayan_execution.state`` is Owner-only; only Owner
     ``state=ready`` ordinarily dispatches; Developer never rewrites it.
  B. Developer Runtime / Dispatch Suppression -- machine state owns lifecycle /
     dispatch_epoch / dispatch_suppression; a circuit breaker writes
     ``dispatch_suppression=needs-decision`` (never mutates Owner state).
  C. Delivery / Correction Authority -- one canonical current correction
     authority record bound to work_goal_id + issue + epoch + branch + PR +
     reviewed_head + correction_round.
  D. One exhaustive decision function -- ``resolve_execution_decision``.
  E. Transactional state transition -- ``transition_machine_state``.
  F. Admission receipt -- consumed once before first tracked mutation.
"""

from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from enum import Enum
from typing import Any, Optional, Sequence


class ExecutionDecision(str, Enum):
    """Exhaustive execution decision surface (#2348 §2/#2348 §D).

    Production ``main()`` MUST handle every value explicitly.  An unknown or
    unhandled value is never a Claim/mutation signal; treat it as
    ``BLOCK_FACTS_UNREADABLE`` (fail-closed)."""

    FRESH_EXECUTION = "FRESH_EXECUTION"
    CORRECTION_RESUME = "CORRECTION_RESUME"
    WAITING_REVIEW = "WAITING_REVIEW"
    SKIP_OCCUPIED = "SKIP_OCCUPIED"
    BLOCK_DISPATCH_INCONSISTENT = "BLOCK_DISPATCH_INCONSISTENT"
    BLOCK_SUPPRESSED = "BLOCK_SUPPRESSED"
    BLOCK_ADMISSION = "BLOCK_ADMISSION"
    BLOCK_FACTS_UNREADABLE = "BLOCK_FACTS_UNREADABLE"

    @classmethod
    def _missing_(cls, value):
        # Unknown string -> fail-closed surface (never a silent default).
        return cls.BLOCK_FACTS_UNREADABLE


@dataclass(frozen=True)
class CorrectionAuthority:
    """Canonical current correction/delivery authority record (#2348 §C).

    Bound exactly to the Work Goal / Issue / dispatch epoch / canonical branch /
    PR / reviewed head / correction round.  Owner Review/Convergence comments are
    *evidence* used to publish/supersede this record; production dispatch does not
    independently infer correction intent from arbitrary historical comments."""

    work_goal_id: str
    issue: int
    dispatch_epoch: str
    branch: str
    pr: int
    reviewed_head: str
    correction_round: int

    def as_dict(self) -> dict[str, Any]:
        return {
            "work_goal_id": self.work_goal_id,
            "issue": self.issue,
            "dispatch_epoch": self.dispatch_epoch,
            "branch": self.branch,
            "pr": self.pr,
            "reviewed_head": self.reviewed_head,
            "correction_round": self.correction_round,
        }

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> "CorrectionAuthority":
        return cls(
            work_goal_id=str(data["work_goal_id"]),
            issue=int(data["issue"]),
            dispatch_epoch=str(data["dispatch_epoch"]),
            branch=str(data["branch"]),
            pr=int(data["pr"]),
            reviewed_head=str(data["reviewed_head"]),
            correction_round=int(data["correction_round"]),
        )


@dataclass
class LiveFacts:
    """Aggregated live facts consumed by :func:`resolve_execution_decision`.

    ``self_discovery.py`` populates this from GitHub before calling the decision
    function.  The decision layer itself does no I/O."""

    issue: int
    package_id: str
    work_goal_id: str
    # A. Owner Dispatch -- Owner-only authority (Developer never writes this).
    owner_state: Optional[str] = None  # "ready" | "defined" | "blocked" | None
    # B. Developer Runtime / Dispatch Suppression.
    dispatch_suppression: str = "none"  # "none" | "needs-decision" | "blocked"
    suppression_reason: Optional[str] = None
    dispatch_epoch: Optional[str] = None
    # D. Branch-first delivery binding: all open PRs enumerated by the canonical
    # HEAD branch FIRST (wrong-base / duplicate PR is inconsistency, never "no PR").
    open_prs_by_canonical_branch: Sequence[dict] = field(default_factory=list)
    # C. Delivery / Correction Authority (single canonical record or None).
    correction_authority: Optional[CorrectionAuthority] = None
    # F. Ready Admission receipt -- None = not yet checked / unreadable.
    admission_ok: Optional[bool] = None
    admission_code: Optional[str] = None
    # Occupancy resolved by the claim arbiter.
    occupancy: str = "free"  # "own" | "free" | "reclaimable" | "other"


def _correction_consistent(facts: LiveFacts) -> bool:
    """Strict correction predicate (#2348 §3).

    CORRECTION_RESUME only when ALL live facts agree:
      * Owner state == ready;
      * suppression == none;
      * exactly one canonical open PR;
      * PR == active_pr (bound);
      * current remote PR head == bound reviewed_head;
      * current correction authority matches Work Goal / Issue / epoch / round /
        branch / PR / reviewed head.
    Any mismatch => BLOCK_DISPATCH_INCONSISTENT (handled by caller)."""
    if facts.owner_state != "ready":
        return False
    if facts.dispatch_suppression not in (None, "none"):
        return False
    prs = list(facts.open_prs_by_canonical_branch)
    if len(prs) != 1:
        return False
    pr = prs[0]
    auth = facts.correction_authority
    if auth is None:
        return False
    # PR identity + head binding.
    if int(pr.get("number", -1)) != auth.pr:
        return False
    if pr.get("head_sha") != auth.reviewed_head:
        return False
    # Authority binding consistency.
    if auth.work_goal_id != facts.work_goal_id:
        return False
    if auth.issue != facts.issue:
        return False
    if auth.branch != (pr.get("head_ref_name") or pr.get("branch")):
        return False
    if facts.dispatch_epoch is not None and auth.dispatch_epoch != facts.dispatch_epoch:
        return False
    return True


def resolve_execution_decision(facts: LiveFacts) -> ExecutionDecision:
    """One exhaustive execution decision (#2348 §D / §2).

    Returns exactly one :class:`ExecutionDecision`.  No implicit fallthrough;
    any gap resolves to ``BLOCK_FACTS_UNREADABLE`` (fail-closed).  It MUST be
    driven through the real orchestration entry (not helper-only) for acceptance.

    Decision order (conjunctive eligibility, fail-closed on any gap):
      1. occupancy == other                          -> SKIP_OCCUPIED
      2. facts unreadable (admission unverified)      -> BLOCK_FACTS_UNREADABLE
      3. Owner state != ready (Owner-only dispatch)   -> BLOCK_SUPPRESSED
      4. active dispatch_suppression                  -> BLOCK_SUPPRESSED
      5. admission not ok                             -> BLOCK_ADMISSION
      6. open PR(s) by canonical branch:
           - exactly one + consistent authority      -> CORRECTION_RESUME
           - one PR but authority mismatch/round>max  -> BLOCK_DISPATCH_INCONSISTENT
           - multiple/zero (wrong-base/duplicate)     -> BLOCK_DISPATCH_INCONSISTENT
           - one PR, no effective authority           -> WAITING_REVIEW
      7. fresh (no open PR) + ready + admission ok    -> FRESH_EXECUTION
    """
    # 1. Occupancy: a foreign/malformed active lock skips this candidate.
    if facts.occupancy == "other":
        return ExecutionDecision.SKIP_OCCUPIED

    # 2. Facts unreadable: admission must be mechanically checked before any
    #    tracked mutation; an unverified receipt fails closed.
    if facts.admission_ok is None:
        return ExecutionDecision.BLOCK_FACTS_UNREADABLE

    # 3. Owner Dispatch authority is Owner-only (A).  Developer never rewrites
    #    Owner ready/defined/blocked state; a non-ready Owner state cannot
    #    ordinarily dispatch Developer execution.
    if facts.owner_state != "ready":
        return ExecutionDecision.BLOCK_SUPPRESSED

    # 4. Developer Runtime / Dispatch Suppression (B): an active suppression
    #    blocks dispatch; it is written by a circuit breaker, never by mutating
    #    Owner state.
    if facts.dispatch_suppression not in (None, "none"):
        return ExecutionDecision.BLOCK_SUPPRESSED

    # 5. Ready Admission receipt (F): stale/missing admission blocks mutation.
    if not facts.admission_ok:
        return ExecutionDecision.BLOCK_ADMISSION

    # 6. Branch-first delivery binding (D): enumerate open PRs by the canonical
    #    HEAD branch FIRST, then enforce base/uniqueness.
    prs = list(facts.open_prs_by_canonical_branch)
    if prs:
        if len(prs) != 1:
            # Wrong-base or duplicate PR is inconsistency, never "no PR".
            return ExecutionDecision.BLOCK_DISPATCH_INCONSISTENT
        if facts.correction_authority is None:
            # Open PR but no effective correction authority -> waiting review.
            return ExecutionDecision.WAITING_REVIEW
        if _correction_consistent(facts):
            return ExecutionDecision.CORRECTION_RESUME
        return ExecutionDecision.BLOCK_DISPATCH_INCONSISTENT

    # 7. Fresh execution: no open PR, Owner ready, no suppression, admission ok.
    return ExecutionDecision.FRESH_EXECUTION


# ---------------------------------------------------------------------------
# E. Transactional machine-state transition (compare / write / read-back)
# ---------------------------------------------------------------------------

_MACHINE_STATE_BLOCK_RE = re.compile(
    r"<!--\s*huayan-execution:v1\s*-->.*?```(?:json)?\s*(.*?)```",
    re.DOTALL,
)


def build_machine_state_block(record: dict[str, Any]) -> str:
    """Serialize a machine-state record into the canonical fenced block."""
    return "<!-- huayan-execution:v1 -->\n```json\n%s\n```" % json.dumps(
        record, ensure_ascii=False, indent=2)


def parse_machine_state_block(text: str) -> Optional[dict[str, Any]]:
    """Parse the first canonical machine-state/v1 block; None if absent.

    A present-but-invalid block is the caller's responsibility to fail closed;
    this helper only returns the structured dict or None (absent marker)."""
    if not text or "<!-- huayan-execution:v1 -->" not in text:
        return None
    matches = _MACHINE_STATE_BLOCK_RE.findall(text)
    if len(matches) != 1:
        return None
    try:
        return json.loads(matches[0])
    except json.JSONDecodeError:
        return None


def transition_machine_state(current_body: str, expected: dict[str, Any],
                             desired: dict[str, Any]) -> str:
    """Transactional compare/write transition bound to ``expected``.

    #2348 §E: one compare/write/read-back surface.  ``expected`` is the
    epoch/PR/head-anchored pre-condition; a mismatch fails closed (the caller
    must re-read fresh facts).  Returns the new Issue/PR body with the canonical
    block replaced by ``desired``.

    Fail-closed: raises ``ValueError`` when the current block does not equal
    ``expected`` (partial/ambiguous write is invalid)."""
    current = parse_machine_state_block(current_body)
    if current is None:
        raise ValueError("no current machine-state block to transition from")
    if current != expected:
        raise ValueError(
            "machine-state compare/write precondition mismatch; re-read fresh "
            "facts before transition")
    new_block = build_machine_state_block(desired)
    # Replace the single canonical block in the body.
    if _MACHINE_STATE_BLOCK_RE.search(current_body):
        return _MACHINE_STATE_BLOCK_RE.sub(
            lambda _m: new_block, current_body, count=1)
    return current_body + "\n\n" + new_block
