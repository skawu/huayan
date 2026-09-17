from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as owner  # noqa: E402


def control(**over):
    base = dict(
        revision=1, work_goal_id="WG-T", issue=1, package_id="PKG-T",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=3,
        mode=wc.MODE_FRESH, priority="P1", queue_order=1,
        executor_profile="dev", route="generic", dependencies={},
        base_policy="protected", owner_gate="not-required",
        planned_exit="waiting-review", correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


def body_of(ctl, head="## task\n"):
    return f"{head}\n{wc.render_work_control(ctl)}\n"


def expected(issue, body):
    return owner.expected_authority(issue, body)


class ParseRenderTest(unittest.TestCase):
    def test_render_parse_roundtrip(self):
        ctl = control()
        parsed, code, diag = wc.parse_work_control(body_of(ctl))
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(ctl, parsed)

    def test_missing_marker_is_missing(self):
        c, code, _ = wc.parse_work_control("## plain issue")
        self.assertIsNone(c)
        self.assertEqual(wc.WC2_MISSING, code)

    def test_malformed_json_fails_closed(self):
        c, code, _ = wc.parse_work_control(
            f"{wc.WC_MARKER}\n```json\n{{not json}}\n```")
        self.assertIsNone(c)
        self.assertEqual(wc.WC2_MALFORMED, code)

    def test_unknown_field_fails_closed(self):
        data = control().as_dict()
        data["ghost"] = 1
        import json
        body = f"{wc.WC_MARKER}\n```json\n{json.dumps({'huayan_work_control_v2': data})}\n```"
        c, code, diag = wc.parse_work_control(body)
        self.assertIsNone(c)
        self.assertEqual(wc.WC2_MALFORMED, code)
        self.assertIn("ghost", diag)

    def test_duplicate_marker_fails_closed(self):
        b = body_of(control())
        c, code, _ = wc.parse_work_control(b + "\n" + b)
        self.assertIsNone(c)
        self.assertEqual(wc.WC2_DUPLICATE, code)

    def test_bad_dispatch_and_state_fails_closed(self):
        import json
        for over in ({"dispatch_id": "zz"}, {"state": "executing"},
                     {"round": 9, "max_rounds": 3}):
            data = control(**over).as_dict()
            body = f"{wc.WC_MARKER}\n```json\n{json.dumps({'huayan_work_control_v2': data})}\n```"
            c, code, _ = wc.parse_work_control(body)
            self.assertIsNone(c)
            self.assertEqual(wc.WC2_MALFORMED, code)

    def test_correction_requires_correction_mode(self):
        import json
        data = control(correction={"pr": 5, "reviewed_head": "a" * 40,
                                   "instruction_ref": "x"}).as_dict()
        body = f"{wc.WC_MARKER}\n```json\n{json.dumps({'huayan_work_control_v2': data})}\n```"
        c, code, _ = wc.parse_work_control(body)
        self.assertIsNone(c)
        self.assertEqual(wc.WC2_MALFORMED, code)


STRUCTURAL_EXPECTED = {
    "issue": 7, "work_type": "AtomicTask", "product_stage": "V0.0",
    "product_version": "V0.0.0.0", "parent_issue": 3,
    "owner_gate": "not-required",
}


def facts(**over):
    base = dict(issue=7, project_number=2, item_count=1,
                work_type="AtomicTask", product_stage="V0.0",
                product_version="V0.0.0.0", parent_issue=3,
                parent_item_count=1, github_parent_number=3)
    base.update(over)
    return base


class StructuralAdmissionTest(unittest.TestCase):
    """Ready-independent: PASS before any Work Control exists."""

    def test_pass_before_ready(self):
        result = wc.structural_admission(STRUCTURAL_EXPECTED, facts())
        self.assertTrue(result.ok, result.reason)
        self.assertEqual("SA-PASS", result.code)

    def test_fail_cases(self):
        for over, code in (
                ({"item_count": 0}, "SA-ITEM-NOT-EXACTLY-ONCE"),
                ({"item_count": 2}, "SA-ITEM-NOT-EXACTLY-ONCE"),
                ({"work_type": "WBS"}, "SA-WORKTYPE-DRIFT"),
                ({"product_stage": "V0.1"}, "SA-STAGE-DRIFT"),
                ({"product_version": "V0.0.0.1"}, "SA-VERSION-DRIFT"),
                ({"parent_issue": 9}, "SA-PARENT-DRIFT"),
                ({"parent_item_count": 0}, "SA-PARENT-ITEM-MISSING"),
                ({"github_parent_number": None}, "SA-NATIVE-PARENT-DRIFT"),
                ({"github_parent_number": 5}, "SA-NATIVE-PARENT-DRIFT"),
        ):
            with self.subTest(case=code):
                result = wc.structural_admission(STRUCTURAL_EXPECTED, facts(**over))
                self.assertFalse(result.ok)
                self.assertEqual(code, result.code)

    def test_owner_gate_drift_blocks(self):
        expected = {**STRUCTURAL_EXPECTED, "owner_gate": "pending"}
        result = wc.structural_admission(expected, facts())
        self.assertFalse(result.ok)
        self.assertEqual("SA-OWNER-GATE-UNSET", result.code)

    def test_issue_drift_blocks(self):
        result = wc.structural_admission(STRUCTURAL_EXPECTED, facts(issue=8))
        self.assertFalse(result.ok)
        self.assertEqual("SA-ISSUE-DRIFT", result.code)


class TransitionTableTest(unittest.TestCase):
    """Positive/negative transitions incl. legal needs-decision exits and
    terminal freeze."""

    def test_ready_to_blocked(self):
        ctl = control()
        b = body_of(ctl)
        p = owner.prepare_blocked(b, expected(1, b))
        self.assertEqual(wc.STATE_BLOCKED, p.new_control.state)
        self.assertEqual(2, p.new_control.revision)
        self.assertEqual(ctl.dispatch_id, p.new_control.dispatch_id)
        owner.verify_readback(p.new_body, p)

    def test_ready_and_blocked_to_needs_decision(self):
        for state in (wc.STATE_READY, wc.STATE_BLOCKED):
            ctl = control(state=state)
            b = body_of(ctl)
            p = owner.prepare_needs_decision(b, expected(1, b))
            self.assertEqual(wc.STATE_NEEDS_DECISION, p.new_control.state)
            owner.verify_readback(p.new_body, p)

    def test_resume_legal_exits_from_decision_sources(self):
        for state in (wc.STATE_BLOCKED, wc.STATE_NEEDS_DECISION):
            for policy, want_round in (("same-round", 2), ("next-round", 3)):
                with self.subTest(state=state, policy=policy):
                    ctl = control(state=state, round=2, max_rounds=3)
                    b = body_of(ctl)
                    p = owner.prepare_resume(b, expected(1, b),
                                             round_policy=policy)
                    self.assertEqual(wc.STATE_READY, p.new_control.state)
                    self.assertEqual(wc.MODE_RESUME, p.new_control.mode)
                    self.assertEqual(want_round, p.new_control.round)
                    self.assertNotEqual(ctl.dispatch_id, p.new_control.dispatch_id)
                    self.assertIsNone(p.new_control.correction)
                    owner.verify_readback(p.new_body, p)

    def test_resume_next_round_respects_max_rounds(self):
        ctl = control(state=wc.STATE_BLOCKED, round=3, max_rounds=3)
        b = body_of(ctl)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "max_rounds"):
            owner.prepare_resume(b, expected(1, b), round_policy="next-round")
        # same-round stays legal at the budget ceiling
        p = owner.prepare_resume(b, expected(1, b), round_policy="same-round")
        self.assertEqual(3, p.new_control.round)

    def test_resume_requires_owner_round_policy(self):
        ctl = control(state=wc.STATE_BLOCKED)
        b = body_of(ctl)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "round_policy"):
            owner.prepare_resume(b, expected(1, b), round_policy="auto")
        with self.assertRaisesRegex(owner.OwnerTransitionError, "round_policy"):
            owner.prepare_resume(b, expected(1, b), round_policy="")

    def test_non_terminal_to_cancelled_and_superseded(self):
        for state in (wc.STATE_READY, wc.STATE_BLOCKED, wc.STATE_NEEDS_DECISION):
            with self.subTest(state=state):
                ctl = control(state=state)
                b = body_of(ctl)
                p = owner.prepare_cancelled(b, expected(1, b))
                self.assertEqual(wc.STATE_CANCELLED, p.new_control.state)
                owner.verify_readback(p.new_body, p)
                p2 = owner.prepare_superseded(b, expected(1, b),
                                              successor_issue=42)
                self.assertEqual(wc.STATE_SUPERSEDED, p2.new_control.state)
                self.assertEqual([42], p2.new_control.dependencies["successor_issue"])
                owner.verify_readback(p2.new_body, p2)

    def test_terminal_cannot_be_superseded_or_cancelled_again(self):
        ctl = control(state=wc.STATE_CANCELLED)
        b = body_of(ctl)
        exp = expected(1, b)
        with self.assertRaises(owner.OwnerTransitionError):
            owner.prepare_superseded(b, exp, successor_issue=42)
        ctl2 = control(state=wc.STATE_SUPERSEDED)
        b2 = body_of(ctl2)
        with self.assertRaises(owner.OwnerTransitionError):
            owner.prepare_cancelled(b2, expected(1, b2))

    def test_superseded_requires_successor_pointer(self):
        ctl = control(state=wc.STATE_BLOCKED)
        b = body_of(ctl)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "successor"):
            owner.prepare_superseded(b, expected(1, b), successor_issue=None)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "successor"):
            owner.prepare_superseded(b, expected(1, b), successor_issue=0)

    def test_terminal_states_are_immutable(self):
        for state in wc.TERMINAL_STATES:
            with self.subTest(state=state):
                ctl = control(state=state)
                b = body_of(ctl)
                exp = expected(1, b)
                for fn in (owner.prepare_blocked, owner.prepare_needs_decision,
                           owner.prepare_cancelled):
                    with self.assertRaises(owner.OwnerTransitionError):
                        fn(b, exp)
                with self.assertRaises(owner.OwnerTransitionError):
                    owner.prepare_resume(b, exp, round_policy="same-round")

    def test_blocked_requires_ready(self):
        ctl = control(state=wc.STATE_NEEDS_DECISION)
        b = body_of(ctl)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "state=ready"):
            owner.prepare_blocked(b, expected(1, b))


