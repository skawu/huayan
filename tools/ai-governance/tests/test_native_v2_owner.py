from __future__ import annotations

import argparse
import unittest
from unittest import mock

from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as owner
import native_v2_owner as adapter


def static_body() -> str:
    return (
        "Work Goal ID: WG\nPackage ID: PKG\nParent WBS: #1449\n"
        "Project: Project #2\nWork Type: AtomicTask\nProduct Stage: V0.0\n"
        "Product Version: V0.0.0.0\nPriority: P0\nQueue Order: 1\n"
        "Executor Profile: local-senior-dev\nRoute: governance.agent-assets\n"
        "Dependency Issues: []\nDependency PRs: []\nBase Policy: remote-main-at-claim\n"
        "Owner Gate: approved\nMax Rounds: 2\nPlanned Exit: completed\n"
    )


def control() -> wc.WorkControlV2:
    return wc.WorkControlV2(
        revision=1, work_goal_id="WG", issue=2552, package_id="PKG",
        state=wc.STATE_READY, dispatch_id="d1", round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=1,
        executor_profile="local-senior-dev", route="governance.agent-assets",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
        owner_gate="approved", planned_exit="completed", correction=None)


def body_with_control() -> str:
    return static_body() + "\n" + wc.render_work_control(control())


def args(action="ready", **values):
    data = dict(action=action, issue=2552, dry_run=False,
                pr=None, reviewed_head=None, instruction_ref=None)
    data.update(values)
    return argparse.Namespace(**data)


class NativeOwnerAdapterTests(unittest.TestCase):
    def test_static_ready_contract_is_complete_and_cli_cannot_supply_identity(self):
        parsed = adapter.parse_ready_static_contract(static_body())
        self.assertEqual("WG", parsed["work_goal_id"])
        self.assertEqual("PKG", parsed["package_id"])
        self.assertEqual({"issues": [], "prs": []}, parsed["dependencies"])
        self.assertEqual(2, parsed["max_rounds"])
        with self.assertRaises(adapter.OwnerAdapterError):
            adapter.parse_ready_static_contract(static_body().replace("Package ID: PKG\n", ""))

    def test_duplicate_static_fact_blocks(self):
        with self.assertRaises(adapter.OwnerAdapterError):
            adapter.parse_ready_static_contract(static_body() + "Route: code.cpp\n")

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
        with mock.patch.object(adapter.native_v2, "structural_admission") as gate:
            gate.return_value = wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok")
            with self.assertRaises(owner.OwnerTransitionError):
                adapter._prepare(args(), body_with_control())

    def test_ready_absent_control_uses_issue_static_contract(self):
        with mock.patch.object(adapter.native_v2, "structural_admission") as gate:
            gate.return_value = wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok")
            prepared = adapter._prepare(args(), static_body())
        self.assertEqual("WG", prepared.new_control.work_goal_id)
        self.assertEqual("PKG", prepared.new_control.package_id)
        self.assertEqual(2, prepared.new_control.max_rounds)

    def test_apply_detects_concurrent_body_drift_before_patch(self):
        initial = body_with_control()
        changed = initial + "\nconcurrent edit"
        with mock.patch.object(adapter, "fetch_issue", side_effect=[
            {"state": "open", "body": initial}, {"state": "open", "body": changed}
        ]), mock.patch.object(adapter, "patch_issue_body") as patch:
            with self.assertRaises(owner.OwnerTransitionError):
                adapter.apply(args("block"))
            patch.assert_not_called()


if __name__ == "__main__":
    unittest.main()
