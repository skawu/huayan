from __future__ import annotations

import sys
from datetime import datetime, timedelta, timezone
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_v2 as ov
from agent_governance import work_control_v2 as wc

NOW = datetime(2026, 8, 31, 0, 0, tzinfo=timezone.utc)


def control(**overrides):
    data = dict(
        issue=2552, work_goal_id="WG-2552", package_id="PKG-2552",
        dispatch_id="d2", state=wc.STATE_READY, mode=wc.MODE_FRESH,
        revision=2, round=1, owner_gate="approved", priority="P0",
        queue_order=90, route="governance.agent-assets",
        executor_profile="local-senior-dev", ready_epoch="epoch-2",
        ordered_children=[2552], dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim")
    data.update(overrides)
    return wc.WorkControlV2(**data)


def claim(dispatch="d2", claimed_at=None):
    start = claimed_at or (NOW - timedelta(hours=1))
    return {
        "schema_version": 2, "claim_id": f"claim-{dispatch}", "issue": 2552,
        "package_id": "PKG-2552", "dispatch_id": dispatch, "agent_id": "agent-A",
        "claimed_at": start.isoformat(),
        "lease_until": (start + timedelta(hours=2)).isoformat(),
        "round": 1, "start_sha": "a" * 40,
    }


def result(dispatch="d2", head="b" * 40):
    return {
        "schema_version": 2, "result_id": f"result-{dispatch}", "issue": 2552,
        "work_goal_id": "WG-2552", "package_id": "PKG-2552",
        "dispatch_id": dispatch, "status": "waiting-review", "active_pr": 3000,
        "head_sha": head, "round": 1, "agent_id": "agent-A",
        "evidence": {"validation": "PASS"},
    }


def pr(head="b" * 40):
    return {"number": 3000, "branch": "chore/task-2552", "base": "main",
            "head_sha": head}


class OwnerV2Tests(unittest.TestCase):
    def test_waiting_review_requires_exact_live_result_and_pr(self):
        item = ov.classify(control(), claims=[claim()], results=[result()],
                           related_prs=[pr()], now=NOW)
        self.assertEqual(ov.OWNER_REVIEW, item.action)
        self.assertEqual(3000, item.active_pr)
        self.assertEqual("b" * 40, item.head_sha)

    def test_stale_waiting_review_head_blocks(self):
        with self.assertRaises(ov.OwnerScanError):
            ov.classify(control(), claims=[claim()], results=[result("d2", "c" * 40)],
                        related_prs=[pr("b" * 40)], now=NOW)

    def test_result_without_evidence_blocks_owner_scan(self):
        bad = result()
        bad["evidence"] = {}
        with self.assertRaises(ov.OwnerScanError):
            ov.classify(control(), claims=[claim()], results=[bad],
                        related_prs=[pr()], now=NOW)

    def test_first_timeout_requests_reclaim(self):
        old = claim("d2", NOW - timedelta(hours=49))
        item = ov.classify(control(), claims=[old], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_RECLAIM, item.action)
        self.assertEqual(1, item.timeout_count)

    def test_previous_timeout_plus_current_timeout_stops_retry(self):
        claims = [
            claim("d1", NOW - timedelta(hours=100)),
            claim("d2", NOW - timedelta(hours=49)),
        ]
        item = ov.classify(control(), claims=claims, results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_HEALTH_REVIEW, item.action)
        self.assertEqual(2, item.timeout_count)

    def test_generation_with_result_is_not_counted_as_timeout(self):
        claims = [
            claim("d1", NOW - timedelta(hours=100)),
            claim("d2", NOW - timedelta(hours=1)),
        ]
        results = [result("d1")]
        self.assertEqual([], ov.timeout_generations(control(), claims, results, now=NOW))

    def test_current_claim_without_result_is_executing(self):
        item = ov.classify(control(), claims=[claim()], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_EXECUTING, item.action)

    def test_no_claim_or_result_is_ready(self):
        item = ov.classify(control(), claims=[], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_READY, item.action)

    def test_blocked_control_requires_health_review(self):
        item = ov.classify(control(state=wc.STATE_BLOCKED, mode=wc.MODE_RESUME),
                           claims=[], results=[], related_prs=[], now=NOW)
        self.assertEqual(ov.OWNER_HEALTH_REVIEW, item.action)

    def test_legacy_only_has_no_owner_v2_item(self):
        # The scan contract enters only parsed Work Control v2. Legacy-only
        # issues are not an Owner-v2 execution Authority.
        parsed, code, _ = wc.parse_work_control("<!-- huayan-execution:v1 -->")
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_MISSING, code)


if __name__ == "__main__":
    unittest.main()