class CasTransactionTest(unittest.TestCase):
    def test_stale_fingerprint_blocks(self):
        ctl = control()
        b = body_of(ctl)
        exp = expected(1, b)
        drifted = b.replace("## task", "## task (edited)")
        with self.assertRaisesRegex(owner.OwnerTransitionError, "fingerprint"):
            owner.prepare_blocked(drifted, exp)

    def test_stale_revision_state_dispatch_blocks(self):
        ctl = control()
        b = body_of(ctl)
        exp = expected(1, b)
        other = body_of(control(revision=2))
        with self.assertRaisesRegex(owner.OwnerTransitionError, "drifted"):
            owner.prepare_blocked(other, exp)

    def test_ready_requires_absent_control(self):
        ctl = control()
        b = body_of(ctl)
        exp = expected(1, b)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "WITHOUT WC"):
            owner.prepare_ready(b, exp, issue=1, work_goal_id="W", package_id="P",
                                priority="P0", queue_order=0, route="r",
                                executor_profile="dev", dependencies={},
                                max_rounds=2, planned_exit="waiting-review",
                                base_policy="protected",
                                owner_gate="not-required")

    def test_ready_rejects_unexecutable_owner_gate(self):
        ctl = None
        b = "## fresh issue"
        exp = expected(1, b)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "owner_gate"):
            owner.prepare_ready(b, exp, issue=1, work_goal_id="W", package_id="P",
                                priority="P0", queue_order=0, route="r",
                                executor_profile="dev", dependencies={},
                                max_rounds=2, planned_exit="waiting-review",
                                base_policy="protected", owner_gate="pending")

    def test_ready_publication_readback(self):
        b = "## fresh issue\n"
        exp = expected(1, b)
        p = owner.prepare_ready(b, exp, issue=1, work_goal_id="W", package_id="P",
                                priority="P0", queue_order=0, route="r",
                                executor_profile="dev", dependencies={},
                                max_rounds=2, planned_exit="waiting-review",
                                base_policy="protected",
                                owner_gate="not-required")
        self.assertEqual(1, p.new_control.revision)
        self.assertEqual(wc.MODE_FRESH, p.new_control.mode)
        control = owner.verify_readback(p.new_body, p)
        self.assertEqual(wc.STATE_READY, control.state)

    def test_exact_block_replacement_preserves_body(self):
        ctl = control()
        b = "## header\n\n" + wc.render_work_control(ctl) + "\n\n## tail\n"
        p = owner.prepare_blocked(b, expected(1, b))
        self.assertTrue(p.new_body.startswith("## header\n\n"))
        self.assertTrue(p.new_body.rstrip().endswith("## tail"))
        self.assertEqual(p.new_body.count(wc.WC_MARKER), 1)


class OptionalProjectAdmissionTest(unittest.TestCase):
    def test_optional_project_profile_does_not_require_project_item(self):
        expected_static = {
            "issue": 7,
            "work_type": "generic-task",
            "product_stage": "not-applicable",
            "product_version": "profile-defined",
            "parent_issue": 0,
            "owner_gate": "approved",
            "project_admission_required": False,
        }
        result = wc.structural_admission(
            expected_static, {"issue": 7, "project_admission": "optional"})
        self.assertTrue(result.ok)
        self.assertEqual("SA-PASS-NO-PROJECT", result.code)
        self.assertEqual("optional", result.evidence["project_admission"])


if __name__ == "__main__":
    unittest.main()
