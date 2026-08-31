from __future__ import annotations

import json
import sys
from datetime import datetime, timedelta, timezone
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_v2 as ov
from agent_governance import work_control_v2 as wc

NOW = datetime(2026, 8, 31, 0, 0, tzinfo=timezone.utc)


def control(**overrides):
    data = dict(
        revision=2, work_goal_id="WG-2552", issue=2552, package_id="PKG-2552",
        state=wc.STATE_READY, dispatch_id="d2", round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=90,
        executor_profile="local-senior-dev", route="governance.agent-assets",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
        owner_gate="approved", planned_exit="completed", correction=None)
    data.update(overrides)
    return wc.WorkControlV2(**data)


def claim(claimed_at=None, claim_id="c1", lease_hours=2, agent="agent-A"):
    start = claimed_at or (NOW - timedelta(hours=1))
    return {
        "schema_version": 2, "claim_id": claim_id, "issue": 2552,
        "package_id": "PKG-2552", "dispatch_id": "d2", "agent_id": agent,
        "claimed_at": start.isoformat(),
        "lease_until": (start + timedelta(hours=lease_hours)).isoformat(),
        "round": 1, "start_sha": "a" * 40,
    }


def result(head="b" * 40, **overrides):
    value = {
        "schema_version": 2, "result_id": "result-d2", "issue": 2552,
        "work_goal_id": "WG-2552", "package_id": "PKG-2552",
        "dispatch_id": "d2", "status": "waiting-review", "active_pr": 3000,
        "head_sha": head, "round": 1, "agent_id": "agent-A",
        "published_at": NOW.isoformat(),
        "evidence": {"validation": "PASS"},
    }
    value.update(overrides)
    return value


def pr(head="b" * 40, branch="chore/legacy-2552"):
    return {"number": 3000, "branch": branch, "base": "main", "head_sha": head}


def issue_with_control():
    body = (
        "Parent WBS: #1449\nProduct Stage: V0.0\nProduct Version: V0.0.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n\n"
        + wc.render_work_control(control())
    )
    return {"number": 2552, "state": "open", "body": body}


def result_comment():
    body = (
        ov.nv.RESULT_MARKER + "\n```json\n"
        + json.dumps({"huayan_result": result()})
        + "\n```"
    )
    return {"id": 77, "body": body}


