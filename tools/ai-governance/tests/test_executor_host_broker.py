from __future__ import annotations

import tempfile
import unittest
from pathlib import Path

import owner_dispatcher as od
import executor_host_broker as broker
from agent_governance import workspace_ownership as ownership


WRITER = "exec-test-writer"
WORKSPACE = "ws-test-workspace"
RUNTIME = "1" * 32
LEASE = "2" * 32
REPO = "skawu/huayan"


def _packet() -> dict:
    return {
        "schema": "huayan-local-execution-packet/v1",
        "packet_id": "test-packet",
        "issue": 2776,
        "pr": 2999,
        "repository": REPO,
        "work_goal_id": "TEST-GOAL",
        "package_id": "TEST-PACKAGE",
        "dispatch_id": "3" * 32,
        "round": 1,
        "writer_id": WRITER,
        "workspace_id": WORKSPACE,
        "lease_id": LEASE,
        "branch": "feature/test",
        "expected_remote_head": "4" * 40,
        "accepted_control_plane_commit": "5" * 40,
        "temporary_helper_budget": 0,
        "forbidden_generated_helpers": True,
        "allow_commit": True,
        "allow_push": True,
        "stop_after_push": True,
        "assignment_generation": 7,
        "allowed_maintained_tools": ["tools/ai-governance/maintained.py"],
        "allowed_files": ["tools/ai-governance/**"],
    }


def _reader(packet: dict):
    row = {"number": packet["pr"], "body": od.render_packet(packet)}

    def read(command: list[str], context: str):
        del context
        assert command[0] == "api"
        return [row]

    return read


class ExecutorHostBrokerContextTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name).resolve()
        (self.root / ".git").mkdir()
        ownership.acquire_ownership(
            self.root,
            writer_id=WRITER,
            workspace_id=WORKSPACE,
            runtime_instance_id=RUNTIME,
            lease_id=LEASE,
        )
        self.context = broker.HostContext(
            repository_root=self.root,
            repository=REPO,
            writer_id=WRITER,
            workspace_id=WORKSPACE,
            runtime_instance_id=RUNTIME,
            lease_id=LEASE,
        )

    def tearDown(self):
        self.tmp.cleanup()

    def test_context_fresh_reads_exact_assignment_under_live_ownership(self):
        result = broker.resolve_context(self.context, gh_json=_reader(_packet()))
        self.assertEqual("test-packet", result["packet_id"])
        self.assertEqual(7, result["assignment_generation"])
        self.assertEqual(RUNTIME, result["runtime_instance_id"])
        self.assertEqual(["tools/ai-governance/**"], result["allowed_files"])

    def test_foreign_runtime_is_refused_before_assignment_read(self):
        calls = []

        def should_not_run(command, context):
            calls.append((command, context))
            return []

        foreign = broker.HostContext(
            repository_root=self.root,
            repository=REPO,
            writer_id=WRITER,
            workspace_id=WORKSPACE,
            runtime_instance_id="9" * 32,
            lease_id=LEASE,
        )
        with self.assertRaises(broker.BrokerError) as caught:
            broker.resolve_context(foreign, gh_json=should_not_run)
        self.assertEqual(broker.ADS_HOST_OWNERSHIP_REFUSED, caught.exception.code)
        self.assertEqual([], calls)

    def test_same_writer_workspace_but_foreign_lease_is_refused(self):
        foreign = broker.HostContext(
            repository_root=self.root,
            repository=REPO,
            writer_id=WRITER,
            workspace_id=WORKSPACE,
            runtime_instance_id=RUNTIME,
            lease_id="8" * 32,
        )
        with self.assertRaises(broker.BrokerError) as caught:
            broker.resolve_context(foreign, gh_json=_reader(_packet()))
        self.assertEqual(broker.ADS_HOST_OWNERSHIP_REFUSED, caught.exception.code)

    def test_unimplemented_mutation_operations_are_fail_closed(self):
        for operation in ("edit", "run", "terminal"):
            with self.subTest(operation=operation):
                with self.assertRaises(broker.BrokerError) as caught:
                    broker.dispatch(operation, {}, context=self.context)
                self.assertEqual(
                    broker.ADS_BROKER_OPERATION_NOT_AVAILABLE,
                    caught.exception.code,
                )


if __name__ == "__main__":
    unittest.main()
