"""Ready Lifecycle & Recovery model (TD19-WBS08-02, Issue #2279).

Ready is the SOLE Owner->Developer dispatch event across the whole package
lifecycle; review corrections are routed by Owner re-Ready of the SAME
package on canonical GitHub facts — never through chat relay. This module is
the machine-decidable core of that model (GitHub-only; no second scheduler,
task DB, daemon, webhook or background service).

Authority split (frozen):

* Owner domain (canonical GitHub facts): ``huayan_execution.state`` in the
  Issue body is the ONLY eligibility source. Only ``state=ready`` packages
  are selectable (R1); ``defined/backlog/blocked/needs-decision/completed``
  never are. Owner writes blocker evidence + re-Ready on review failure
  (R2) and owns merge/completed (R7).
* Developer domain (machine-state/v1 carrier, fields ``lifecycle`` and
  ``correction_round``): the in-flight schedule
  ``ready -> claimed -> executing -> verifying -> waiting_review`` and the
  Owner-fed feedback loop ``waiting_review -> review_failed -> ready[+N]``.
  The carrier is maintained by the existing Runtime Gate chain.

Stable gate codes (171..178 band reserved; never reused):

* GATE171 -- malformed / conflicting lifecycle record (fail-closed)
* GATE172 -- non-ready package selected (eligibility violation)
* GATE173 -- re-Ready correction did not preserve Issue/branch/PR binding
* GATE174 -- correction round not incremented / reset attempted
* GATE175 -- Max Rounds exhausted: no automatic re-Ready
* GATE176 -- recovery facts unreadable / conflicting
* GATE177 -- remote head/base mismatch during recovery (stale base)
* GATE178 -- unknown user state: HOLD, no destructive recovery
"""
from __future__ import annotations

from dataclasses import dataclass
from typing import Any

GATE_OK = "GATE0"
GATE171 = "GATE171"
GATE172 = "GATE172"
GATE173 = "GATE173"
GATE174 = "GATE174"
GATE175 = "GATE175"
GATE176 = "GATE176"
GATE177 = "GATE177"
GATE178 = "GATE178"

# Developer-domain lifecycle states (machine-state/v1 ``lifecycle``).
LC_READY = "ready"
LC_CLAIMED = "claimed"
LC_EXECUTING = "executing"
LC_VERIFYING = "verifying"
LC_WAITING_REVIEW = "waiting-review"
LC_REVIEW_FAILED = "review-failed"
LC_MERGED = "merged"
LC_COMPLETED = "completed"

LIFECYCLE_STATES = frozenset({
    LC_READY, LC_CLAIMED, LC_EXECUTING, LC_VERIFYING,
    LC_WAITING_REVIEW, LC_REVIEW_FAILED, LC_MERGED, LC_COMPLETED,
})

# States that keep the package OUT of Ready selection while work is in
# flight or under review (R1/R5). ``review-failed`` is also excluded: it is
# an Owner-facts state, and the package becomes selectable again ONLY when
# the Owner re-promotes ``huayan_execution.state=ready`` (R2).
NON_SELECTABLE_STATES = frozenset({
    LC_CLAIMED, LC_EXECUTING, LC_VERIFYING, LC_WAITING_REVIEW,
    LC_REVIEW_FAILED, LC_MERGED, LC_COMPLETED,
})

ACTOR_DEVELOPER = "developer"
ACTOR_OWNER = "owner"

