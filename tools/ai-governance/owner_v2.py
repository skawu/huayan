#!/usr/bin/env python3
"""Read-only Native-v2 Owner control-loop scanner.

This module owns no mutable task state. Owner actions are derived from the one
Work Control v2, append-only Claim/Result v2 and live PR facts. Task-health
recovery is derived from Claim epochs on the SAME dispatch; it never creates a
second timeout counter or dispatch authority.
"""
from __future__ import annotations

import argparse
import json
import sys
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Sequence

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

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


def _exact_waiting_review(control: wc.WorkControlV2,
                          results: list[dict[str, Any]],
                          related_prs: list[dict[str, Any]]) -> tuple[int, str] | None:
    current = [r for r in results if r.get("dispatch_id") == control.dispatch_id]
    if not current:
        return None
    canonical, conflict = wc.current_result(current, control.dispatch_id)
    if conflict:
        raise OwnerScanError(conflict)
    if canonical is None or canonical.get("status") != "waiting-review":
        return None
    if (canonical.get("issue") != control.issue
            or canonical.get("work_goal_id") != control.work_goal_id
            or canonical.get("package_id") != control.package_id
            or canonical.get("round") != control.round):
        raise OwnerScanError("current Result v2 identity does not match Work Control")
    pr_num = canonical.get("active_pr")
    head_sha = canonical.get("head_sha")
    if not isinstance(pr_num, int) or pr_num <= 0 or not isinstance(head_sha, str):
        raise OwnerScanError("waiting-review Result lacks active_pr/head_sha")
    matches = [p for p in related_prs if p.get("number") == pr_num]
    if len(related_prs) != 1 or len(matches) != 1:
        raise OwnerScanError("waiting-review delivery PR missing/ambiguous")
    pr = matches[0]
    if pr.get("base") != "main":
        raise OwnerScanError("waiting-review PR base mismatch")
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
    if control.state in {wc.STATE_BLOCKED, wc.STATE_NEEDS_DECISION}:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_HEALTH_REVIEW,
                         "Work Control requires explicit Owner task-health/decision action")
    if control.state in {wc.STATE_CANCELLED, wc.STATE_SUPERSEDED}:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_COMPLETED,
                         f"Work Control terminal state={control.state}")
    if control.state != wc.STATE_READY:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_INVALID, "unsupported Owner-loop state")

    waiting = _exact_waiting_review(control, results, related_prs)
    if waiting is not None:
        pr, head = waiting
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_REVIEW,
                         "current Result v2 exactly matches live delivery PR/head",
                         active_pr=pr, head_sha=head, timeout_count=0)

    current_results = [r for r in results if r.get("dispatch_id") == control.dispatch_id]
    if current_results:
        # current_result above validated any waiting-review set; other statuses are
        # intentionally explicit Owner work, never inferred from PR presence.
        canonical, conflict = wc.current_result(current_results, control.dispatch_id)
        if conflict:
            raise OwnerScanError(conflict)
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_BLOCKED,
                         f"current Result v2 status={canonical.get('status') if canonical else None} requires Owner action")

    health = wc.claim_health_status(claims, control.dispatch_id, now=now)
    if health.conflict:
        raise OwnerScanError(health.conflict)
    if health.timeout_count >= 2 and health.winner is None:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_HEALTH_REVIEW,
                         "second 48h health epoch expired; third automatic recovery forbidden",
                         timeout_count=health.timeout_count)
    if health.winner is not None:
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_EXECUTING,
                         "current dispatch has live winning Claim v2 and no Result v2",
                         timeout_count=health.timeout_count)

    had_current_claim = any(c.get("dispatch_id") == control.dispatch_id for c in claims)
    if had_current_claim and health.recovery_allowed:
        reason = ("first 48h health expiry; one same-dispatch recovery Claim allowed"
                  if health.timeout_count == 1
                  else "lease expired before 48h health deadline; same-dispatch Claim recovery allowed")
        return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                         control.dispatch_id, control.revision, control.round,
                         control.state, OWNER_RECLAIM, reason,
                         timeout_count=health.timeout_count)

    return OwnerItem(control.issue, control.work_goal_id, control.package_id,
                     control.dispatch_id, control.revision, control.round,
                     control.state, OWNER_READY,
                     "ready generation has no Claim/Result",
                     timeout_count=health.timeout_count)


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
            branch = nv.resolve_delivery_branch(int(number), control.route, all_prs)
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
    parser.parse_args(argv)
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
