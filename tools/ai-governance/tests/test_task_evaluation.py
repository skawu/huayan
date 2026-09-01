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
import owner_v2  # noqa: E402
import task_evaluation as tev  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as wco  # noqa: E402


def control(**over):
    base = dict(
        revision=2, work_goal_id="WG-T", issue=1, package_id="PKG-T",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=3,
        mode=wc.MODE_FRESH, priority="P1", queue_order=1,
        executor_profile="HR-DEV-01", route="generic",
        dependencies={"issues": []}, base_policy="protected-main",
        owner_gate="not-required", planned_exit="completed",
        correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


def wc_body(ctl):
    return f"## t\n{wc.render_work_control(ctl)}\n"


def comment_of(marker, payload_key, data):
    return {"body": f"{marker}\n```json\n{json.dumps({payload_key: data})}\n```",
            "id": 12}


RESULT = {"schema_version": 2, "result_id": "r1", "issue": 1,
          "work_goal_id": "WG-T", "package_id": "PKG-T",
          "dispatch_id": "a" * 32, "status": "waiting-review", "round": 1,
          "agent_id": "agent-A", "published_at": "t", "evidence": {"v": 1},
          "active_pr": 9, "head_sha": "b" * 40, "owner_action_required": True,
          "owner_role": "", "action_type": "review", "blocking": False,
          "question_or_action": "", "recommended_next_action": ""}


class TaskEvaluationTest(unittest.TestCase):
    def test_outcome_rules(self):
        tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                             head_sha="b" * 40, merge_sha="c" * 40,
                             outcome="PASS", evaluator_role="HR-05")
        with self.assertRaisesRegex(tev.EvaluationError, "PASS forbids"):
            tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                                 head_sha="b" * 40, merge_sha="c" * 40,
                                 outcome="PASS", evaluator_role="HR-05",
                                 followups=["#1"])
        with self.assertRaisesRegex(tev.EvaluationError, "requires followup"):
            tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                                 head_sha="b" * 40, merge_sha="c" * 40,
                                 outcome="PASS_WITH_FOLLOWUP",
                                 evaluator_role="HR-05")
        with self.assertRaisesRegex(tev.EvaluationError, "outside frozen"):
            tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                                 head_sha="b" * 40, merge_sha="c" * 40,
                                 outcome="GREAT", evaluator_role="HR-05")

    def test_exactly_one_conflicting_outcome_blocks(self):
        e1 = tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                                  head_sha="b" * 40, merge_sha="c" * 40,
                                  outcome="PASS", evaluator_role="HR-05")
        e2 = dict(e1, evaluation_id="e2", outcome="FAIL_REOPEN_CURRENT")
        self.assertIsNone(tev.exact_evaluation(1, []))
        self.assertEqual("PASS", tev.exact_evaluation(1, [e1])["outcome"])
        with self.assertRaisesRegex(tev.EvaluationError, "conflicting"):
            tev.exact_evaluation(1, [e1, e2])

    def test_publish_exactly_one(self):
        e = tev.build_evaluation(issue=1, result_id="r1", dispatch_id="a" * 32,
                                 head_sha="b" * 40, merge_sha="c" * 40,
                                 outcome="PASS", evaluator_role="HR-05")
        comments = [comment_of(tev.EVALUATION_MARKER,
                               tev.EVALUATION_PAYLOAD_KEY, e)]
        out = tev.publish_evaluation(1, e, repo="r", gh_json=None,
                                     read_comments=lambda i: comments)
        self.assertTrue(out["idempotent"])
        e2 = dict(e, evaluation_id="e2", outcome="PASS_WITH_FOLLOWUP",
                  followups=["#9"])
        with self.assertRaisesRegex(tev.EvaluationError, "exactly-one"):
            tev.publish_evaluation(1, e2, repo="r", gh_json=None,
                                   read_comments=lambda i: comments)


