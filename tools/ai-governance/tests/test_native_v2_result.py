from __future__ import annotations

import sys
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2 as nv
import native_v2_result as rv
from agent_governance import work_control_v2 as wc

EVIDENCE = {"validation": "focused-pass", "diff_check": "rc0"}


def control():
    return wc.WorkControlV2(
        issue=2552, work_goal_id="WG-2552", package_id="PKG-2552",
        dispatch_id="dispatch-1", state=wc.STATE_READY, mode=wc.MODE_FRESH,
        revision=1, round=1, owner_gate="approved", priority="P0",
        queue_order=90, route="governance.agent-assets",
        executor_profile="local-senior-dev", ready_epoch="epoch-1",
        ordered_children=[2552], dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim")


def issue_data():
    return {"number": 2552, "state": "open", "body": wc.render_work_control(control())}


def pr_data(sha="a" * 40):
    return {"number": 3000, "head": {"ref": "chore/task-2552", "sha": sha},
            "base": {"ref": "main"}}


def result_record(sha="a" * 40, evidence=None):
    return {
        "schema_version": 2, "result_id": "r1", "issue": 2552,
        "work_goal_id": "WG-2552", "package_id": "PKG-2552",
        "dispatch_id": "dispatch-1", "status": "waiting-review",
        "active_pr": 3000, "head_sha": sha, "round": 1,
        "agent_id": "agent-A", "published_at": "2026-08-31T00:00:00+00:00",
        "evidence": EVIDENCE if evidence is None else evidence,
    }


class ResultV2Tests(unittest.TestCase):
    def test_evidence_is_required(self):
        with self.assertRaises(rv.ResultV2Error):
            rv.publish_waiting_review(
                2552, dispatch_id="dispatch-1", agent_id="agent-A",
                active_pr=3000, head_sha="a" * 40, evidence={})

    def test_head_must_be_exact_sha(self):
        with self.assertRaises(rv.ResultV2Error):
            rv.publish_waiting_review(2552, dispatch_id="dispatch-1",
                                      agent_id="agent-A", active_pr=3000,
                                      head_sha="pending", evidence=EVIDENCE)

    def test_live_pr_branch_and_head_are_bound(self):
        with mock.patch.object(nv, "read_issue", return_value=issue_data()), \
             mock.patch.object(rv, "_fetch_pr", return_value=pr_data("b" * 40)):
            with self.assertRaises(rv.ResultV2Error):
                rv.publish_waiting_review(2552, dispatch_id="dispatch-1",
                                          agent_id="agent-A", active_pr=3000,
                                          head_sha="a" * 40, evidence=EVIDENCE)

    def test_identical_existing_result_is_idempotent(self):
        existing = result_record()
        comments = [{"body": rv._render(existing), "id": 9}]
        with mock.patch.object(nv, "read_issue", return_value=issue_data()), \
             mock.patch.object(rv, "_fetch_pr", return_value=pr_data()), \
             mock.patch.object(nv, "fetch_comments", return_value=comments), \
             mock.patch.object(nv, "_json") as writer:
            out = rv.publish_waiting_review(
                2552, dispatch_id="dispatch-1", agent_id="agent-A",
                active_pr=3000, head_sha="a" * 40, evidence=EVIDENCE)
        self.assertTrue(out["idempotent"])
        writer.assert_not_called()

    def test_different_evidence_conflicts(self):
        existing = result_record(evidence={"validation": "old"})
        comments = [{"body": rv._render(existing), "id": 9}]
        with mock.patch.object(nv, "read_issue", return_value=issue_data()), \
             mock.patch.object(rv, "_fetch_pr", return_value=pr_data()), \
             mock.patch.object(nv, "fetch_comments", return_value=comments):
            with self.assertRaises(rv.ResultV2Error):
                rv.publish_waiting_review(
                    2552, dispatch_id="dispatch-1", agent_id="agent-A",
                    active_pr=3000, head_sha="a" * 40, evidence=EVIDENCE)

    def test_conflicting_existing_result_blocks(self):
        existing = result_record("b" * 40)
        comments = [{"body": rv._render(existing), "id": 9}]
        with mock.patch.object(nv, "read_issue", return_value=issue_data()), \
             mock.patch.object(rv, "_fetch_pr", return_value=pr_data()), \
             mock.patch.object(nv, "fetch_comments", return_value=comments):
            with self.assertRaises(rv.ResultV2Error):
                rv.publish_waiting_review(
                    2552, dispatch_id="dispatch-1", agent_id="agent-A",
                    active_pr=3000, head_sha="a" * 40, evidence=EVIDENCE)

    def test_write_requires_exact_post_readback(self):
        written = []

        def comments():
            if not written:
                return []
            return [{"body": written[0], "id": 77}]

        def write(cmd, context):
            body_arg = [x for x in cmd if x.startswith("body=")][0]
            written.append(body_arg[len("body="):])
            return {"id": 77}

        with mock.patch.object(nv, "read_issue", return_value=issue_data()), \
             mock.patch.object(rv, "_fetch_pr", return_value=pr_data()), \
             mock.patch.object(nv, "fetch_comments", side_effect=lambda _issue: comments()), \
             mock.patch.object(nv, "_json", side_effect=write):
            out = rv.publish_waiting_review(
                2552, dispatch_id="dispatch-1", agent_id="agent-A",
                active_pr=3000, head_sha="a" * 40, evidence=EVIDENCE)
        self.assertTrue(out["ok"])
        self.assertFalse(out["idempotent"])
        self.assertEqual(77, out["comment_id"])


if __name__ == "__main__":
    unittest.main()
