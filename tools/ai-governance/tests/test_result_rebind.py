"""#2672 Phase D: focused hermetic matrix for the correction Result rebind.

Every test is transport-free (GitHub reads are patched); each refusal carries
its deterministic machine reason.  Zero #2665 source delta is asserted by
never touching product code and by the WC-shape assertions below.
"""
import json
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2 as nv2
import native_v2_result as nvr
import native_v2_owner as owner
from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as wo

HEAD_OLD = "a" * 40          # head bound by the consumed waiting-review Result
HEAD_NEW = "b" * 40          # reviewed head of the correction (live PR head)
OLD_DISPATCH = "d" * 32
NEW_DISPATCH = "e" * 32
RESULT_ID = "11111111-2222-3333-4444-555555555555"
PASS_REVIEW_ID = "5138466552"


def _control(**over):
    base = dict(
        revision=4, work_goal_id="WG", issue=2665, package_id="PKG",
        state=wc.STATE_BLOCKED, dispatch_id=OLD_DISPATCH, round=1, max_rounds=1,
        mode=wc.MODE_FRESH, priority="P0", queue_order=1,
        executor_profile="HR-DEV-01", route="governance.native-v2",
        dependencies={"issues": [], "prs": []}, base_policy="protected-main",
        owner_gate="not-required", planned_exit="waiting-review",
        correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


def _body(control):
    return "body head\n" + wc.render_work_control(control)


def _waiting_review_result(**over):
    kw = dict(issue=2665, work_goal_id="WG", package_id="PKG",
              dispatch_id=OLD_DISPATCH, status=wc.RESULT_WAITING_REVIEW,
              round=1, agent_id="codebuddy-maoxu-huayan-ws-main",
              evidence={"bounded": "evidence"}, active_pr=2671,
              head_sha=HEAD_OLD, owner_role="HR-05",
              question_or_action="q", recommended_next_action="n")
    kw.update(over)
    if kw["status"] != wc.RESULT_WAITING_REVIEW:
        # pre-PR terminals carry no PR/head identity (frozen Result schema)
        kw["active_pr"] = None
        kw["head_sha"] = None
    return nvr.build_result(**kw)


def _result_comment(**over):
    return {"id": 9001, "body": nvr.render_result(_waiting_review_result(**over))}


def _fake_gh(pr_state="open", pr_head=HEAD_NEW, reviews=None):
    def fake(cmd, ctx):
        target = cmd[2] if len(cmd) > 2 else ""
        if "/reviews" in target:
            return list(reviews if reviews is not None else [
                {"id": PASS_REVIEW_ID,
                 "body": f"`head={HEAD_NEW}; technical_outcome=PASS; "
                         f"ready=NO; merge=HOLD_RESULT_REBIND`"}])
        if target.endswith("/pulls/2671"):
            return {"state": pr_state, "head": {"sha": pr_head}}
        raise AssertionError("unexpected gh call: %r" % (cmd,))
    return fake


class _FactsBase(unittest.TestCase):
    """Patch the module-level transport hooks used by the fact proofs."""

    def setUp(self, *, comments=None, pr_state="open", pr_head=HEAD_NEW,
             reviews=None):
        self.comments = comments if comments is not None else [_result_comment()]
        patches = [
            mock.patch.object(owner, "read_issue",
                              lambda issue, gh: {"state": "open"}),
            mock.patch.object(owner, "read_issue_comments",
                              lambda issue: self.comments),
            mock.patch.object(owner, "_gh_json",
                              _fake_gh(pr_state=pr_state, pr_head=pr_head,
                                       reviews=reviews)),
        ]
        for p in patches:
            p.start()
            self.addCleanup(p.stop)


class TestResultRebindFacts(_FactsBase):
    """R1 mechanical eligibility (native_v2_owner._require_result_rebind_facts)."""

    def test_legal_rebind_facts_pass(self):
        control = _control()
        out = owner._require_result_rebind_facts(
            2665, control, pr=2671, reviewed_head=HEAD_NEW,
            instruction_ref=PASS_REVIEW_ID)
        self.assertEqual(out["review_id"], PASS_REVIEW_ID)
        self.assertEqual(out["pr"], 2671)

    def test_blocks_when_result_status_not_waiting_review(self):
        comments = [_result_comment(status=wc.RESULT_FAILED_MECHANICAL)]
        self.setUp(comments=comments)
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("waiting-review", str(ctx.exception))

    def test_blocks_when_result_binds_other_pr(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=999, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("must bind PR #999", str(ctx.exception))

    def test_blocks_when_result_not_newest(self):
        newer = _result_comment(
            dispatch_id="9" * 32, status=wc.RESULT_FAILED_MECHANICAL)
        comments = [_result_comment(), newer]
        self.setUp(comments=comments)
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("newest", str(ctx.exception))

    def test_blocks_when_live_pr_head_drifts(self):
        self.setUp(pr_head="c" * 40)
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("drifted", str(ctx.exception))

    def test_blocks_when_pr_closed(self):
        self.setUp(pr_state="closed")
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("not open", str(ctx.exception))

    def test_blocks_without_pass_review(self):
        self.setUp(reviews=[{"id": "1", "body": "looks fine"}])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("technical_outcome=PASS", str(ctx.exception))

    def test_blocks_when_instruction_ref_misses_review(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref="some-other-comment")
        self.assertIn("--instruction-ref", str(ctx.exception))

    def test_blocks_when_review_head_mismatch(self):
        self.setUp(reviews=[{"id": PASS_REVIEW_ID,
                             "body": f"head={HEAD_OLD}; "
                                     f"technical_outcome=PASS"}])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_result_rebind_facts(
                2665, _control(), pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("technical_outcome=PASS", str(ctx.exception))


class TestPrepareResultRebind(unittest.TestCase):
    """R1 transition shape: new dispatch / same round / no Claim / provenance."""

    def test_legal_rebind_keeps_round_produces_new_dispatch(self):
        control = _control()
        prepared = wo.prepare_result_rebind(
            _body(control), wo.expected_authority(2665, _body(control)),
            pr=2671, reviewed_head=HEAD_NEW,
            instruction_ref=PASS_REVIEW_ID)
        nc = prepared.new_control
        self.assertEqual(nc.state, wc.STATE_READY)
        self.assertEqual(nc.round, 1)                     # semantic round kept
        self.assertEqual(nc.revision, 5)
        self.assertNotEqual(nc.dispatch_id, OLD_DISPATCH)  # exactly one NEW
        self.assertEqual(nc.mode, wc.MODE_CORRECTION)      # bounded provenance
        self.assertEqual(nc.correction,
                         {"pr": 2671, "reviewed_head": HEAD_NEW,
                          "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        self.assertEqual(nc.work_goal_id, "WG")
        self.assertEqual(nc.package_id, "PKG")
        self.assertEqual(nc.max_rounds, 1)
        parsed, code, _diag = wc.parse_work_control(prepared.new_body)
        self.assertIsNotNone(parsed, code)
        self.assertNotIn("huayan-claim", prepared.new_body)  # never a Claim

    def test_blocks_on_ready_state(self):
        control = _control(state=wc.STATE_READY)
        with self.assertRaises(wo.OwnerTransitionError) as ctx:
            wo.prepare_result_rebind(
                _body(control), wo.expected_authority(2665, _body(control)),
                pr=2671, reviewed_head=HEAD_NEW,
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("blocked|needs-decision", str(ctx.exception))

    def test_blocks_on_bad_head(self):
        control = _control()
        with self.assertRaises(wo.OwnerTransitionError) as ctx:
            wo.prepare_result_rebind(
                _body(control), wo.expected_authority(2665, _body(control)),
                pr=2671, reviewed_head="zzz",
                instruction_ref=PASS_REVIEW_ID)
        self.assertIn("exact pr/reviewed_head", str(ctx.exception))


class TestCorrectionUnchanged(unittest.TestCase):
    """R3 invariant: prepare_correction semantics are never weakened."""

    def test_prepare_correction_still_increments_round(self):
        control = _control(state=wc.STATE_READY, max_rounds=2)
        prepared = wo.prepare_correction(
            _body(control), wo.expected_authority(2665, _body(control)),
            pr=2671, reviewed_head=HEAD_NEW,
            instruction_ref=PASS_REVIEW_ID)
        self.assertEqual(prepared.new_control.round, 2)
        self.assertEqual(prepared.new_control.mode, wc.MODE_CORRECTION)


class TestFreshRecoveryScope(_FactsBase):
    """The #2665 incident shape stays fresh-recovery-ineligible."""

    def test_fresh_recovery_rejects_waiting_review(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_fresh_recovery_facts(2665, _control())
        self.assertIn("failed-mechanical", str(ctx.exception))


class TestRebindPublication(unittest.TestCase):
    """R2: the fresh Result must bind the authorized PR/head, exactly one."""

    def _publish(self, control, result, pre_comments):
        calls = {"posted": False}

        def read_comments(issue):
            if calls["posted"]:
                return pre_comments + [{
                    "id": 555,
                    "body": nvr.render_result(json.loads(json.dumps(result)))}]
            return pre_comments

        def fake_gh(cmd, ctx):
            target = cmd[2] if len(cmd) > 2 else ""
            if "/comments" in target and "-f" in cmd:
                calls["posted"] = True
                return {"id": 555}
            if target.endswith("/pulls/2671"):
                return {"state": "open", "head": {"sha": HEAD_NEW}}
            raise AssertionError("unexpected gh call: %r" % (cmd,))

        issue_data = {"state": "open", "body": _body(control)}
        # #2687 R2-2: revision binding is mandatory at the publication boundary;
        # the Result is prepared from THIS control, so bind its revision.
        return nvr.publish_result(
            2665, result, repo="skawu/huayan", gh_json=fake_gh,
            read_comments=read_comments,
            read_issue=lambda i: issue_data,
            expected_revision=control.revision)

    def test_fresh_result_binds_reviewed_head_exactly_once(self):
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id=NEW_DISPATCH, mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": HEAD_NEW,
                                       "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        result = _waiting_review_result(dispatch_id=NEW_DISPATCH,
                                        head_sha=HEAD_NEW)
        out = self._publish(control, result, [_result_comment()])
        self.assertTrue(out.get("ok"))
        self.assertFalse(out.get("idempotent"))

    def test_rebind_result_head_drift_rejected(self):
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id=NEW_DISPATCH, mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": HEAD_NEW,
                                       "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        result = _waiting_review_result(dispatch_id=NEW_DISPATCH,
                                        head_sha=HEAD_OLD)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            self._publish(control, result, [_result_comment()])
        self.assertIn("reviewed head", str(ctx.exception))

    def test_rebind_result_pr_drift_rejected(self):
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id=NEW_DISPATCH, mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": HEAD_NEW,
                                       "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        result = _waiting_review_result(dispatch_id=NEW_DISPATCH,
                                        head_sha=HEAD_NEW, active_pr=999)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            self._publish(control, result, [_result_comment()])
        self.assertIn("correction PR", str(ctx.exception))

    def test_old_result_cannot_bind_new_dispatch(self):
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id=NEW_DISPATCH, mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": HEAD_NEW,
                                       "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        result = _waiting_review_result(dispatch_id=OLD_DISPATCH,
                                        head_sha=HEAD_NEW)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            self._publish(control, result, [_result_comment()])
        self.assertIn("immutable Result", str(ctx.exception))

    def test_fresh_mode_publication_unaffected(self):
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id=NEW_DISPATCH, mode=wc.MODE_FRESH)
        result = _waiting_review_result(dispatch_id=NEW_DISPATCH,
                                        head_sha=HEAD_OLD)
        out = self._publish(control, result, [])
        self.assertTrue(out.get("ok"))


class TestResumeFailClosed(unittest.TestCase):
    """R3: resume never re-grants a review-consumed generation."""

    def test_resume_wiring_blocks_on_consumed_review(self):
        control = _control()
        with mock.patch.object(owner, "read_issue_comments",
                               lambda issue: [_result_comment()]):
            with self.assertRaises(owner.OwnerAdapterError) as ctx:
                owner._require_no_mutation_on_consumed_review(2665, control)
        self.assertIn("B-CORRECTION-DISPATCH-REQUIRED", str(ctx.exception))

    def test_helper_blocks_waiting_review(self):
        results = [_waiting_review_result()]
        with self.assertRaises(wo.OwnerTransitionError) as ctx:
            wo.require_correction_dispatch_before_mutation(_control(), results)
        self.assertIn("B-CORRECTION-DISPATCH-REQUIRED", str(ctx.exception))

    def test_helper_allows_correction_generation(self):
        control = _control(mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": HEAD_NEW,
                                       "instruction_ref": "result-rebind:" + PASS_REVIEW_ID})
        self.assertIsNone(
            wo.require_correction_dispatch_before_mutation(
                control, [_waiting_review_result()]))

    def test_helper_allows_failed_mechanical(self):
        results = [_waiting_review_result(status=wc.RESULT_FAILED_MECHANICAL)]
        self.assertIsNone(
            wo.require_correction_dispatch_before_mutation(_control(), results))

    def test_helper_allows_no_results(self):
        self.assertIsNone(wo.require_correction_dispatch_before_mutation(
            _control(), []))


if __name__ == "__main__":
    unittest.main()
class TestOrdinaryCorrectionPublication(unittest.TestCase):
    """R3/5140233339: ordinary correction generations (no reserved marker)
    must keep legal changed-head waiting-review publication; they must never
    be misclassified as rebind."""

    def _publish(self, control, result):
        posted = {"v": False}

        def read_comments(issue):
            if posted["v"]:
                return [_result_comment(), {"id": 555,
                    "body": nvr.render_result(json.loads(json.dumps(result)))}]
            return [_result_comment()]

        def fake_gh(cmd, ctx):
            target = cmd[2] if len(cmd) > 2 else ""
            if "/comments" in target and "-f" in cmd:
                posted["v"] = True
                return {"id": 555}
            if target.endswith("/pulls/2671"):
                return {"state": "open", "head": {"sha": "c" * 40}}
            raise AssertionError("unexpected gh call: %r" % (cmd,))

        return nvr.publish_result(
            2665, result, repo="skawu/huayan", gh_json=fake_gh,
            read_comments=read_comments,
            read_issue=lambda i: {"state": "open", "body": _body(control)},
            expected_revision=control.revision)

    def test_ordinary_correction_changed_head_publication_passes(self):
        # ordinary correction: mode=correction WITHOUT result-rebind marker,
        # delivered head B differs from old reviewed head A -> must publish.
        control = _control(state=wc.STATE_READY, revision=5,
                           dispatch_id="0" * 32, mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671, "reviewed_head": "a" * 40,
                                       "instruction_ref": PASS_REVIEW_ID})
        result = _waiting_review_result(dispatch_id="0" * 32,
                                        head_sha="c" * 40)  # legitimately changed
        out = self._publish(control, result)
        self.assertTrue(out.get("ok"))
        self.assertFalse(nvr.is_result_rebind_generation(control))

    def test_ordinary_correction_not_misclassified_as_rebind(self):
        control = _control(mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671,
                                       "reviewed_head": "a" * 40,
                                       "instruction_ref": PASS_REVIEW_ID})
        self.assertFalse(nvr.is_result_rebind_generation(control))

    def test_rebind_generation_recognized_by_marker(self):
        control = _control(mode=wc.MODE_CORRECTION,
                           correction={"pr": 2671,
                                       "reviewed_head": "b" * 40,
                                       "instruction_ref":
                                           "result-rebind:" + PASS_REVIEW_ID})
        self.assertTrue(nvr.is_result_rebind_generation(control))

    def test_plain_wc_is_not_rebind(self):
        self.assertFalse(nvr.is_result_rebind_generation(_control()))

