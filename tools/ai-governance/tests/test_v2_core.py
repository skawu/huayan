"""V3 Control Plane v2 -- work_control / claim / result core tests (#2446).

Covers the single Owner Control carrier (19 fields + correction binding +
revision + dispatch_id), Claim v2 (dispatch binding + provenance), and
Result v2 (dispatch binding + conflict) definitions.
"""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as WC  # noqa: E402
from agent_governance import claim_v2 as CLAIM  # noqa: E402
from agent_governance import result_v2 as RESULT  # noqa: E402


def control_body(payload):
    return (WC.MARKER + "\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2) + "\n```")


def fresh_payload(**overrides):
    payload = {
        "schema_version": 2, "work_goal_id": "WG-1", "issue": 1,
        "package_id": "PKG-1", "state": "ready", "dispatch_id": "D-1",
        "round": 1, "max_rounds": 2, "mode": "fresh", "priority": "P0",
        "queue_order": 1, "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim", "owner_gate": "approved",
        "planned_exit": "completed", "correction": None, "revision": 1,
    }
    payload.update(overrides)
    return payload


def correction_payload(**overrides):
    p = fresh_payload(mode="correction", correction={
        "pr": 10, "reviewed_head": "a" * 40, "instruction_ref": "rev-1",
    })
    p.update(overrides)
    return p


class WorkControlV2Test(unittest.TestCase):
    def test_valid_fresh(self):
        cls = WC.classify_control(control_body(fresh_payload()))
        self.assertEqual(cls.state, "VALID")
        self.assertEqual(cls.payload["revision"], 1)
        self.assertTrue(cls.fingerprint)

    def test_missing_required_key_is_present_invalid(self):
        for key in ("schema_version", "work_goal_id", "issue", "package_id",
                    "state", "dispatch_id", "round", "max_rounds", "mode",
                    "priority", "queue_order", "executor_profile", "route",
                    "dependencies", "base_policy", "owner_gate",
                    "planned_exit", "correction"):
            p = fresh_payload()
            p.pop(key)
            cls = WC.classify_control(control_body(p))
            self.assertEqual(cls.state, "PRESENT_INVALID", msg=key)
            self.assertTrue(cls.hard_block)

    def test_schema_version_must_be_2(self):
        cls = WC.classify_control(control_body(fresh_payload(schema_version=1)))
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_mode_fresh_requires_null_correction(self):
        cls = WC.classify_control(control_body(fresh_payload(
            correction={"pr": 1, "reviewed_head": "a" * 40,
                        "instruction_ref": "x"})))
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_correction_mode_requires_binding(self):
        cls = WC.classify_control(control_body(correction_payload()))
        self.assertEqual(cls.state, "VALID")
        for missing in ("pr", "reviewed_head", "instruction_ref"):
            p = correction_payload(correction={
                "pr": 10, "reviewed_head": "a" * 40,
                "instruction_ref": "rev-1"})
            p["correction"].pop(missing)
            c = WC.classify_control(control_body(p))
            self.assertEqual(c.state, "PRESENT_INVALID", msg=missing)

    def test_duplicate_block(self):
        body = control_body(fresh_payload()) + "\n" + control_body(fresh_payload())
        cls = WC.classify_control(body)
        self.assertEqual(cls.state, "DUPLICATE")
        self.assertTrue(cls.hard_block)

    def test_prose_mention_is_not_a_carrier(self):
        body = "the marker `<!-- huayan-work-control:v2 -->` is documented"
        cls = WC.classify_control(body)
        self.assertEqual(cls.state, "ABSENT")

    def test_dual_authority_detection(self):
        body = control_body(fresh_payload()) + (
            "\n<!-- huayan-execution:v1 -->\n```json\n"
            '{"huayan_execution": {"state": "ready"}}\n```')
        ctrl = WC.classify_control(body)
        self.assertTrue(WC.has_dual_authority(body, ctrl))
        self.assertFalse(WC.has_dual_authority(
            control_body(fresh_payload()), WC.classify_control(
                control_body(fresh_payload()))))

    def test_upsert_for_update(self):
        body = control_body(fresh_payload())
        desired = fresh_payload(state="blocked", revision=2)
        new_body = WC.upsert_for_update(body, desired)
        cls = WC.classify_control(new_body)
        self.assertEqual(cls.state, "VALID")
        self.assertEqual(cls.payload["state"], "blocked")
        self.assertEqual(cls.payload["revision"], 2)
        self.assertEqual(WC._block_attempts(new_body), 1)


