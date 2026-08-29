"""V3 Control Plane v2 -- Owner Control update + Ready migration tests (#2446).

Acceptance C (Owner update: expected-revision mismatch zero-write, concurrent
drift zero-write, readback mismatch BLOCK, idempotent retry, correction update
same Control new dispatch_id/revision/round, no second correction Authority).
Acceptance D migration path (legacy defined -> Admission -> v2 Ready migration).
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
from agent_governance.owner_control_store import (  # noqa: E402
    OwnerTransport, OwnerUpdateRequest, apply_owner_control_update,
    OK, ALREADY_APPLIED, REVISION_MISMATCH, LIVE_DRIFT, READBACK_MISMATCH,
    CONTROL_INVALID, NO_CONTROL, PRECONDITION_INCOMPLETE,
)
from agent_governance.prepare_ready_v3 import (  # noqa: E402
    ReadyTransport, prepare_ready_v3, OK as MIG_OK,
    ALREADY_MIGRATED, ADMISSION_FAILED, LEGACY_MISSING,
)


def _payload(**overrides):
    p = {
        "schema_version": 2, "work_goal_id": "WG-1", "issue": 1,
        "package_id": "PKG-1", "state": "ready", "dispatch_id": "D-1",
        "round": 1, "max_rounds": 2, "mode": "fresh", "priority": "P0",
        "queue_order": 1, "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim", "owner_gate": "approved",
        "planned_exit": "completed", "correction": None, "revision": 1,
    }
    p.update(overrides)
    return p


def _body(payload):
    return "prose\n\n" + WC.control_block_text(payload) + "\n\ntail"


class FakeGH:
    def __init__(self, body):
        self._body = body
        self.write_count = 0
        self.corrupt_after_write = False
        self.mutate_on_second_read = False
        self._reads = 0

    def read_issue(self, issue):
        self._reads += 1
        if self.mutate_on_second_read and self._reads >= 2:
            self._body = self._body + "\n<!-- concurrent owner edit -->\n"
            self.mutate_on_second_read = False
        return self._body

    def write_issue(self, issue, body):
        self.write_count += 1
        self._body = body
        if self.corrupt_after_write:
            self._body = body + "\n<!-- post-write edit -->\n"
        return {"ok": True}

    @property
    def body(self):
        return self._body


def _transport(fake):
    return OwnerTransport(read_issue=fake.read_issue, write_issue=fake.write_issue)


class OwnerUpdateAcceptanceCTest(unittest.TestCase):
    def setUp(self):
        self.gh = FakeGH(_body(_payload()))

    def test_expected_revision_mismatch_zero_write(self):
        req = OwnerUpdateRequest(issue=1, expected_revision=5,
                                 desired_payload=_payload(state="blocked",
                                                          revision=6))
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, REVISION_MISMATCH)
        self.assertEqual(self.gh.write_count, 0)

    def test_concurrent_body_drift_before_write_zero_write(self):
        self.gh.mutate_on_second_read = True
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=_payload(state="blocked",
                                                          revision=2))
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, LIVE_DRIFT)
        self.assertEqual(self.gh.write_count, 0)

    def test_readback_mismatch_blocks(self):
        self.gh.corrupt_after_write = True
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=_payload(state="blocked",
                                                          revision=2))
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, READBACK_MISMATCH)

    def test_idempotent_retry_no_duplicate_control(self):
        desired = _payload(state="blocked", revision=2)
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=desired)
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertTrue(rc.ok)
        self.assertEqual(rc.code, OK)
        self.assertEqual(self.gh.write_count, 1)
        # Retry with the SAME desired (idempotent): no duplicate control.
        self.gh._reads = 0
        rc2 = apply_owner_control_update(_transport(self.gh), OwnerUpdateRequest(
            issue=1, expected_revision=2, desired_payload=desired))
        self.assertTrue(rc2.ok)
        self.assertEqual(rc2.code, ALREADY_APPLIED)
        self.assertFalse(rc2.rewritten)
        # Still exactly one control block.
        self.assertEqual(WC._block_attempts(self.gh.body), 1)

    def test_correction_update_same_control_new_dispatch_id(self):
        # A correction update reuses the SAME Control record (not a second
        # correction Authority store): state stays ready, mode->correction,
        # dispatch_id+revision+round bumped.
        desired = _payload(state="ready", mode="correction",
                           dispatch_id="D-2", round=2, revision=2,
                           correction={"pr": 10, "reviewed_head": "a" * 40,
                                       "instruction_ref": "rev-1"})
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 expected_dispatch_id="D-1",
                                 desired_payload=desired)
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertTrue(rc.ok)
        # Exactly one control block remains; no separate correction record.
        self.assertEqual(WC._block_attempts(self.gh.body), 1)
        post = WC.classify_control(self.gh.body)
        self.assertEqual(post.payload["dispatch_id"], "D-2")
        self.assertEqual(post.payload["revision"], 2)
        self.assertEqual(post.payload["mode"], "correction")

    def test_desired_revision_must_be_live_plus_one(self):
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=_payload(state="blocked",
                                                          revision=5))
        rc = apply_owner_control_update(_transport(self.gh), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, PRECONDITION_INCOMPLETE)
        self.assertEqual(self.gh.write_count, 0)

    def test_no_control_blocks(self):
        gh = FakeGH("no control here")
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=_payload())
        rc = apply_owner_control_update(_transport(gh), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, NO_CONTROL)


def _legacy_body():
    return (
        "<!-- huayan-execution:v1 -->\n```json\n"
        '{"huayan_execution": {"schema_version": 1, "kind": "execution-package", '
        '"package_id": "PKG-1", "work_goal_id": "WG-1", "state": "ready", '
        '"priority": "P0", "queue_order": 1, "executor_profile": '
        '"local-senior-dev", "route": "governance.agent-assets", '
        '"dependencies": {"issues": [], "prs": []}, "base_policy": '
        '"remote-main-at-claim", "owner_gate": "approved", "max_rounds": 2, '
        '"planned_exit": "completed"}}\n```\n'
    )


class ReadyMigrationTest(unittest.TestCase):
    def test_migration_produces_single_v2_control(self):
        gh = FakeGH(_legacy_body())
        tr = ReadyTransport(read_issue=gh.read_issue, write_issue=gh.write_issue)
        rc = prepare_ready_v3(tr, 1, admission_pass=True)
        self.assertTrue(rc.ok)
        self.assertEqual(rc.code, MIG_OK)
        self.assertTrue(rc.dispatch_id)
        post = WC.classify_control(gh.body)
        self.assertEqual(post.state, "VALID")
        self.assertEqual(post.payload["state"], "ready")
        self.assertEqual(post.payload["dispatch_id"], rc.dispatch_id)
        self.assertEqual(post.payload["revision"], 1)
        # Legacy executable no longer readable as a ready block.
        from agent_governance import prepare_ready_v3 as PR
        self.assertIsNone(PR._extract_legacy_execution(gh.body))

    def test_migration_requires_admission(self):
        gh = FakeGH(_legacy_body())
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue), 1,
                              admission_pass=False)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, ADMISSION_FAILED)
        self.assertEqual(gh.write_count, 0)

    def test_already_migrated_idempotent(self):
        gh = FakeGH(_body(_payload()))
        tr = ReadyTransport(read_issue=gh.read_issue, write_issue=gh.write_issue)
        rc = prepare_ready_v3(tr, 1, admission_pass=True)
        self.assertTrue(rc.ok)
        self.assertEqual(rc.code, ALREADY_MIGRATED)
        self.assertFalse(rc.rewritten)

    def test_no_legacy_missing(self):
        gh = FakeGH("no legacy execution block")
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue), 1,
                              admission_pass=True)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, LEGACY_MISSING)


if __name__ == "__main__":
    unittest.main()