# Legal transitions. Developer drives the forward schedule; Owner owns the
# feedback loop and the terminal merge path (R7). ``review_failed -> ready``
# is the re-Ready event and is validated with correction-round rules by
# :func:`evaluate_lifecycle_transition`.
LIFECYCLE_TRANSITIONS: dict[tuple[str, str], frozenset[str]] = {
    (LC_READY, LC_CLAIMED): frozenset({ACTOR_DEVELOPER}),
    (LC_CLAIMED, LC_CLAIMED): frozenset({ACTOR_DEVELOPER}),  # same-agent restart
    (LC_CLAIMED, LC_EXECUTING): frozenset({ACTOR_DEVELOPER}),
    (LC_EXECUTING, LC_VERIFYING): frozenset({ACTOR_DEVELOPER}),
    (LC_VERIFYING, LC_WAITING_REVIEW): frozenset({ACTOR_DEVELOPER}),
    (LC_WAITING_REVIEW, LC_REVIEW_FAILED): frozenset({ACTOR_OWNER}),
    (LC_WAITING_REVIEW, LC_MERGED): frozenset({ACTOR_OWNER}),
    (LC_REVIEW_FAILED, LC_READY): frozenset({ACTOR_OWNER}),  # canonical re-Ready
    (LC_REVIEW_FAILED, LC_CLAIMED): frozenset({ACTOR_DEVELOPER}),  # reclaim after re-Ready evidence
    (LC_MERGED, LC_COMPLETED): frozenset({ACTOR_OWNER}),
}


class LifecycleRecordError(Exception):
    """Raised when the lifecycle carrier is malformed/conflicting (GATE171)."""


@dataclass(frozen=True)
class LifecycleRecord:
    """Parsed machine-state lifecycle carrier (fail-closed constructor)."""

    lifecycle: str
    correction_round: int
    max_rounds: int
    carrier_issue: int
    active_branch: str | None
    active_pr: int | None
    head_sha: str | None

    def as_dict(self) -> dict[str, Any]:
        return {
            "lifecycle": self.lifecycle,
            "correction_round": self.correction_round,
            "max_rounds": self.max_rounds,
            "carrier_issue": self.carrier_issue,
            "active_branch": self.active_branch,
            "active_pr": self.active_pr,
            "head_sha": self.head_sha,
        }


def parse_lifecycle(record: dict | None) -> LifecycleRecord:
    """Parse the machine-state lifecycle carrier. Malformed => GATE171 path.

    Backwards compatible: a legacy record without ``lifecycle`` infers
    ``claimed`` (a record only exists once a package was claimed); without
    ``correction_round`` infers ``1``. Conflicting values (unknown state,
    non-int round, round < 1, round > max_rounds) raise.
    """
    if not isinstance(record, dict):
        raise LifecycleRecordError("lifecycle record is not an object")
    try:
        carrier_issue = int(record["carrier_issue"])
        max_rounds = int(record["max_rounds"])
    except (KeyError, TypeError, ValueError) as exc:
        raise LifecycleRecordError(f"carrier identity unreadable: {exc}") from exc
    if carrier_issue <= 0 or max_rounds <= 0:
        raise LifecycleRecordError(
            f"carrier identity non-positive (issue={carrier_issue}, "
            f"max_rounds={max_rounds})")

    lifecycle = record.get("lifecycle") or LC_CLAIMED
    if lifecycle not in LIFECYCLE_STATES:
        raise LifecycleRecordError(f"unknown lifecycle state {lifecycle!r}")

    raw_round = record.get("correction_round")
    if raw_round is None:
        raw_round = 1
    try:
        correction_round = int(raw_round)
    except (TypeError, ValueError) as exc:
        raise LifecycleRecordError(
            f"correction_round unreadable: {raw_round!r}") from exc
    if correction_round < 1:
        raise LifecycleRecordError(
            f"correction_round must be >= 1, got {correction_round}")
    if correction_round > max_rounds:
        raise LifecycleRecordError(
            f"correction_round {correction_round} exceeds max_rounds "
            f"{max_rounds}")

    branch = record.get("active_branch")
    pr = record.get("active_pr")
    if pr is not None:
        try:
            pr = int(pr)
        except (TypeError, ValueError) as exc:
            raise LifecycleRecordError(f"active_pr unreadable: {pr!r}") from exc
    head = record.get("head_sha")
    if head is not None and not isinstance(head, str):
        raise LifecycleRecordError(f"head_sha unreadable: {head!r}")

    return LifecycleRecord(
        lifecycle=str(lifecycle),
        correction_round=correction_round,
        max_rounds=max_rounds,
        carrier_issue=carrier_issue,
        active_branch=str(branch) if branch else None,
        active_pr=pr,
        head_sha=head,
    )