class CompletionChainTest(unittest.TestCase):
    def _chain_comments(self, *, merged=True, head="b" * 40,
                        merge_sha="c" * 40, verdict="PASS",
                        eval_outcome="PASS", eval_merge="c" * 40,
                        main_sha="d" * 40, result=None, with_eval=True,
                        dec_head=None):
        result = dict(RESULT, head_sha=head) if result is None else result
        comments = [comment_of(nvr(), nvrk(), result)]
        if verdict:
            comments.append(comment_of(
                acc.ACCEPTANCE_MARKER, acc.ACCEPTANCE_PAYLOAD_KEY,
                acc.build_decision(issue=1, result_id="r1",
                                   dispatch_id="a" * 32, active_pr=9,
                                   head_sha=dec_head or head,
                                   acceptance_role="HR-05",
                                   verdict=verdict)))
        if with_eval:
            comments.append(comment_of(
                tev.EVALUATION_MARKER, tev.EVALUATION_PAYLOAD_KEY,
                tev.build_evaluation(issue=1, result_id="r1",
                                     dispatch_id="a" * 32, head_sha=head,
                                     merge_sha=eval_merge, outcome=eval_outcome,
                                     evaluator_role="HR-05")))
        return comments, {"merged": merged, "merge_commit_sha": merge_sha,
                          "head": {"sha": head}}, main_sha

    def _run_completed(self, comments, pr_detail, main_sha):
        import native_v2 as nv2
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments), \
                mock.patch.object(nv2, "read_pr", return_value=pr_detail), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  return_value=main_sha), \
                mock.patch.object(nv2, "ancestry_status",
                                  return_value=(True, True)):
            return adapter.prepare_action(
                adapter.build_parser().parse_args(
                    ["--issue", "1", "--action", "completed", "--pr", "9"]),
                wc_body(control()), {})

    def test_full_chain_completes(self):
        comments, pr_detail, main_sha = self._chain_comments()
        prepared = self._run_completed(comments, pr_detail, main_sha)
        value = prepared.new_control
        self.assertEqual(wc.STATE_COMPLETED, value.state)
        self.assertEqual(wc.MODE_COMPLETED, value.mode)
        wco.verify_readback(prepared.new_body, prepared)

    def test_arbitrary_stale_pr_cannot_complete(self):
        comments, pr_detail, main_sha = self._chain_comments()
        args = adapter.build_parser().parse_args(
            ["--issue", "1", "--action", "completed", "--pr", "77"])
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments), \
                mock.patch.object(nv2 := __import__("native_v2"), "read_pr",
                                  return_value=pr_detail):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "does not equal"):
                adapter.prepare_action(args, wc_body(control()), {})

    def test_acceptance_mismatch_blocks(self):
        comments, pr_detail, main_sha = self._chain_comments(verdict="FAIL")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "PASS"):
            self._run_completed(comments, pr_detail, main_sha)
        # stale acceptance bound to a drifted head
        comments2, pr_detail2, main2 = self._chain_comments(
            head="e" * 40, dec_head="b" * 40)
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "stale|drifted"):
            self._run_completed(comments2, pr_detail2, main2)

    def test_unmerged_pr_blocks(self):
        comments, pr_detail, main_sha = self._chain_comments(merged=False)
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "not merged"):
            self._run_completed(comments, pr_detail, main_sha)

    def test_non_ancestor_merge_blocks(self):
        comments, pr_detail, main_sha = self._chain_comments()
        import native_v2 as nv2
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments), \
                mock.patch.object(nv2, "read_pr", return_value=pr_detail), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  return_value=main_sha), \
                mock.patch.object(nv2, "ancestry_status",
                                  return_value=(True, False)):
            with self.assertRaisesRegex(adapter.OwnerAdapterError, "ancestor"):
                adapter.prepare_action(
                    adapter.build_parser().parse_args(
                        ["--issue", "1", "--action", "completed", "--pr", "9"]),
                    wc_body(control()), {})

    def test_unreadable_ancestry_blocks(self):
        comments, pr_detail, main_sha = self._chain_comments()
        import native_v2 as nv2
        with mock.patch.object(adapter, "read_issue_comments",
                               return_value=comments), \
                mock.patch.object(nv2, "read_pr", return_value=pr_detail), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  return_value=main_sha), \
                mock.patch.object(nv2, "ancestry_status",
                                  return_value=(False, False)):
            with self.assertRaisesRegex(adapter.OwnerAdapterError, "unreadable"):
                adapter.prepare_action(
                    adapter.build_parser().parse_args(
                        ["--issue", "1", "--action", "completed", "--pr", "9"]),
                    wc_body(control()), {})

    def test_missing_or_conflicting_evaluation_blocks(self):
        comments, pr_detail, main_sha = self._chain_comments(with_eval=False)
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Task Evaluation"):
            self._run_completed(comments, pr_detail, main_sha)
        comments2, pr2, m2 = self._chain_comments(
            eval_outcome="FAIL_REOPEN_CURRENT")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "outcome"):
            self._run_completed(comments2, pr2, m2)

    def test_terminal_cannot_reopen(self):
        ctl = control(state=wc.STATE_COMPLETED, mode=wc.MODE_COMPLETED)
        body = wc_body(ctl)
        exp = wco.expected_authority(1, body)
        with self.assertRaisesRegex(wco.OwnerTransitionError, "immutable"):
            wco.prepare_completed(body, exp)


def nvr():
    import native_v2_result as nvr_
    return nvr_.RESULT_V2_MARKER


def nvrk():
    import native_v2_result as nvr_
    return nvr_.RESULT_V2_PAYLOAD_KEY


class WbsProjectionTest(unittest.TestCase):
    def _item(self, issue, state, pending=None):
        item = owner_v2.OwnerItem(issue=issue, work_goal_id=f"WG-{issue}",
                                  package_id="P", dispatch_id="a" * 32,
                                  state=state)
        item.pending_action = pending
        return item

    def test_pending_intake_prevents_parent_closure(self):
        T = wc.TERMINAL_STATES
        children = [self._item(2, T[0]), self._item(3, T[1])]
        projection = owner_v2.wbs_closure_projection(1, children)
        self.assertTrue(projection["closable"])
        children.append(self._item(4, T[0], pending="decision"))
        projection = owner_v2.wbs_closure_projection(1, children)
        self.assertFalse(projection["closable"])
        self.assertEqual(1, projection["pending_intake"])

    def test_non_terminal_children_block_parent(self):
        children = [self._item(2, wc.STATE_COMPLETED),
                    self._item(3, wc.STATE_READY)]
        projection = owner_v2.wbs_closure_projection(1, children)
        self.assertFalse(projection["closable"])
        self.assertFalse(projection["all_terminal"])
        # no children -> not closable (nothing proven closed)
        self.assertFalse(owner_v2.wbs_closure_projection(1, [])["closable"])


if __name__ == "__main__":
    unittest.main()
