from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import acceptance_decision as acc  # noqa: E402
import native_v2_owner as adapter  # noqa: E402
import native_v2_roles as roles  # noqa: E402
import owner_disposition as disp  # noqa: E402
import owner_v2  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as wco  # noqa: E402

BODY = "\n".join([
    "Primary Responsible Role: HR-04",
    "Execution Role: HR-DEV-01 after Readiness PASS",
    "Acceptance Role: HR-05",
])


def control(**over):
    base = dict(
        revision=2, work_goal_id="WG-T", issue=1, package_id="PKG-T",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=3,
        mode=wc.MODE_FRESH, priority="P1", queue_order=1,
        executor_profile="HR-DEV-01", route="generic",
        dependencies={"issues": []}, base_policy="protected-main",
        owner_gate="not-required", planned_exit="waiting-review",
        correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


def wc_body(ctl):
    return f"## t\n{wc.render_work_control(ctl)}\n"


def result(result_id="r1", status="waiting-review", pr=9, head="b" * 40):
    return {"schema_version": 2, "result_id": result_id, "issue": 1,
            "work_goal_id": "WG-T", "package_id": "PKG-T",
            "dispatch_id": "a" * 32, "status": status, "round": 1,
            "agent_id": "agent-A", "published_at": "t",
            "evidence": {"v": 1}, "active_pr": pr, "head_sha": head,
            "owner_action_required": True, "owner_role": "",
            "action_type": "review", "blocking": False,
            "question_or_action": "", "recommended_next_action": ""}


def comment_of(marker, payload_key, data):
    return {"body": f"{marker}\n```json\n{json.dumps({payload_key: data})}\n```",
            "id": 11}


class RoleAuthorityTest(unittest.TestCase):
    def test_parse_static_ownership(self):
        ownership = roles.parse_static_ownership(BODY)
        self.assertEqual("HR-04", ownership["primary_responsible_role"])
        self.assertEqual("HR-05", ownership["acceptance_role"])
        self.assertEqual("HR-DEV-01", ownership["execution_role"])

    def test_free_text_role_fails_closed(self):
        body = BODY.replace("Acceptance Role: HR-05",
                            "Acceptance Role: the quality owner")
        ownership = roles.parse_static_ownership(body)
        self.assertIsNone(ownership["acceptance_role"])

    def test_action_authorized_exact_field(self):
        ownership = roles.parse_static_ownership(BODY)
        self.assertTrue(roles.action_authorized("HR-04", "correction", ownership))
        self.assertTrue(roles.action_authorized("HR-05", "acceptance", ownership))
        self.assertTrue(roles.action_authorized("HR-DEV-01", "claim", ownership))
        # wrong role for the action-specific field denies
        self.assertFalse(roles.action_authorized("HR-05", "correction", ownership))
        self.assertFalse(roles.action_authorized("HR-04", "acceptance", ownership))
        # developer identity is capability only: never review/acceptance
        self.assertFalse(roles.action_authorized("HR-DEV-01", "review", ownership))
        self.assertFalse(roles.action_authorized("HR-DEV-01", "acceptance",
                                                 ownership))
        # unknown action / missing owner denies
        self.assertFalse(roles.action_authorized("HR-04", "unknown", ownership))
        self.assertFalse(roles.action_authorized("HR-04", "correction", {}))
        self.assertFalse(roles.action_authorized("", "correction", ownership))

    def test_no_role_inference_from_state_or_agent(self):
        # a blocked WC + agent identity must NOT synthesize authority
        ownership = roles.parse_static_ownership(
            BODY.replace("Primary Responsible Role: HR-04",
                         "Primary Responsible Role: HR-01"))
        self.assertFalse(roles.action_authorized("HR-DEV-01", "decision",
                                                 ownership))


class DispositionTest(unittest.TestCase):
    def test_build_validate_and_binding_rules(self):
        d = disp.build_disposition(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, head_sha="b" * 40,
                                   owner_role="HR-04", action="correction",
                                   next_stage="correction")
        self.assertEqual("correction", d["next_stage"])
        with self.assertRaises(disp.DispositionError):
            disp.build_disposition(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, head_sha="b" * 40,
                                   owner_role="HR-04", action="cancel",
                                   next_stage="correction")
        with self.assertRaises(disp.DispositionError):
            disp.build_disposition(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, head_sha="zz",
                                   owner_role="HR-04", action="review",
                                   next_stage="review")

    def test_publish_idempotent_and_conflict(self):
        d = disp.build_disposition(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, head_sha="b" * 40,
                                   owner_role="HR-04", action="correction",
                                   next_stage="correction")
        comments = [comment_of(disp.DISPOSITION_MARKER,
                               disp.DISPOSITION_PAYLOAD_KEY, d)]
        out = disp.publish_disposition(1, d, repo="r", gh_json=None,
                                       read_comments=lambda i: comments)
        self.assertTrue(out["idempotent"])
        other = dict(d, disposition_id="d2", next_stage="cancelled")
        with self.assertRaisesRegex(disp.DispositionError, "conflicting"):
            disp.publish_disposition(1, other, repo="r", gh_json=None,
                                     read_comments=lambda i: comments)

    def test_consume_generation_exact_and_drift(self):
        d = disp.build_disposition(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, head_sha="b" * 40,
                                   owner_role="HR-04", action="review",
                                   next_stage="review")
        consumed = disp.consume_generation({"result_id": "r1",
                                            "head_sha": "b" * 40}, [d])
        self.assertEqual(d["disposition_id"], consumed["disposition_id"])
        self.assertIsNone(disp.consume_generation({"result_id": "r2",
                                                   "head_sha": "b" * 40}, [d]))
        with self.assertRaises(disp.DispositionError):
            disp.consume_generation({"result_id": "r1",
                                     "head_sha": "c" * 40}, [d])


class AcceptanceTest(unittest.TestCase):
    def test_only_configured_acceptance_role(self):
        r = result()
        d = acc.build_decision(issue=1, result_id="r1", dispatch_id="a" * 32,
                               active_pr=9, head_sha="b" * 40,
                               acceptance_role="HR-04", verdict="PASS")
        with self.assertRaisesRegex(acc.AcceptanceError, "Acceptance Role"):
            acc.publish_decision(1, d, repo="r",
                                 configured_acceptance_role="HR-05",
                                 current_result=r, gh_json=None,
                                 read_comments=lambda i: [])

    def test_binding_must_be_exact_current_result(self):
        r = result()
        d = acc.build_decision(issue=1, result_id="r1", dispatch_id="a" * 32,
                               active_pr=8, head_sha="b" * 40,
                               acceptance_role="HR-05", verdict="PASS")
        with self.assertRaisesRegex(acc.AcceptanceError, "exact current"):
            acc.publish_decision(1, d, repo="r",
                                 configured_acceptance_role="HR-05",
                                 current_result=r, gh_json=None,
                                 read_comments=lambda i: [])

    def test_pass_fail_roundtrip_and_conflict(self):
        r = result()
        d = acc.build_decision(issue=1, result_id="r1", dispatch_id="a" * 32,
                               active_pr=9, head_sha="b" * 40,
                               acceptance_role="HR-05", verdict="PASS")
        comments = [comment_of(acc.ACCEPTANCE_MARKER, acc.ACCEPTANCE_PAYLOAD_KEY,
                               d)]
        out = acc.publish_decision(1, d, repo="r",
                                   configured_acceptance_role="HR-05",
                                   current_result=r, gh_json=None,
                                   read_comments=lambda i: comments)
        self.assertTrue(out["idempotent"])
        fail = dict(d, decision_id="x2", verdict="FAIL")
        with self.assertRaisesRegex(acc.AcceptanceError, "conflicting verdict"):
            acc.publish_decision(1, fail, repo="r",
                                 configured_acceptance_role="HR-05",
                                 current_result=r, gh_json=None,
                                 read_comments=lambda i: comments)

    def test_stale_decision_bound_to_drifted_head(self):
        r = result(head="e" * 40)  # Result moved to a new head
        d = acc.build_decision(issue=1, result_id="r1", dispatch_id="a" * 32,
                               active_pr=9, head_sha="b" * 40,
                               acceptance_role="HR-05", verdict="PASS")
        comments = [comment_of(acc.ACCEPTANCE_MARKER, acc.ACCEPTANCE_PAYLOAD_KEY,
                               d)]
        with self.assertRaisesRegex(acc.AcceptanceError, "stale"):
            acc.decision_for(r, comments and acc.parse_decisions(comments)[1])


class OwnerScanTest(unittest.TestCase):
    def test_scan_pending_intake_and_role_gating(self):
        ctl = control()
        body = wc_body(ctl) + "\n" + BODY + "\n"
        r = result()
        # the canonical scan projects the Work Control from the LIST payload, so
        # the fixture carries the real body/state instead of a bodyless stub.
        listing = [{"number": 1, "title": "t", "state": "open", "body": body}]
        comments = [comment_of(nvr_marker(), nvr_key(), r)]

        def gh_json(cmd, context):
            return listing

        items = owner_v2.scan(gh_json,
                              lambda i: {"number": i, "state": "open",
                                         "body": body},
                              lambda i: comments)
        self.assertEqual(1, len(items))
        item = items[0]
        self.assertEqual("review", item.pending_action)
        self.assertEqual("HR-04", item.primary_responsible_role)
        self.assertEqual("HR-05", item.acceptance_role)
        # pending intake routes by exact ownership field
        self.assertEqual(1, len(owner_v2.pending_intake("HR-04", [item])))
        self.assertEqual([], owner_v2.pending_intake("HR-05", [item]))
        self.assertEqual([], owner_v2.pending_intake("HR-DEV-01", [item]))

    def test_waiting_review_without_decision_is_pending(self):
        ctl = control()
        body = wc_body(ctl) + "\n" + BODY + "\n"
        r = result()
        listing = [{"number": 1, "state": "open", "body": body}]
        comments = [comment_of(nvr_marker(), nvr_key(), r)]
        items = owner_v2.scan(lambda c, x: listing,
                              lambda i: {"number": i, "state": "open",
                                         "body": body},
                              lambda i: comments)
        self.assertEqual("review", items[0].pending_action)


def nvr_marker():
    import native_v2_result as nvr
    return nvr.RESULT_V2_MARKER


def nvr_key():
    import native_v2_result as nvr
    return nvr.RESULT_V2_PAYLOAD_KEY


class CorrectionAuthorizationTest(unittest.TestCase):
    def _args(self, **over):
        argv = ["--issue", "1", "--action", "correction", "--pr", "9",
                "--reviewed-head", "b" * 40, "--instruction-ref", "HR-04-1"]
        ns = adapter.build_parser().parse_args(argv)
        for k, v in over.items():
            setattr(ns, k, v)
        return ns

    def test_correction_requires_exact_result_and_fail_evidence(self):
        ctl = control()
        body = wc_body(ctl)
        r = result()
        comments = [comment_of(nvr_marker(), nvr_key(), r)]
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments):
            # no FAIL evidence yet -> BLOCK
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "FAIL acceptance decision"):
                adapter.prepare_action(self._args(), body, {})
        # exact acceptance FAIL decision authorizes
        d = acc.build_decision(issue=1, result_id="r1", dispatch_id="a" * 32,
                               active_pr=9, head_sha="b" * 40,
                               acceptance_role="HR-05", verdict="FAIL")
        comments.append(comment_of(acc.ACCEPTANCE_MARKER,
                                   acc.ACCEPTANCE_PAYLOAD_KEY, d))
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments):
            prepared = adapter.prepare_action(self._args(), body, {})
        value = prepared.new_control
        self.assertEqual(wc.MODE_CORRECTION, value.mode)
        self.assertEqual(3, value.revision)
        self.assertEqual(2, value.round)
        self.assertEqual({"pr": 9, "reviewed_head": "b" * 40,
                          "instruction_ref": "HR-04-1"}, value.correction)
        wco.verify_readback(prepared.new_body, prepared)

    def test_correction_cli_head_must_equal_result_binding(self):
        ctl = control()
        body = wc_body(ctl)
        r = result(head="c" * 40)  # published head differs from CLI
        comments = [comment_of(nvr_marker(), nvr_key(), r)]
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "does not equal"):
                adapter.prepare_action(self._args(), body, {})

    def test_correction_requires_state_ready(self):
        ctl = control(state=wc.STATE_BLOCKED)
        body = wc_body(ctl)
        comments = [comment_of(nvr_marker(), nvr_key(), result()),
                    comment_of(acc.ACCEPTANCE_MARKER, acc.ACCEPTANCE_PAYLOAD_KEY,
                               acc.build_decision(
                                   issue=1, result_id="r1",
                                   dispatch_id="a" * 32, active_pr=9,
                                   head_sha="b" * 40,
                                   acceptance_role="HR-05", verdict="FAIL"))]
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments):
            with self.assertRaisesRegex(wco.OwnerTransitionError,
                                        "state=ready"):
                adapter.prepare_action(self._args(), body, {})