def evaluate_lifecycle_transition(
    prev: str, nxt: str, actor: str,
    *, correction_round: int = 1, previous_round: int | None = None,
    max_rounds: int | None = None,
) -> dict:
    """Machine-decidable transition check (pure, fail-closed)."""
    if prev not in LIFECYCLE_STATES or nxt not in LIFECYCLE_STATES:
        return _block(GATE171, f"unknown lifecycle state ({prev!r} -> {nxt!r})", {})
    allowed = LIFECYCLE_TRANSITIONS.get((prev, nxt))
    if allowed is None:
        return _block(
            GATE171, f"illegal lifecycle transition {prev!r} -> {nxt!r}",
            {"actor": actor})
    if actor not in allowed:
        return _block(
            GATE171,
            f"transition {prev!r} -> {nxt!r} requires actor in "
            f"{sorted(allowed)}, got {actor!r}",
            {"actor": actor})
    if (prev, nxt) == (LC_REVIEW_FAILED, LC_READY):
        # Canonical re-Ready (R2/R6): round must increment exactly by one;
        # Max Rounds can never be reset or exceeded (a package at max has no
        # automatic re-Ready).
        if previous_round is not None:
            if correction_round != previous_round + 1:
                return _block(
                    GATE174,
                    "re-Ready must increment the correction round exactly by "
                    f"one (previous={previous_round}, "
                    f"given={correction_round})",
                    {})
            if max_rounds is not None and correction_round > max_rounds:
                return _block(
                    GATE175,
                    f"correction round {correction_round} exceeds max_rounds "
                    f"{max_rounds}; no automatic re-Ready (R6)",
                    {})
    return _allow({"prev": prev, "next": nxt, "actor": actor})


def _next_round(previous_round: int, correction_round: int,
                max_rounds: int | None) -> dict | None:
    if correction_round != previous_round + 1:
        return _block(
            GATE174,
            "re-Ready must increment the correction round exactly by one "
            f"(previous={previous_round}, given={correction_round})",
            {})
    if max_rounds is not None and correction_round > max_rounds:
        return _block(
            GATE175,
            f"correction round {correction_round} exceeds max_rounds "
            f"{max_rounds}; no automatic re-Ready (R6)",
            {})
    return None


def eligible_for_ready_selection(
    owner_state: str | None, record: LifecycleRecord | None,
) -> dict:
    """R1+R5: can Self-discovery select this package right now?

    Owner domain gates first (``huayan_execution.state``), then the
    Developer-domain lifecycle must not hold the package in-flight.
    """
    if owner_state != LC_READY:
        return _block(
            GATE172,
            f"owner package state is {owner_state!r}; only state=ready is "
            "the Developer dispatch event (R1)",
            {"owner_state": owner_state})
    if record is not None and record.lifecycle in NON_SELECTABLE_STATES:
        return _block(
            GATE172,
            f"package lifecycle is {record.lifecycle!r}; in-flight/review "
            "packages are not selectable until Owner re-Ready (R1/R5)",
            {"lifecycle": record.lifecycle,
             "correction_round": record.correction_round})
    return _allow({
        "owner_state": owner_state,
        "lifecycle": record.lifecycle if record else None,
    })


def _block(code: str, reason: str, evidence: dict) -> dict:
    return {"ok": False, "code": code, "reason": reason, "evidence": evidence}


def _allow(evidence: dict) -> dict:
    return {"ok": True, "code": GATE_OK,
            "reason": "lifecycle decision PASS", "evidence": evidence}


# ---------------------------------------------------------------------------
# Recovery resolver (GitHub-only; chat/local/memory never task authority, R4)
# ---------------------------------------------------------------------------
@dataclass(frozen=True)
class RecoveryFacts:
    """Mechanically collected recovery facts (GitHub + local git only)."""

    record: LifecycleRecord
    owner_state: str | None
    # GitHub facts
    open_pr_number: int | None
    open_pr_head_sha: str | None
    open_pr_head_branch: str | None
    remote_main_sha: str | None
    base_is_ancestor_of_head: bool | None
    claim_winner_agent: str | None
    claim_active: bool
    # Local workspace facts
    local_branch_exists: bool
    local_head_sha: str | None
    local_dirty: bool
    nested_worktree: bool