class OwnerV2Tests(unittest.TestCase):
    def test_waiting_review_accepts_live_inherited_delivery_pr_and_projects_diagnostics(self):
        current_claim = claim()
        item = ov.classify(control(), claims=[current_claim], results=[result()],
                           related_prs=[pr()], now=NOW)
        self.assertEqual(ov.OWNER_REVIEW, item.action)
        self.assertEqual(3000, item.active_pr)
        self.assertEqual("b" * 40, item.head_sha)
        projected = item.as_dict()
        self.assertEqual(1, projected["current_round"])
        self.assertEqual(2, projected["max_rounds"])
        self.assertEqual("review", projected["current_phase"])
        self.assertEqual(NOW.isoformat(), projected["last_progress_at"])
        self.assertEqual("result-d2", projected["result_id"])
        self.assertEqual(current_claim["claimed_at"], projected["claimed_at"])
        self.assertEqual(current_claim["lease_until"], projected["lease_until"])

    def test_stale_waiting_review_head_blocks(self):
        with self.assertRaises(ov.OwnerScanError):
            ov.classify(control(), claims=[claim()], results=[result("c" * 40)],
                        related_prs=[pr("b" * 40)], now=NOW)

    def test_result_without_evidence_blocks_owner_scan(self):
        with self.assertRaises(ov.OwnerScanError):
            ov.classify(control(), claims=[claim()], results=[result(evidence={})],
                        related_prs=[pr()], now=NOW)

    def test_lease_expiry_before_health_deadline_requests_same_dispatch_reclaim(self):
        old = claim(NOW - timedelta(hours=4), lease_hours=1)
        item = ov.classify(control(), claims=[old], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_RECLAIM, item.action)
        self.assertEqual(0, item.timeout_count)
        self.assertEqual("implement", item.current_phase)
        self.assertEqual(old["claimed_at"], item.last_progress_at)
        self.assertEqual(old["lease_until"], item.lease_until)

    def test_first_48h_health_expiry_requests_one_recovery(self):
        old = claim(NOW - timedelta(hours=49))
        item = ov.classify(control(), claims=[old], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_RECLAIM, item.action)
        self.assertEqual(1, item.timeout_count)
        self.assertEqual(old["claimed_at"], item.last_progress_at)

    def test_second_same_dispatch_48h_epoch_stops_auto_retry(self):
        first = claim(NOW - timedelta(hours=100), claim_id="epoch0")
        recovery = claim(NOW - timedelta(hours=49), claim_id="epoch1")
        item = ov.classify(control(), claims=[first, recovery], results=[],
                           related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_HEALTH_REVIEW, item.action)
        self.assertEqual(2, item.timeout_count)
        self.assertEqual(wc.B_TASK_HEALTH, item.code)
        self.assertEqual("review", item.current_phase)
        self.assertEqual(recovery["claimed_at"], item.last_progress_at)

    def test_previous_other_dispatch_does_not_increment_current_health(self):
        other = dict(claim(NOW - timedelta(hours=100), claim_id="old-dispatch"))
        other["dispatch_id"] = "d1"
        current = claim(NOW - timedelta(hours=49), claim_id="epoch0")
        item = ov.classify(control(), claims=[other, current], results=[],
                           related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_RECLAIM, item.action)
        self.assertEqual(1, item.timeout_count)

    def test_current_claim_without_result_is_executing(self):
        current = claim()
        item = ov.classify(control(), claims=[current], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_EXECUTING, item.action)
        self.assertEqual("implement", item.current_phase)
        self.assertEqual(current["claimed_at"], item.last_progress_at)

    def test_no_claim_or_result_is_ready(self):
        item = ov.classify(control(), claims=[], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_READY, item.action)
        self.assertEqual("implement", item.current_phase)
        self.assertIsNone(item.last_progress_at)

    def test_needs_decision_control_requires_owner_health_review(self):
        item = ov.classify(control(state=wc.STATE_NEEDS_DECISION, mode=wc.MODE_RESUME),
                           claims=[], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_HEALTH_REVIEW, item.action)
        self.assertEqual(wc.STATE_NEEDS_DECISION, item.code)
        self.assertEqual("review", item.current_phase)

    def test_current_claim_identity_mismatch_blocks_owner_projection(self):
        bad = claim()
        bad["issue"] = 999
        with self.assertRaises(ov.OwnerScanError):
            ov.classify(control(), claims=[bad], results=[], related_prs=[], now=NOW)

    def test_restart_after_reviewed_pr_merge_recovers_complete_action(self):
        merged_pr = {
            "number": 3000,
            "merged_at": "2026-08-31T01:00:00Z",
            "merge_commit_sha": "c" * 40,
            "head": {"ref": "chore/legacy-2552", "sha": "b" * 40},
            "base": {"ref": "main"},
        }
        with mock.patch.object(ov.nv, "fetch_open_issues", return_value=[issue_with_control()]), \
             mock.patch.object(ov.nv, "fetch_open_prs", return_value=[]), \
             mock.patch.object(ov.nv, "fetch_comments", return_value=[result_comment()]), \
             mock.patch.object(ov.nv, "_json", return_value=merged_pr), \
             mock.patch.object(ov.nv, "fetch_remote_main_sha", return_value="d" * 40), \
             mock.patch.object(ov.nv, "ancestry_status", return_value=(True, True)):
            scanned = ov.scan(now=NOW)
        self.assertEqual([], scanned["excluded"])
        self.assertEqual(1, len(scanned["items"]))
        item = scanned["items"][0]
        self.assertEqual(ov.OWNER_COMPLETE, item["action"])
        self.assertEqual(3000, item["active_pr"])
        self.assertEqual("b" * 40, item["head_sha"])
        self.assertEqual("complete", item["current_phase"])
        self.assertEqual("2026-08-31T01:00:00Z", item["last_progress_at"])
        self.assertEqual("result-d2", item["result_id"])

    def test_legacy_only_has_no_owner_v2_item(self):
        parsed, code, _ = wc.parse_work_control("<!-- huayan-execution:v1 -->")
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_MISSING, code)


if __name__ == "__main__":
    unittest.main()