class HR06MachineRoleLockTest(unittest.TestCase):
    """F28 (#2812): HR-06 is a machine-accepted Owner role (IA/UX/UI +
    Experience Acceptance) that never inherits HR-05 release Acceptance."""

    HR06_BODY = ("Primary Responsible Role: HR-06\n"
                 "Execution Role: HR-DEV-01 after Readiness PASS\n"
                 "Acceptance Role: HR-05\n")

    def test_hr06_primary_owner_parses_and_owns_owner_actions(self):
        ownership = roles.parse_static_ownership(self.HR06_BODY)
        self.assertEqual("HR-06", ownership["primary_responsible_role"])
        self.assertEqual("HR-05", ownership["acceptance_role"])
        for action in ("review", "decision", "correction"):
            with self.subTest(action=action):
                self.assertTrue(
                    roles.action_authorized("HR-06", action, ownership))

    def test_hr06_never_inherits_the_field_acceptance_authority(self):
        ownership = roles.parse_static_ownership(self.HR06_BODY)
        self.assertFalse(roles.action_authorized("HR-06", "acceptance",
                                                 ownership))
        self.assertTrue(roles.action_authorized("HR-05", "acceptance",
                                                ownership))
        self.assertFalse(roles.action_authorized("HR-05", "correction",
                                                 ownership))
        hr06_owned = roles.parse_static_ownership(
            self.HR06_BODY.replace("Acceptance Role: HR-05",
                                   "Acceptance Role: HR-06"))
        self.assertTrue(roles.action_authorized("HR-06", "acceptance",
                                                hr06_owned))

    def test_non_roles_and_free_text_fail_closed(self):
        for value in ("HR-07", "HR-99", "the quality owner"):
            with self.subTest(value=value):
                ownership = roles.parse_static_ownership(
                    self.HR06_BODY.replace("Primary Responsible Role: HR-06",
                                           f"Primary Responsible Role: {value}"))
                self.assertIsNone(ownership["primary_responsible_role"])
                self.assertFalse(roles.action_authorized("HR-06", "review",
                                                         ownership))


if __name__ == "__main__":
    unittest.main()