@dataclass(frozen=True)
class RecoveryDecision:
    action: str          # resume-pr | resume-branch | reclaim | re-anchor | hold | block
    code: str
    reason: str
    evidence: dict

    def as_dict(self) -> dict:
        return {"action": self.action, "code": self.code,
                "reason": self.reason, "evidence": self.evidence}


def evaluate_recovery(f: RecoveryFacts) -> RecoveryDecision:
    """Fail-closed recovery decision over the 13 canonical scenarios.

    Frozen rules: GitHub facts first; base/head mismatch fail-closed (GATE177);
    unknown user state HOLD (GATE178); malformed record GATE171 path via the
    caller (record already parsed); waiting-review excluded (R5).
    """
    ev: dict[str, Any] = {"record": f.record.as_dict(),
                          "owner_state": f.owner_state}
    if f.record.lifecycle == LC_WAITING_REVIEW:
        return RecoveryDecision(
            "block", GATE172,
            "package is waiting-review; it is excluded from Ready selection "
            "and must not be resumed (R5)",
            ev)
    if f.owner_state != LC_READY:
        return RecoveryDecision(
            "block", GATE172,
            f"owner package state {f.owner_state!r} is not the dispatch "
            "event; only state=ready authorizes Developer execution (R1)",
            ev)
    if f.nested_worktree:
        return RecoveryDecision(
            "hold", GATE178,
            "repo-internal nested worktree detected; recovery must not touch "
            "an ambiguous workspace shape (#2333 GATE156 semantics)",
            ev)
    if f.local_dirty:
        return RecoveryDecision(
            "hold", GATE178,
            "local checkout carries unknown user state; HOLD and isolate — "
            "no destructive cleanup during recovery",
            ev)
    if f.base_is_ancestor_of_head is not True:
        return RecoveryDecision(
            "re-anchor", GATE177,
            "remote main advanced beyond the package base; the existing PR "
            "head must be re-anchored (Owner-owned merge semantics) before "
            "the correction round continues",
            ev)
    if f.open_pr_number is not None:
        # R3: recover the EXISTING PR binding (never a successor).
        if f.record.active_pr is not None and \
                f.record.active_pr != f.open_pr_number:
            return RecoveryDecision(
                "block", GATE173,
                f"recovery PR #{f.open_pr_number} does not match the "
                f"carrier binding #{f.record.active_pr}",
                ev)
        if f.record.head_sha and f.open_pr_head_sha and \
                f.record.head_sha != f.open_pr_head_sha:
            # PR head changed while offline (scenario 5): remote head is the
            # authority; resume from it.
            return RecoveryDecision(
                "resume-pr", GATE_OK,
                f"resume from OPEN PR #{f.open_pr_number} at its REMOTE head "
                f"{f.open_pr_head_sha[:12]}… (head changed while offline; "
                "GitHub is authoritative, local is not)",
                {**ev, "remote_head": f.open_pr_head_sha})
        return RecoveryDecision(
            "resume-pr", GATE_OK,
            f"resume from OPEN PR #{f.open_pr_number} (R3: same "
            "Issue/branch/PR binding preserved)",
            ev)
    if f.record.active_pr is not None:
        return RecoveryDecision(
            "block", GATE176,
            f"carrier binds PR #{f.record.active_pr} but no OPEN PR exists "
            "on GitHub; recovery facts conflict (fail-closed)",
            ev)
    if not f.local_branch_exists:
        return RecoveryDecision(
            "block", GATE176,
            "neither OPEN PR nor local task branch exists; the canonical "
            "branch must be recreated from GitHub facts before execution",
            ev)
    if f.claim_active and f.claim_winner_agent:
        return RecoveryDecision(
            "resume-branch", GATE_OK,
            "active claim with live local branch: same-agent restart resumes "
            "the branch (R4: GitHub claim facts are the authority)",
            ev)
    if not f.claim_active:
        return RecoveryDecision(
            "reclaim", GATE_OK,
            "claim expired/lost: package is re-claimable through the normal "
            "arbitration (same Issue/branch/PR binding, R3/R4)",
            ev)
    return RecoveryDecision(
        "block", GATE176, "unresolvable recovery fact combination", ev)
