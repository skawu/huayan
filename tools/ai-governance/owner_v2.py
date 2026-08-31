#!/usr/bin/env python3
"""Read-only Native-v2 Owner control-loop scanner.

This module is not a scheduler and owns no mutable task state. It derives Owner
actions from canonical GitHub facts only: Work Control v2, append-only Claim v2,
immutable Result v2 and live PR facts. No machine-state/v1 or legacy Ready block
is consulted as ordinary Authority.
"""
from __future__ import annotations

import argparse
import json
import sys
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
from pathlib import Path
from typing import Any, Sequence

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

SLA = timedelta(hours=48)

OWNER_REVIEW = "waiting-review"
OWNER_RECLAIM = "reclaim"
OWNER_HEALTH_REVIEW = "task-health-review"
OWNER_READY = "ready"
OWNER_EXECUTING = "executing"
OWNER_BLOCKED = "blocked"
OWNER_COMPLETED = "completed"
OWNER_INVALID = "invalid"


class OwnerScanError(RuntimeError):
    pass


@dataclass(frozen=True)
class OwnerItem:
    issue: int
    work_goal_id: str
    package_id: str
    dispatch_id: str
    revision: int
    round: int
    state: str
    action: str
    reason: str
    active_pr: int | None = None
    head_sha: str | None = None
    timeout_count: int = 0

    def as_dict(self) -> dict[str, Any]:
        return {
            "issue": self.issue,
            "work_goal_id": self.work_goal_id,
            "package_id": self.package_id,
            "dispatch_id": self.dispatch_id,
            "revision": self.revision,
            "round": self.round,
            "state": self.state,
            "action": self.action,
            "reason": self.reason,
            "active_pr": self.active_pr,
            "head_sha": self.head_sha,
            "timeout_count": self.timeout_count,
        }


def _time(value: str) -> datetime:
    dt = datetime.fromisoformat(value.replace("Z", "+00:00"))
    return dt if dt.tzinfo else dt.replace(tzinfo=timezone.utc)


def _valid_claim(claim: dict[str, Any], control: wc.WorkControlV2) -> bool:
    required = (
        "claim_id", "issue", "package_id", "dispatch_id", "agent_id",
        "claimed_at", "lease_until", "round", "start_sha",
    )
    if any(claim.get(k) in (None, "") for k in required):
        return False
    if claim.get("issue") != control.issue or claim.get("package_id") != control.package_id:
        return False
    try:
        _time(str(claim["claimed_at"]))
        _time(str(claim["lease_until"]))
    except (TypeError, ValueError):
        return False
    return True


def _valid_result(result: dict[str, Any], control: wc.WorkControlV2) -> bool:
    required = (
        "result_id", "issue", "work_goal_id", "package_id", "dispatch_id",
        "status", "round", "agent_id", "evidence",
    )
    if any(result.get(k) in (None, "") for k in required):
        return False
    if not isinstance(result.get("evidence"), dict) or not result["evidence"]:
        return False
    return (
        result.get("issue") == control.issue
        and result.get("work_goal_id") == control.work_goal_id
        and result.get("package_id") == control.package_id
    )


def timeout_generations(control: wc.WorkControlV2, claims: list[dict[str, Any]],
                        results: list[dict[str, Any]], *,
                        now: datetime | None = None) -> list[str]:
    """Derive monotonic timed-out dispatch generations from immutable history."""
    now = now or datetime.now(timezone.utc)
    valid_claims = [c for c in claims if _valid_claim(c, control)]
    valid_results = [r for r in results if _valid_result(r, control)]
    result_dispatches = {str(r["dispatch_id"]) for r in valid_results}
    oldest_claim: dict[str, datetime] = {}
    for claim in valid_claims:
        dispatch = str(claim["dispatch_id"])
        claimed = _time(str(claim["claimed_at"]))
        if dispatch not in oldest_claim or claimed < oldest_claim[dispatch]:
            oldest_claim[dispatch] = claimed
    timed_out = [
        dispatch for dispatch, claimed in oldest_claim.items()
        if dispatch not in result_dispatches and now - claimed > SLA
    ]
    timed_out.sort(key=lambda d: (oldest_claim[d], d))
    return timed_out


def _exact_waiting_review(control: wc.WorkControlV2,
                          results: list[dict[str, Any]],
                          related_prs: list[dict[str, Any]]) -> tuple[int, str] | None:
    current = [r for r in results if r.get("dispatch_id") == control.dispatch_id]
    if not current:
        return None
    for result in current:
        if not _valid_result(result, control):
            raise OwnerScanError("current-dispatch Result v2 is malformed or lacks evidence")
    canonical, conflict = wc.current_result(current, control.dispatch_id)
    if conflict:
        raise OwnerScanError(conflict)
    if canonical is None or canonical.get("status") != "waiting-review":
        return None
    pr_num = canonical.get("active_pr")
    head_sha = canonical.get("head_sha")
    if not isinstance(pr_num, int) or pr_num <= 0 or not isinstance(head_sha, str):
        raise OwnerScanError("waiting-review Result lacks active_pr/head_sha")
    matches = [p for p in related_prs if p.get("number") == pr_num]
    if len(matches) != 1:
        raise OwnerScanError("waiting-review PR missing or ambiguous")
    pr = matches[0]
    expected_branch = nv.canonical_branch(control.issue, control.route)
    if pr.get("branch") != expected_branch or pr.get("base") != "main":
        raise OwnerScanError("waiting-review PR branch/base mismatch")
    if str(pr.get("head_sha") or "").lower() != head_sha.lower():
        raise OwnerScanError("waiting-review Result head is stale vs live PR")
    return pr_num, head_sha.lower()