class ClaimV2Test(unittest.TestCase):
    def _claim(self, **overrides):
        c = {
            "schema_version": 2, "claim_id": "c1", "issue": 1,
            "package_id": "PKG-1", "dispatch_id": "D-1", "agent_id": "agent-a",
            "claimed_at": "2026-08-29T00:00:00+00:00",
            "lease_until": "2026-08-29T23:00:00+00:00", "round": 1,
            "start_sha": "a" * 40,
        }
        c.update(overrides)
        return c

    def test_build_parse_roundtrip(self):
        comment = CLAIM.build_claim_comment(
            claim_id="c1", issue=1, package_id="PKG-1", dispatch_id="D-1",
            agent_id="agent-a", claimed_at="2026-08-29T00:00:00+00:00",
            lease_until="2026-08-29T23:00:00+00:00", round_=1,
            start_sha="a" * 40)
        rec = CLAIM.parse_claim_comment(comment)
        self.assertIsNotNone(rec)
        self.assertEqual(rec.dispatch_id, "D-1")
        self.assertEqual(rec.agent_id, "agent-a")

    def test_occupancy_other_dispatch_ignored(self):
        claims = [
            CLAIM.ClaimRecord(schema_version=2, claim_id="c1", issue=1,
                              package_id="PKG-1", dispatch_id="D-OLD",
                              agent_id="agent-a",
                              claimed_at="2026-08-29T00:00:00+00:00",
                              lease_until="2099-01-01", round=1,
                              start_sha="a" * 40, body_fingerprint="x"),
        ]
        # Only current dispatch claims count; stale dispatch => free.
        self.assertEqual(CLAIM.occupancy(claims, "agent-a", "PKG-1", "D-NEW",
                                         "2026-08-29T12:00:00+00:00"), "free")

    def test_occupancy_lease_expired_reclaimable(self):
        claims = [
            CLAIM.ClaimRecord(schema_version=2, claim_id="c1", issue=1,
                              package_id="PKG-1", dispatch_id="D-1",
                              agent_id="agent-a",
                              claimed_at="2026-08-29T00:00:00+00:00",
                              lease_until="2026-08-29T01:00:00+00:00",
                              round=1, start_sha="a" * 40, body_fingerprint="x"),
        ]
        # Expired lease => reclaimable (not free): the stale claim's
        # start_sha/head provenance is still usable for resume.
        self.assertEqual(CLAIM.occupancy(claims, "agent-a", "PKG-1", "D-1",
                                         "2026-08-29T12:00:00+00:00"),
                         "reclaimable")

    def test_head_provenance(self):
        # head is descendant of start_sha via parents.
        ancestors = {("b" * 40): ["a" * 40]}
        self.assertTrue(CLAIM.head_descends_from("b" * 40, "a" * 40,
                                                 ancestors))
        self.assertFalse(CLAIM.head_descends_from("c" * 40, "a" * 40,
                                                  ancestors))
        self.assertTrue(CLAIM.head_descends_from("a" * 40, "a" * 40, {}))


class ResultV2Test(unittest.TestCase):
    def _res(self, **overrides):
        r = {
            "schema_version": 2, "result_id": "r1", "issue": 1,
            "work_goal_id": "WG-1", "package_id": "PKG-1", "dispatch_id": "D-1",
            "status": "waiting-review", "active_pr": 10, "head_sha": "a" * 40,
            "summary": "done", "evidence": "ev",
        }
        r.update(overrides)
        return r

    def test_build_parse(self):
        comment = RESULT.build_result_comment(
            result_id="r1", issue=1, work_goal_id="WG-1", package_id="PKG-1",
            dispatch_id="D-1", status="waiting-review", active_pr=10,
            head_sha="a" * 40, summary="done", evidence="ev")
        rec = RESULT.parse_result_comment(comment)
        self.assertIsNotNone(rec)
        self.assertEqual(rec.dispatch_id, "D-1")
        self.assertEqual(rec.status, "waiting-review")

    def test_stale_dispatch_ignored(self):
        res = [RESULT.ResultRecord(schema_version=2, result_id="r0", issue=1,
                                   work_goal_id="WG-1", package_id="PKG-1",
                                   dispatch_id="D-OLD", status="blocked",
                                   active_pr=None, head_sha=None,
                                   summary="old", evidence="", body_fingerprint="x")]
        self.assertIsNone(RESULT.latest_for_dispatch(res, "D-NEW", "PKG-1"))

    def test_conflict_same_dispatch_different_payload(self):
        r1 = RESULT.ResultRecord(schema_version=2, result_id="r1", issue=1,
                                 work_goal_id="WG-1", package_id="PKG-1",
                                 dispatch_id="D-1", status="waiting-review",
                                 active_pr=10, head_sha="a" * 40,
                                 summary="one", evidence="", body_fingerprint="f1")
        r2 = RESULT.ResultRecord(schema_version=2, result_id="r2", issue=1,
                                 work_goal_id="WG-1", package_id="PKG-1",
                                 dispatch_id="D-1", status="blocked",
                                 active_pr=None, head_sha=None,
                                 summary="two", evidence="", body_fingerprint="f2")
        self.assertIsNotNone(RESULT.detect_conflict([r1, r2], "D-1", "PKG-1"))


if __name__ == "__main__":
    unittest.main()
