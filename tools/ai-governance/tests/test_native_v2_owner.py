from __future__ import annotations

import argparse
import unittest
from unittest import mock

from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as owner
import native_v2_owner as adapter


def body_with_control() -> str:
    ctl = wc.WorkControlV2(
        issue=2552, work_goal_id="WG", package_id="PKG", dispatch_id="d1",
        state=wc.STATE_READY, mode=wc.MODE_FRESH, revision=1, round=1,
        owner_gate="approved", priority="P0", queue_order=1,
        route="governance.agent-assets", executor_profile="local-senior-dev",
        ready_epoch="e1", ordered_children=[2552], dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim")
    return (
        "Parent WBS: #1449\nProduct Stage: V0.0\nProduct Version: V0.0.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n\n" + wc.render_work_control(ctl)
    )


class NativeOwnerAdapterTests(unittest.TestCase):
    def test_correction_requires_exact_live_pr_head(self):
        with mock.patch.object(adapter, "fetch_pr", return_value={
            "state": "open", "head": {"sha": "b" * 40}
        }):
            with self.assertRaises(adapter.OwnerAdapterError):
                adapter.require_live_pr_head(3000, "a" * 40)

    def test_completion_requires_merge_commit_ancestor_of_main(self):
        with mock.patch.object(adapter, "fetch_pr", return_value={
            "merged_at": "2026-08-31T00:00:00Z", "merge_commit_sha": "a" * 40
        }), mock.patch.object(adapter, "_json", return_value={"status": "diverged"}):
            with self.assertRaises(adapter.OwnerAdapterError):
                adapter.require_merged_on_main(3000)

    def test_ready_existing_control_fails_in_pure_transition(self):
        body = body_with_control()
        args = argparse.Namespace(
            action="ready", issue=2552, work_goal_id="WG", package_id="PKG",
            priority="P0", queue_order=1, route="governance.agent-assets",
            executor_profile="local-senior-dev", dependency_issue=[], dependency_pr=[],
            owner_gate="approved", pr=None, reviewed_head=None, instruction_ref=None)
        with mock.patch.object(adapter.native_v2, "structural_admission") as gate:
            gate.return_value = wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok")
            with self.assertRaises(owner.OwnerTransitionError):
                adapter._prepare(args, body)

    def test_apply_detects_concurrent_body_drift_before_patch(self):
        initial = body_with_control()
        changed = initial + "\nconcurrent edit"
        args = argparse.Namespace(
            action="reclaim", issue=2552, dry_run=False,
            work_goal_id=None, package_id=None, priority="P0", queue_order=1,
            route=None, executor_profile="local-senior-dev", owner_gate="approved",
            dependency_issue=[], dependency_pr=[], pr=None, reviewed_head=None,
            instruction_ref=None)
        with mock.patch.object(adapter, "fetch_issue", side_effect=[
            {"state": "open", "body": initial}, {"state": "open", "body": changed}
        ]), mock.patch.object(adapter, "patch_issue_body") as patch:
            with self.assertRaises(owner.OwnerTransitionError):
                adapter.apply(args)
            patch.assert_not_called()


if __name__ == "__main__":
    unittest.main()
