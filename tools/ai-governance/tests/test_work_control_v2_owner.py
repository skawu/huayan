from __future__ import annotations

import unittest

from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as owner


def base_body():
    return (
        "Parent WBS: #1449\nProduct Stage: V0.0\nProduct Version: V0.0.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n"
    )


def control(**overrides):
    data = dict(
        issue=2552,
        work_goal_id="WG-2552",
        package_id="PKG-2552",
        dispatch_id="dispatch-1",
        state=wc.STATE_READY,
        mode=wc.MODE_FRESH,
        revision=1,
        round=1,
        owner_gate="approved",
        priority="P0",
        queue_order=10,
        route="governance.agent-assets",
        executor_profile="local-senior-dev",
        ready_epoch="epoch-1",
        ordered_children=[2552],
        dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim",
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def with_control(ctl=None):
    return base_body() + "\n" + wc.render_work_control(ctl or control()) + "\n"


class OwnerWorkControlTests(unittest.TestCase):
    def test_ready_create_requires_exact_absent_body_fingerprint(self):
        body = base_body()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), None, None)
        prepared = owner.prepare_ready(
            body, expected,
            issue=2552, work_goal_id="WG-2552", package_id="PKG-2552",
            priority="P0", queue_order=10, route="governance.agent-assets",
            executor_profile="local-senior-dev", ordered_children=[2552],
            dependencies={"issues": [], "prs": []},
            ready_epoch="epoch-new", dispatch_id="dispatch-new")
        readback = owner.verify_exact_readback(prepared.new_body, prepared)
        self.assertEqual(1, readback.revision)
        self.assertEqual("dispatch-new", readback.dispatch_id)

    def test_ready_cannot_reset_existing_control_revision(self):
        body = with_control(control(revision=4, dispatch_id="dispatch-4"))
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 4, "dispatch-4")
        with self.assertRaises(owner.OwnerTransitionError):
            owner.prepare_ready(
                body, expected,
                issue=2552, work_goal_id="WG-2552", package_id="PKG-2552",
                priority="P0", queue_order=10, route="governance.agent-assets",
                executor_profile="local-senior-dev", ordered_children=[2552],
                dependencies={"issues": [], "prs": []})

    def test_stale_body_fingerprint_blocks_before_prepare(self):
        body = base_body()
        expected = owner.ExpectedAuthority("0" * 64, None, None)
        with self.assertRaises(owner.OwnerTransitionError):
            owner.prepare_ready(
                body, expected,
                issue=2552, work_goal_id="WG", package_id="PKG",
                priority="P0", queue_order=1, route="governance.agent-assets",
                executor_profile="local-senior-dev", ordered_children=[2552],
                dependencies={})

    def test_existing_control_requires_exact_revision_and_dispatch(self):
        body = with_control()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 2, "dispatch-1")
        with self.assertRaises(owner.OwnerTransitionError):
            owner.assert_expected_authority(body, expected)
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "wrong")
        with self.assertRaises(owner.OwnerTransitionError):
            owner.assert_expected_authority(body, expected)

    def test_correction_updates_same_identity_and_new_generation(self):
        body = with_control()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "dispatch-1")
        prepared = owner.prepare_correction(
            body, expected, pr=3000, reviewed_head="a" * 40,
            instruction_ref="review-1", new_dispatch_id="dispatch-2")
        value = prepared.new_control
        self.assertEqual("WG-2552", value.work_goal_id)
        self.assertEqual("PKG-2552", value.package_id)
        self.assertEqual(2, value.revision)
        self.assertEqual(2, value.round)
        self.assertEqual("dispatch-2", value.dispatch_id)
        self.assertEqual(wc.MODE_CORRECTION, value.mode)
        self.assertEqual(3000, value.correction["pr"])
        self.assertNotEqual("epoch-1", value.ready_epoch)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_first_timeout_reclaim_keeps_round_and_fences_dispatch(self):
        body = with_control()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "dispatch-1")
        prepared = owner.prepare_reclaim(
            body, expected, new_dispatch_id="dispatch-2", ready_epoch="epoch-2")
        value = prepared.new_control
        self.assertEqual(wc.STATE_READY, value.state)
        self.assertEqual(wc.MODE_RESUME, value.mode)
        self.assertEqual(2, value.revision)
        self.assertEqual(1, value.round)
        self.assertEqual("dispatch-2", value.dispatch_id)
        self.assertEqual("epoch-2", value.ready_epoch)
        self.assertIsNone(value.correction)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_second_timeout_health_stop_blocks_auto_execution(self):
        body = with_control(control(mode=wc.MODE_RESUME, revision=2,
                                    dispatch_id="dispatch-2"))
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 2, "dispatch-2")
        prepared = owner.prepare_health_stop(body, expected)
        value = prepared.new_control
        self.assertEqual(wc.STATE_BLOCKED, value.state)
        self.assertEqual(3, value.revision)
        self.assertEqual("dispatch-2", value.dispatch_id)
        self.assertEqual(1, value.round)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_completion_keeps_dispatch_and_increments_revision(self):
        body = with_control()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "dispatch-1")
        prepared = owner.prepare_completed(
            body, expected, completed_at="2026-08-31T00:00:00+00:00")
        value = prepared.new_control
        self.assertEqual(wc.STATE_COMPLETED, value.state)
        self.assertEqual(wc.MODE_COMPLETED, value.mode)
        self.assertEqual(2, value.revision)
        self.assertEqual("dispatch-1", value.dispatch_id)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_post_write_readback_fingerprint_drift_fails(self):
        body = with_control()
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "dispatch-1")
        prepared = owner.prepare_completed(body, expected)
        with self.assertRaises(owner.OwnerTransitionError):
            owner.verify_exact_readback(prepared.new_body + "\nconcurrent edit", prepared)

    def test_duplicate_control_marker_blocks_transition(self):
        body = with_control() + "\n" + wc.render_work_control(control())
        expected = owner.ExpectedAuthority(owner.body_fingerprint(body), 1, "dispatch-1")
        with self.assertRaises(owner.OwnerTransitionError):
            owner.assert_expected_authority(body, expected)


if __name__ == "__main__":
    unittest.main()
