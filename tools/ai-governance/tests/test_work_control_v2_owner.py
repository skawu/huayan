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
        revision=1, work_goal_id="WG-2552", issue=2552, package_id="PKG-2552",
        state=wc.STATE_READY, dispatch_id="dispatch-1", round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=10,
        executor_profile="local-senior-dev", route="governance.agent-assets",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
        owner_gate="approved", planned_exit="completed", correction=None,
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def with_control(ctl=None):
    return base_body() + "\n" + wc.render_work_control(ctl or control()) + "\n"


def expected(body, ctl=None):
    ctl = ctl or owner.current_control(body)
    return owner.ExpectedAuthority(
        owner.body_fingerprint(body), ctl.revision if ctl else None,
        ctl.state if ctl else None, ctl.dispatch_id if ctl else None)


class OwnerWorkControlTests(unittest.TestCase):
    def test_ready_create_requires_absent_authority_and_exact_fields(self):
        body = base_body()
        prepared = owner.prepare_ready(
            body, expected(body), issue=2552, work_goal_id="WG-2552",
            package_id="PKG-2552", priority="P0", queue_order=10,
            route="governance.agent-assets", executor_profile="local-senior-dev",
            dependencies={"issues": [], "prs": []}, max_rounds=2,
            planned_exit="completed", dispatch_id="dispatch-new")
        readback = owner.verify_exact_readback(prepared.new_body, prepared)
        self.assertEqual(1, readback.revision)
        self.assertEqual("dispatch-new", readback.dispatch_id)
        self.assertEqual(wc.WORK_CONTROL_FIELDS, set(readback.as_dict()))

    def test_ready_cannot_reset_existing_control_revision(self):
        ctl = control(revision=4, dispatch_id="dispatch-4")
        body = with_control(ctl)
        with self.assertRaises(owner.OwnerTransitionError):
            owner.prepare_ready(
                body, expected(body, ctl), issue=2552, work_goal_id="WG-2552",
                package_id="PKG-2552", priority="P0", queue_order=10,
                route="governance.agent-assets", executor_profile="local-senior-dev",
                dependencies={"issues": [], "prs": []}, max_rounds=2,
                planned_exit="completed")

    def test_stale_fingerprint_revision_state_or_dispatch_blocks(self):
        body = with_control()
        for exp in (
            owner.ExpectedAuthority("0" * 64, 1, wc.STATE_READY, "dispatch-1"),
            owner.ExpectedAuthority(owner.body_fingerprint(body), 2, wc.STATE_READY, "dispatch-1"),
            owner.ExpectedAuthority(owner.body_fingerprint(body), 1, wc.STATE_BLOCKED, "dispatch-1"),
            owner.ExpectedAuthority(owner.body_fingerprint(body), 1, wc.STATE_READY, "wrong"),
        ):
            with self.subTest(exp=exp):
                with self.assertRaises(owner.OwnerTransitionError):
                    owner.assert_expected_authority(body, exp)

    def test_correction_same_identity_new_generation_and_round(self):
        body = with_control()
        prepared = owner.prepare_correction(
            body, expected(body), pr=3000, reviewed_head="a" * 40,
            instruction_ref="review-1", new_dispatch_id="dispatch-2")
        value = prepared.new_control
        self.assertEqual("WG-2552", value.work_goal_id)
        self.assertEqual("PKG-2552", value.package_id)
        self.assertEqual(2, value.revision)
        self.assertEqual(2, value.round)
        self.assertEqual("dispatch-2", value.dispatch_id)
        self.assertEqual(wc.MODE_CORRECTION, value.mode)
        self.assertEqual(3000, value.correction["pr"])
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_correction_cannot_exceed_max_rounds(self):
        ctl = control(round=2, max_rounds=2)
        body = with_control(ctl)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "max_rounds"):
            owner.prepare_correction(body, expected(body, ctl), pr=3000,
                                     reviewed_head="a" * 40,
                                     instruction_ref="review-2")

    def test_health_recovery_is_not_owner_control_mutation(self):
        body = with_control()
        with self.assertRaisesRegex(owner.OwnerTransitionError, "Claim-level"):
            owner.prepare_reclaim(body, expected(body))

    def test_second_health_timeout_sets_needs_decision_same_dispatch(self):
        ctl = control(mode=wc.MODE_RESUME, revision=2, dispatch_id="dispatch-1")
        body = with_control(ctl)
        prepared = owner.prepare_health_stop(body, expected(body, ctl))
        value = prepared.new_control
        self.assertEqual(wc.STATE_NEEDS_DECISION, value.state)
        self.assertEqual(3, value.revision)
        self.assertEqual("dispatch-1", value.dispatch_id)
        self.assertEqual(1, value.round)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_completion_keeps_dispatch_and_increments_revision(self):
        body = with_control()
        prepared = owner.prepare_completed(body, expected(body))
        value = prepared.new_control
        self.assertEqual(wc.STATE_COMPLETED, value.state)
        self.assertEqual(wc.MODE_COMPLETED, value.mode)
        self.assertEqual(2, value.revision)
        self.assertEqual("dispatch-1", value.dispatch_id)
        self.assertIsNone(value.correction)
        owner.verify_exact_readback(prepared.new_body, prepared)

    def test_post_write_readback_fingerprint_drift_fails(self):
        body = with_control()
        prepared = owner.prepare_completed(body, expected(body))
        with self.assertRaises(owner.OwnerTransitionError):
            owner.verify_exact_readback(prepared.new_body + "\nconcurrent edit", prepared)

    def test_duplicate_control_marker_blocks_transition(self):
        body = with_control() + "\n" + wc.render_work_control(control())
        exp = owner.ExpectedAuthority(owner.body_fingerprint(body), 1,
                                      wc.STATE_READY, "dispatch-1")
        with self.assertRaises(owner.OwnerTransitionError):
            owner.assert_expected_authority(body, exp)


if __name__ == "__main__":
    unittest.main()