def classify(control: wc.WorkControlV2, *, claims: list[dict[str, Any]],
             results: list[dict[str, Any]], related_prs: list[dict[str, Any]],
             now: datetime | None = None) -> OwnerItem:
    now = now or datetime.now(timezone.utc)
    if control.state == wc.STATE_COMPLETED:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_COMPLETED, "Work Control completed")
    if control.state == wc.STATE_BLOCKED:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_HEALTH_REVIEW,
                         "Work Control blocked; Owner task-health review required")
    if control.state != wc.STATE_READY:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_INVALID, "unsupported Owner-loop state")

    waiting = _exact_waiting_review(control, results, related_prs)
    timed_out = timeout_generations(control, claims, results, now=now)
    if waiting is not None:
        pr, head = waiting
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_REVIEW,
                         "current Result v2 exactly matches live PR/head",
                         active_pr=pr, head_sha=head, timeout_count=len(timed_out))

    current_claims = [c for c in claims
                      if c.get("dispatch_id") == control.dispatch_id
                      and _valid_claim(c, control)]
    current_results = [r for r in results
                       if r.get("dispatch_id") == control.dispatch_id]
    if any(not _valid_result(r, control) for r in current_results):
        raise OwnerScanError("current-dispatch Result v2 malformed")

    # Result exists but is not waiting-review: Owner action is explicit, never
    # inferred from PR presence alone.
    if current_results:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_BLOCKED,
                         "current Result v2 requires explicit Owner action",
                         timeout_count=len(timed_out))

    current_timed_out = control.dispatch_id in timed_out
    if current_timed_out:
        if len(timed_out) >= 2:
            return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                             control.dispatch_id, control.revision, control.round,
                             control.state, OWNER_HEALTH_REVIEW,
                             "second-or-later 48h timeout; automatic retry forbidden",
                             timeout_count=len(timed_out))
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_RECLAIM,
                         "first 48h timeout; same task may be safely reclaimed",
                         timeout_count=1)

    if current_claims:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_EXECUTING,
                         "current dispatch has Claim v2 and no Result v2",
                         timeout_count=len(timed_out))

    return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                     control.dispatch_id, control.revision, control.round,
                     control.state, OWNER_READY,
                     "ready generation has no current Claim/Result",
                     timeout_count=len(timed_out))


def scan(*, now: datetime | None = None) -> dict[str, Any]:
    issues = nv.fetch_open_issues()
    all_prs = nv.fetch_open_prs()
    items: list[OwnerItem] = []
    excluded: list[dict[str, Any]] = []
    for issue in issues:
        number = issue.get("number")
        body = str(issue.get("body") or "")
        control, code, diag = wc.parse_work_control(body)
        if control is None:
            if wc.V2_MARKER in body:
                excluded.append({"issue": number, "code": code, "reason": diag})
            continue
        if control.issue != number:
            excluded.append({"issue": number, "code": wc.WC2_MALFORMED,
                             "reason": "Work Control issue identity mismatch"})
            continue
        try:
            comments = nv.fetch_comments(int(number))
            claim_ok, claims = nv._extract_blocks(comments, nv.CLAIM_MARKER, "huayan_claim")
            result_ok, results = nv._extract_blocks(comments, nv.RESULT_MARKER, "huayan_result")
            if not claim_ok or not result_ok:
                raise OwnerScanError("Claim/Result comment facts unreadable")
            branch = nv.canonical_branch(int(number), control.route)
            related = nv._associated_prs(int(number), branch, all_prs)
            items.append(classify(control, claims=claims, results=results,
                                  related_prs=related, now=now))
        except (nv.NativeV2Error, OwnerScanError, ValueError) as exc:
            excluded.append({"issue": number, "code": "OWNER-V2-BLOCK", "reason": str(exc)})

    rank = {OWNER_REVIEW: 0, OWNER_RECLAIM: 1, OWNER_HEALTH_REVIEW: 2,
            OWNER_BLOCKED: 3, OWNER_READY: 4, OWNER_EXECUTING: 5,
            OWNER_COMPLETED: 6, OWNER_INVALID: 7}
    items.sort(key=lambda x: (rank.get(x.action, 99), x.issue))
    return {"ok": True, "items": [item.as_dict() for item in items],
            "excluded": excluded}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    try:
        result = scan()
    except (nv.NativeV2Error, OwnerScanError) as exc:
        print(json.dumps({"ok": False, "code": "OWNER-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
