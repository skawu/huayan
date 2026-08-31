from __future__ import annotations

import unittest
from unittest import mock

import native_v2_migrate as adapter
from agent_governance import migrate_legacy_v1 as migration
from agent_governance import work_control_v2 as wc


def legacy_body() -> str:
    return (
        "Parent WBS: #1449\nProduct Stage: V0.0\nProduct Version: V0.0.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n\n"
        + migration.V1_EXEC_MARKER + "\n```json\n"
        + '{"huayan_execution":{"schema_version":1,"kind":"execution-package",'
          '"package_id":"PKG","work_goal_id":"WG","state":"ready",'
          '"priority":"P0","queue_order":1,"executor_profile":"local-senior-dev",'
          '"route":"governance.agent-assets","ordered_children":[2552],'
          '"dependencies":{"issues":[],"prs":[]},"base_policy":"remote-main-at-claim",'
          '"owner_gate":"approved","max_rounds":1,"planned_exit":"completed"}}'
        + "\n```\n"
        + migration.V1_READY_MARKER + "\n```json\n"
        + '{"issue":2552,"work_goal_id":"WG","ready_epoch":"old"}'
        + "\n```\n"
        + migration.V1_MACHINE_MARKER + "\n```json\n"
        + '{"machine_state":{"status":"active"}}'
        + "\n```\n"
    )


class NativeMigrationAdapterTests(unittest.TestCase):
    def test_admission_block_prevents_patch(self):
        body = legacy_body()
        with mock.patch.object(adapter, "fetch_open_issue", return_value={
            "number": 2552, "state": "open", "body": body
        }), mock.patch.object(adapter.native_v2, "structural_admission") as gate, \
             mock.patch.object(adapter, "patch_body") as patch:
            gate.return_value = wc.StructuralAdmissionResult(False, "GATE-ST-202", "not admitted")
            with self.assertRaises(adapter.MigrationAdapterError):
                adapter.migrate(2552)
            patch.assert_not_called()

    def test_prewrite_body_drift_blocks_without_patch(self):
        body = legacy_body()
        drift = body + "\nconcurrent-edit"
        with mock.patch.object(adapter, "fetch_open_issue", side_effect=[
            {"number": 2552, "state": "open", "body": body},
            {"number": 2552, "state": "open", "body": drift},
        ]), mock.patch.object(adapter.native_v2, "structural_admission") as gate, \
             mock.patch.object(adapter, "patch_body") as patch:
            gate.return_value = wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok")
            with self.assertRaises(adapter.MigrationAdapterError):
                adapter.migrate(2552)
            patch.assert_not_called()

    def test_single_patch_removes_legacy_and_preserves_identity(self):
        body = legacy_body()
        written = {}
        def patch(issue, new_body):
            written["body"] = new_body
        def fetch(issue):
            if "body" in written:
                return {"number": issue, "state": "open", "body": written["body"]}
            return {"number": issue, "state": "open", "body": body}
        with mock.patch.object(adapter, "fetch_open_issue", side_effect=fetch), \
             mock.patch.object(adapter.native_v2, "structural_admission") as gate, \
             mock.patch.object(adapter, "patch_body", side_effect=patch) as patcher:
            gate.return_value = wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok")
            result = adapter.migrate(2552)
        self.assertEqual(1, patcher.call_count)
        self.assertEqual("PKG", result["package_id"])
        self.assertEqual("WG", result["work_goal_id"])
        self.assertEqual(0, result["legacy_executable_authority"])
        self.assertIn(wc.V2_MARKER, written["body"])
        self.assertNotIn(migration.V1_EXEC_MARKER, written["body"])
        self.assertNotIn(migration.V1_READY_MARKER, written["body"])
        self.assertNotIn(migration.V1_MACHINE_MARKER, written["body"])


if __name__ == "__main__":
    unittest.main()
