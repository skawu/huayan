from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from unittest import mock

import owner_dispatcher as od
import executor_host_broker as broker
from agent_governance import workspace_ownership as ownership


WRITER = "exec-test-writer"
WORKSPACE = "ws-test-workspace"
RUNTIME = "1" * 32
LEASE = "2" * 32
REPO = "skawu/huayan"


def _packet(**overrides) -> dict:
    packet = {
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
    packet.update(overrides)
    return packet


def _reader(packet: dict, *, hook=None):
    row = {"number": packet["pr"], "body": od.render_packet(packet)}
    calls = []

    def read(command: list[str], context: str):
        del context
        calls.append(list(command))
        if hook is not None:
            hook(len(calls))
        assert command[0] == "api"
        return [row]

    read.calls = calls
    return read


def _sequence_reader(*packets: dict):
    rows = [
        {"number": packet["pr"], "body": od.render_packet(packet)}
        for packet in packets
    ]
    calls = []

    def read(command: list[str], context: str):
        del context
        calls.append(list(command))
        assert command[0] == "api"
        index = min(len(calls) - 1, len(rows) - 1)
        return [rows[index]]

    read.calls = calls
    return read


class ExecutorHostBrokerTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name).resolve()
        (self.root / ".git").mkdir()
        (self.root / "tools" / "ai-governance").mkdir(parents=True)
        self.target = self.root / "tools" / "ai-governance" / "sample.txt"
        self.target.write_bytes(b"alpha beta gamma\n")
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

    def test_assignment_signature_binds_unknown_forward_packet_semantics(self):
        first = od.ExecutorAssignment(
            packet=_packet(future_policy={"mode": "a"}),
            carrier=2999,
            source="test:first",
            assignment_generation=7,
        )
        drifted = od.ExecutorAssignment(
            packet=_packet(future_policy={"mode": "b"}),
            carrier=2999,
            source="test:drifted",
            assignment_generation=7,
        )
        self.assertNotEqual(
            broker._core._assignment_signature(first),
            broker._core._assignment_signature(drifted),
        )

    def test_exact_edit_requires_two_fresh_assignment_proofs_and_readback(self):
        reader = _reader(_packet())
        with mock.patch.object(broker.lea, "tracked_file", return_value=True):
            result = broker.edit_exact(
                self.context,
                {"path": "tools/ai-governance/sample.txt",
                 "old_text": "beta", "new_text": "BETA"},
                gh_json=reader,
            )
        self.assertEqual("ADS_EDIT0", result["code"])
        self.assertEqual(b"alpha BETA gamma\n", self.target.read_bytes())
        self.assertEqual(2, len(reader.calls))
        self.assertNotEqual(result["before_sha256"], result["after_sha256"])

    def test_same_generation_allowed_files_drift_is_zero_mutation(self):
        before = self.target.read_bytes()
        initial = _packet()
        drifted = _packet(allowed_files=["different/**"])
        reader = _sequence_reader(initial, drifted)
        with mock.patch.object(broker.lea, "tracked_file", return_value=True):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.edit_exact(
                    self.context,
                    {"path": "tools/ai-governance/sample.txt",
                     "old_text": "beta", "new_text": "BETA"},
                    gh_json=reader,
                )
        self.assertEqual(broker.ADS_ASSIGNMENT_UNAVAILABLE, caught.exception.code)
        self.assertEqual(before, self.target.read_bytes())
        self.assertEqual(2, len(reader.calls))

    def test_edit_outside_allowed_files_is_zero_mutation(self):
        outside = self.root / "outside.txt"
        outside.write_text("alpha", encoding="utf-8")
        before = outside.read_bytes()
        reader = _reader(_packet())
        with mock.patch.object(broker.lea, "tracked_file", return_value=True):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.edit_exact(
                    self.context,
                    {"path": "outside.txt", "old_text": "alpha", "new_text": "x"},
                    gh_json=reader,
                )
        self.assertEqual(broker.ADS_EDIT_SCOPE_REFUSED, caught.exception.code)
        self.assertEqual(before, outside.read_bytes())

    def test_edit_rejects_traversal_before_mutation(self):
        with self.assertRaises(broker.BrokerError) as caught:
            broker.edit_exact(
                self.context,
                {"path": "../escape.txt", "old_text": "x", "new_text": "y"},
                gh_json=_reader(_packet()),
            )
        self.assertEqual(broker.ADS_EDIT_INVALID, caught.exception.code)

    def test_edit_requires_exactly_one_old_text_match(self):
        self.target.write_bytes(b"beta beta\n")
        before = self.target.read_bytes()
        with mock.patch.object(broker.lea, "tracked_file", return_value=True):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.edit_exact(
                    self.context,
                    {"path": "tools/ai-governance/sample.txt",
                     "old_text": "beta", "new_text": "BETA"},
                    gh_json=_reader(_packet()),
                )
        self.assertEqual(broker.ADS_EDIT_MATCH_REFUSED, caught.exception.code)
        self.assertEqual(before, self.target.read_bytes())

    def test_loss_of_ownership_during_second_fresh_read_is_zero_mutation(self):
        before = self.target.read_bytes()

        def hook(call_number):
            if call_number == 2:
                ownership.release_ownership(
                    self.root,
                    writer_id=WRITER,
                    workspace_id=WORKSPACE,
                    runtime_instance_id=RUNTIME,
                    lease_id=LEASE,
                )

        reader = _reader(_packet(), hook=hook)
        with mock.patch.object(broker.lea, "tracked_file", return_value=True):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.edit_exact(
                    self.context,
                    {"path": "tools/ai-governance/sample.txt",
                     "old_text": "beta", "new_text": "BETA"},
                    gh_json=reader,
                )
        self.assertEqual(broker.ADS_HOST_OWNERSHIP_REFUSED, caught.exception.code)
        self.assertEqual(before, self.target.read_bytes())

    def test_core_terminal_remains_fail_closed_behind_public_semantic_facade(self):
        with self.assertRaises(broker.BrokerError) as caught:
            broker._core.dispatch("terminal", {}, context=self.context)
        self.assertEqual(
            broker.ADS_BROKER_OPERATION_NOT_AVAILABLE,
            caught.exception.code,
        )


if __name__ == "__main__":
    unittest.main()
