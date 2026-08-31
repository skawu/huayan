from __future__ import annotations

import json
import unittest

from agent_governance import migrate_legacy_v1 as migration
from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as owner


def legacy_body(*, package="PKG-ORIGINAL", work_goal="WG-ORIGINAL"):
    execution = {
        "huayan_execution": {
            "schema_version": 1, "kind": "execution-package",
            "package_id": package, "work_goal_id": work_goal, "state": "ready",
            "priority": "P1", "queue_order": 70,
            "executor_profile": "local-senior-dev", "route": "docs.formal",
            "ordered_children": [2487],
            "dependencies": {"issues": [1], "prs": []},
            "base_policy": "remote-main-at-claim", "owner_gate": "approved",
            "max_rounds": 1, "planned_exit": "completed",
        }
    }
    ready = {"schema_version": 1, "kind": "ready-publication", "ready_epoch": "old"}
    machine = {"schema_version": 1, "kind": "machine-state", "state": "claimed"}
    return (
        "Parent WBS: #2483\nProduct Stage: V1.1\nProduct Version: V1.1.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n\n"
        + migration.V1_READY_MARKER + "\n```json\n" + json.dumps(ready) + "\n```\n\n"
        + migration.V1_EXEC_MARKER + "\n```json\n" + json.dumps(execution) + "\n```\n\n"
        + migration.V1_MACHINE_MARKER + "\n```json\n" + json.dumps(machine) + "\n```\n"
    )


class LegacyMigrationTests(unittest.TestCase):
    def test_preserves_full_original_execution_identity_and_planning_facts(self):
        body = legacy_body()
        legacy = migration.parse_legacy_execution(body)
        prepared = migration.prepare_migration(
            body, issue=2487,
            expected_body_fingerprint=owner.body_fingerprint(body),
            dispatch_id="new-dispatch")
        value = migration.verify_migrated_body(prepared.new_body, prepared, legacy)
        self.assertEqual("PKG-ORIGINAL", value.package_id)
        self.assertEqual("WG-ORIGINAL", value.work_goal_id)
        self.assertEqual("new-dispatch", value.dispatch_id)
        self.assertEqual(1, value.max_rounds)
        self.assertEqual("completed", value.planned_exit)
        self.assertEqual("remote-main-at-claim", value.base_policy)
        self.assertEqual(wc.WORK_CONTROL_FIELDS, set(value.as_dict()))

    def test_removes_all_executable_v1_runtime_authority_in_one_final_body(self):
        body = legacy_body()
        prepared = migration.prepare_migration(
            body, issue=2487,
            expected_body_fingerprint=owner.body_fingerprint(body),
            dispatch_id="new-dispatch")
        self.assertNotIn(migration.V1_EXEC_MARKER, prepared.new_body)
        self.assertNotIn(migration.V1_READY_MARKER, prepared.new_body)
        self.assertNotIn(migration.V1_MACHINE_MARKER, prepared.new_body)
        self.assertEqual(1, prepared.new_body.count(wc.V2_MARKER))

    def test_stale_original_fingerprint_blocks_before_prepare(self):
        body = legacy_body()
        with self.assertRaises(migration.LegacyMigrationError):
            migration.prepare_migration(body, issue=2487,
                                        expected_body_fingerprint="0" * 64)

    def test_existing_v2_blocks_migration(self):
        body = legacy_body() + "\n" + wc.V2_MARKER
        with self.assertRaises(migration.LegacyMigrationError):
            migration.prepare_migration(
                body, issue=2487,
                expected_body_fingerprint=owner.body_fingerprint(body))

    def test_malformed_or_duplicate_v1_execution_blocks(self):
        body = legacy_body()
        with self.assertRaises(migration.LegacyMigrationError):
            migration.parse_legacy_execution(body + "\n" + migration.V1_EXEC_MARKER)

    def test_missing_work_goal_or_new_frozen_lifecycle_fact_never_invents_identity(self):
        bad = (
            "Parent WBS: #1\n" + migration.V1_EXEC_MARKER + "\n```json\n"
            + json.dumps({"huayan_execution": {
                "package_id": "PKG", "priority": "P1", "queue_order": 1,
                "executor_profile": "local-senior-dev", "route": "docs.formal",
                "dependencies": {"issues": [], "prs": []},
                "base_policy": "remote-main-at-claim", "owner_gate": "approved",
                "max_rounds": 1, "planned_exit": "completed"}})
            + "\n```\n")
        with self.assertRaises(migration.LegacyMigrationError):
            migration.parse_legacy_execution(bad)

        # `planned_exit` is the terminal JSON member in legacy_body(); remove the
        # actual key/value token (no trailing comma assumption) so this is a real
        # frozen-field-missing negative rather than a no-op string replacement.
        bad2 = legacy_body().replace('"planned_exit": "completed"',
                                     '"planned_exit_removed": "completed"', 1)
        self.assertNotIn('"planned_exit": "completed"', bad2)
        with self.assertRaises(migration.LegacyMigrationError):
            migration.parse_legacy_execution(bad2)


if __name__ == "__main__":
    unittest.main()
