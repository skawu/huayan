#!/usr/bin/env python3
"""Read-only Native-v2 Owner control-loop scanner.

Owner actions derive only from Work Control v2, append-only Claim/Result v2 and
live GitHub PR/default-branch facts. Diagnostic progress fields are projections
only: they never authorize execution and never reset Task Health.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Mapping, Sequence

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
import native_v2_roles as roles  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

_SHA_RE = re.compile(r"^[0-9a-f]{40}$")
OWNER_REVIEW = "waiting-review"
OWNER_COMPLETE = "complete"
OWNER_RECLAIM = "reclaim"
OWNER_HEALTH_REVIEW = "task-health-review"
OWNER_READY = "ready"
OWNER_EXECUTING = "executing"
OWNER_BLOCKED = "blocked"
OWNER_COMPLETED = "completed"
OWNER_INVALID = "invalid"

#: P0-F hard freeze: the Owner scanner is a READ-ONLY projection of the same
#: canonical work pool. It MUST NOT trigger live E2E validation, create or mutate
#: Work Control state, mark a Work Goal ready-for-merge, or publish any closure.
#: Any final-acceptance / profile gate is frozen and resolved only through the
#: fixed evidence set, never by re-running live validation here.
SCAN_IS_FROZEN_PROJECTION = True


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
    max_rounds: int
    state: str
    action: str
    reason: str
    current_phase: str
    last_progress_at: str | None
    claimed_at: str | None = None
    lease_until: str | None = None
    active_pr: int | None = None
    head_sha: str | None = None
    result_id: str | None = None
    timeout_count: int = 0
    code: str | None = None
    role: str | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "issue": self.issue,
            "work_goal_id": self.work_goal_id,
            "package_id": self.package_id,
            "dispatch_id": self.dispatch_id,
            "revision": self.revision,
            "round": self.round,
            "current_round": self.round,
            "max_rounds": self.max_rounds,
            "state": self.state,
            "action": self.action,
            "reason": self.reason,
            "current_phase": self.current_phase,
            "last_progress_at": self.last_progress_at,
            "claimed_at": self.claimed_at,
            "lease_until": self.lease_until,
            "active_pr": self.active_pr,
            "head_sha": self.head_sha,
            "result_id": self.result_id,
            "timeout_count": self.timeout_count,
            "code": self.code,
        }


def _parse_time(value: Any) -> datetime | None:
    if not isinstance(value, str) or not value.strip():
        return None
    try:
        dt = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError:
        return None
    return dt if dt.tzinfo else dt.replace(tzinfo=timezone.utc)


def _current_claims(control: wc.WorkControlV2,
                    claims: list[dict[str, Any]]) -> list[dict[str, Any]]:
    current = [c for c in claims if c.get("dispatch_id") == control.dispatch_id]
    for claim in current:
        if (claim.get("issue") != control.issue
                or claim.get("package_id") != control.package_id
                or claim.get("round") != control.round):
            raise OwnerScanError("current Claim v2 identity does not match Work Control")
        if (_parse_time(claim.get("claimed_at")) is None
                or _parse_time(claim.get("lease_until")) is None):
            raise OwnerScanError("current Claim v2 timestamps unreadable")
    return current


def _latest_claim(control: wc.WorkControlV2,
                  claims: list[dict[str, Any]]) -> dict[str, Any] | None:
    current = _current_claims(control, claims)
    if not current:
        return None
    return max(current, key=lambda c: (_parse_time(c["claimed_at"]),
                                      str(c.get("claim_id") or "")))


def _result_progress_at(result: dict[str, Any] | None) -> str | None:
    if result is None:
        return None
    value = result.get("published_at")
    return value if _parse_time(value) is not None else None


def _progress_at(result: dict[str, Any] | None,
                 latest_claim: dict[str, Any] | None,
                 merged_completion: dict[str, Any] | None = None) -> str | None:
    if merged_completion is not None:
        merged_at = merged_completion.get("merged_at")
        if _parse_time(merged_at) is not None:
            return str(merged_at)
    result_at = _result_progress_at(result)
    if result_at is not None:
        return result_at
    if latest_claim is not None:
        return str(latest_claim["claimed_at"])
    return None


def _item(control: wc.WorkControlV2, *, action: str, reason: str,
          phase: str, result: dict[str, Any] | None = None,
          latest_claim: dict[str, Any] | None = None,
          merged_completion: dict[str, Any] | None = None,
          active_pr: int | None = None, head_sha: str | None = None,
          timeout_count: int = 0, code: str | None = None) -> OwnerItem:
    return OwnerItem(
        issue=control.issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        dispatch_id=control.dispatch_id,
        revision=control.revision,
        round=control.round,
        max_rounds=control.max_rounds,
        state=control.state,
        action=action,
        reason=reason,
        current_phase=phase,
        last_progress_at=_progress_at(result, latest_claim, merged_completion),
        claimed_at=(str(latest_claim["claimed_at"])
                    if latest_claim is not None else None),
        lease_until=(str(latest_claim["lease_until"])
                     if latest_claim is not None else None),
        active_pr=active_pr,
        head_sha=head_sha,
        result_id=(str(result.get("result_id"))
                   if result and result.get("result_id") else None),
        timeout_count=timeout_count,
        code=code,
        # P0-C: cargo role is bound strictly from the registered agent_id of the
        # live Claim/Result v2. Agent self-asserted roles are never trusted.
        role=roles.autonomous_role_for_agent(
            (result or {}).get("agent_id")
            or (latest_claim or {}).get("agent_id")),
    )


def _current_result(control: wc.WorkControlV2,
                    results: list[dict[str, Any]]) -> dict[str, Any] | None:
    current = [r for r in results if r.get("dispatch_id") == control.dispatch_id]
    if not current:
        return None
    canonical, conflict = wc.current_result(current, control.dispatch_id)
    if conflict:
        raise OwnerScanError(conflict)
    if canonical is None:
        return None
    if (canonical.get("issue") != control.issue
            or canonical.get("work_goal_id") != control.work_goal_id
            or canonical.get("package_id") != control.package_id
            or canonical.get("round") != control.round):
        raise OwnerScanError("current Result v2 identity does not match Work Control")
    return canonical


def _merged_completion_fact(control: wc.WorkControlV2,
                            result: dict[str, Any] | None) -> dict[str, Any] | None:
    if result is None or result.get("status") != "waiting-review":
        return None
    pr_num = result.get("active_pr")
    if not isinstance(pr_num, int) or pr_num <= 0:
        raise OwnerScanError("waiting-review Result lacks active_pr")
    try:
        payload = nv._json(["gh", "api", f"repos/{nv.FULL_REPO}/pulls/{pr_num}"],
                           f"Owner completion PR #{pr_num}")
    except nv.NativeV2Error as exc:
        raise OwnerScanError(str(exc)) from exc
    if not isinstance(payload, dict):
        raise OwnerScanError("completion PR facts unreadable")
    merged_at = payload.get("merged_at")
    if not merged_at:
        return None
    if _parse_time(merged_at) is None:
        raise OwnerScanError("merged PR timestamp unreadable")
    head = payload.get("head") or {}
    base = payload.get("base") or {}
    head_sha = str(head.get("sha") or "").lower()
    merge_sha = str(payload.get("merge_commit_sha") or "").lower()
    if (not _SHA_RE.fullmatch(head_sha) or not _SHA_RE.fullmatch(merge_sha)
            or str(base.get("ref") or "") != nv.DEFAULT_BRANCH):
        raise OwnerScanError(
            "merged PR identity/head/base/merge SHA unreadable or base differs "
            f"from configured default branch {nv.DEFAULT_BRANCH!r}")
    if head_sha != str(result.get("head_sha") or "").lower():
        raise OwnerScanError("merged PR head differs from reviewed Result v2 head")
    tip = nv.fetch_remote_main_sha()
    readable, proven = nv.ancestry_status(merge_sha, tip)
    if not readable:
        raise OwnerScanError("merge->configured-default-branch ancestry unreadable")
    if not proven:
        raise OwnerScanError(
            "merged PR commit is not proven ancestor of configured default branch")
    return {
        "number": pr_num,
        "head_sha": head_sha,
        "merge_sha": merge_sha,
        "merged_at": str(merged_at),
    }


def _exact_waiting_review(control: wc.WorkControlV2,
                          result: dict[str, Any] | None,
                          related_prs: list[dict[str, Any]]) -> tuple[int, str] | None:
    if result is None or result.get("status") != "waiting-review":
        return None
    pr_num = result.get("active_pr")
    head_sha = result.get("head_sha")
    if not isinstance(pr_num, int) or pr_num <= 0 or not isinstance(head_sha, str):
        raise OwnerScanError("waiting-review Result lacks active_pr/head_sha")
    matches = [p for p in related_prs if p.get("number") == pr_num]
    if len(related_prs) != 1 or len(matches) != 1:
        raise OwnerScanError("waiting-review open delivery PR missing/ambiguous")
    pr = matches[0]
    if pr.get("base") != nv.DEFAULT_BRANCH:
        raise OwnerScanError(
            f"waiting-review PR base mismatch; expected {nv.DEFAULT_BRANCH!r}")
    if str(pr.get("head_sha") or "").lower() != head_sha.lower():
        raise OwnerScanError("waiting-review Result head is stale vs live PR")
    return pr_num, head_sha.lower()


def classify(control: wc.WorkControlV2, *, claims: list[dict[str, Any]],
             results: list[dict[str, Any]], related_prs: list[dict[str, Any]],
             now: datetime | None = None,
             merged_completion: dict[str, Any] | None = None) -> OwnerItem:
    now = now or datetime.now(timezone.utc)
    current_result = _current_result(control, results)
    latest_claim = _latest_claim(control, claims)

    if control.state == wc.STATE_COMPLETED:
        return _item(control, action=OWNER_COMPLETED, phase="complete",
                     reason="Work Control completed", result=current_result,
                     latest_claim=latest_claim)
    if control.state in {wc.STATE_BLOCKED, wc.STATE_NEEDS_DECISION}:
        return _item(
            control, action=OWNER_HEALTH_REVIEW, phase="review",
            reason="Work Control requires explicit Owner task-health/decision action",
            result=current_result, latest_claim=latest_claim, code=control.state,
        )
    if control.state in {wc.STATE_CANCELLED, wc.STATE_SUPERSEDED}:
        return _item(
            control, action=OWNER_COMPLETED, phase="complete",
            reason=f"Work Control terminal state={control.state}",
            result=current_result, latest_claim=latest_claim, code=control.state,
        )
    if control.state != wc.STATE_READY:
        return _item(
            control, action=OWNER_INVALID, phase="review",
            reason="unsupported Owner-loop state", result=current_result,
            latest_claim=latest_claim, code="OWNER-V2-INVALID-STATE",
        )

    health = wc.claim_health_status(claims, control.dispatch_id, now=now)
    if health.conflict:
        raise OwnerScanError(health.conflict)

    if merged_completion is not None:
        return _item(
            control, action=OWNER_COMPLETE, phase="complete",
            reason=("reviewed PR merged and merge SHA proven on configured default "
                    "branch; complete same Work Control"),
            result=current_result, latest_claim=latest_claim,
            merged_completion=merged_completion,
            active_pr=merged_completion["number"],
            head_sha=merged_completion["head_sha"],
            timeout_count=health.timeout_count,
        )

    waiting = _exact_waiting_review(control, current_result, related_prs)
    if waiting is not None:
        pr, head = waiting
        return _item(
            control, action=OWNER_REVIEW, phase="review",
            reason="current Result v2 exactly matches live delivery PR/head",
            result=current_result, latest_claim=latest_claim,
            active_pr=pr, head_sha=head, timeout_count=health.timeout_count,
        )

    if current_result is not None:
        return _item(
            control, action=OWNER_BLOCKED, phase="review",
            reason=f"current Result v2 status={current_result.get('status')} requires Owner action",
            result=current_result, latest_claim=latest_claim,
            timeout_count=health.timeout_count, code="RESULT-OWNER-ACTION",
        )

    if health.timeout_count >= 2 and health.winner is None:
        return _item(
            control, action=OWNER_HEALTH_REVIEW, phase="review",
            reason="second 48h health epoch expired; third automatic recovery forbidden",
            latest_claim=latest_claim, timeout_count=health.timeout_count,
            code=wc.B_TASK_HEALTH,
        )
    if health.winner is not None:
        return _item(
            control, action=OWNER_EXECUTING, phase="implement",
            reason="current dispatch has live winning Claim v2 and no Result v2",
            latest_claim=latest_claim, timeout_count=health.timeout_count,
        )

    had_current_claim = latest_claim is not None
    if had_current_claim and health.recovery_allowed:
        reason = ("first 48h health expiry; one same-dispatch recovery Claim allowed"
                  if health.timeout_count == 1
                  else "lease expired before 48h health deadline; same-dispatch Claim recovery allowed")
        return _item(
            control, action=OWNER_RECLAIM, phase="implement", reason=reason,
            latest_claim=latest_claim, timeout_count=health.timeout_count,
        )

    return _item(
        control, action=OWNER_READY, phase="implement",
        reason="ready generation has no Claim/Result",
        latest_claim=latest_claim, timeout_count=health.timeout_count,
    )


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
            current_result = _current_result(control, results)
            merged = _merged_completion_fact(control, current_result)
            branch = nv.resolve_delivery_branch(int(number), control.route, all_prs)
            related = nv._associated_prs(int(number), branch, all_prs)
            items.append(classify(control, claims=claims, results=results,
                                  related_prs=related, now=now,
                                  merged_completion=merged))
        except (nv.NativeV2Error, OwnerScanError, ValueError, TypeError) as exc:
            excluded.append({"issue": number, "code": "OWNER-V2-BLOCK", "reason": str(exc)})

    rank = {OWNER_REVIEW: 0, OWNER_COMPLETE: 1, OWNER_RECLAIM: 2,
            OWNER_HEALTH_REVIEW: 3, OWNER_BLOCKED: 4, OWNER_READY: 5,
            OWNER_EXECUTING: 6, OWNER_COMPLETED: 7, OWNER_INVALID: 8}
    items.sort(key=lambda x: (rank.get(x.action, 99), x.issue))
    return {"ok": True, "items": [item.as_dict() for item in items],
            "excluded": excluded}


def role_view(items: Sequence[Mapping[str, Any]], role: str,
              *, strict: bool = False) -> list[dict[str, Any]]:
    """B2 Role Queue View: a derived read-only projection of the SAME pool.

    There is exactly ONE canonical work pool (GitHub Issue/PR + static task
    contract + Work Control v2 + append-only Claim/Result + live Project/Git
    facts). A Role Queue View answers only ``given role R, what actions are
    currently owned/allowed for R?`` -- it is read/derived state and never a
    second store, carrier or queue.
    """
    return [item.as_dict()
            for item in roles.role_queue_view(items, role, strict=strict)]


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--json", action="store_true")
    parser.add_argument("--role",
                        help="B2 derived Role Queue View for this HR role "
                             "(read-only projection of the same pool)")
    parser.add_argument("--strict-role", action="store_true",
                        help="fail-closed on unreadable ownership instead of reporting blocked")
    args = parser.parse_args(argv)
    try:
        result = scan()
    except (nv.NativeV2Error, OwnerScanError) as exc:
        print(json.dumps({"ok": False, "code": "OWNER-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    if args.role:
        try:
            result = {
                "ok": True,
                "role": args.role,
                "view_only": True,
                "items": role_view(result.get("items") or [], args.role,
                                   strict=args.strict_role),
            }
        except roles.RoleModelError as exc:
            print(json.dumps({"ok": False, "code": "OWNER-V2-ROLE-BLOCK",
                              "reason": str(exc)}, ensure_ascii=False, indent=2))
            return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
