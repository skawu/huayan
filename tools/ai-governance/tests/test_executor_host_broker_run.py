from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import executor_host_broker as broker
import owner_dispatcher as od
from agent_governance import workspace_ownership as ownership

WRITER = "exec-run-writer"
WORKSPACE = "ws-run-workspace"
RUNTIME = "6" * 32
LEASE = "7" * 32
REPO = "skawu/huayan"


def packet(**overrides):
    value = {
        "schema": "huayan-local-execution-packet/v1",
        "packet_id": "run-packet",
        "issue": 2776,
        "pr": 2998,
        "repository": REPO,
        "work_goal_id": "RUN-GOAL",
        "package_id": "RUN-PACKAGE",
        "dispatch_id": "8" * 32,
        "round": 1,
        "writer_id": WRITER,
        "workspace_id": WORKSPACE,
        "lease_id": LEASE,
        "branch": "feature/test",
        "expected_remote_head": "9" * 40,
        "accepted_control_plane_commit": "a" * 40,
        "temporary_helper_budget": 0,
        "allow_commit": True,
        "allow_push": True,
        "stop_after_push": True,
        "assignment_generation": 3,
        "allowed_files": ["src/**"],
        "allowed_maintained_tools": ["tools/ai-governance/maintained.py"],
        "wall_deadline_seconds": 30,
    }
    value.update(overrides)
    return value


def reader(value):
    row = {"number": value["pr"], "body": od.render_packet(value)}
    calls = []

    def read(command, context):
        del context
        calls.append(command)
        return [row]

    read.calls = calls
    return read


def sequence_reader(*values):
    rows = [
        {"number": value["pr"], "body": od.render_packet(value)}
        for value in values
    ]
    calls = []

    def read(command, context):
        del context
        calls.append(command)
        index = min(len(calls) - 1, len(rows) - 1)
        return [rows[index]]

    read.calls = calls
    return read


class FakeResult:
    def __init__(self, rc=0, stdout="", tail="evidence"):
        self.rc = rc
        self.stdout = stdout
        self.stderr = ""
        self.output_tail = tail
        self.classification = "PASS" if rc == 0 else "FAIL"
        self.elapsed = 0.01
        self.timed_out = False
        self.stalled = False


class ExecutorHostRunTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name).resolve()
        (self.root / ".git").mkdir()
        (self.root / "src").mkdir()
        (self.root / "src" / "x.cpp").write_text("x", encoding="utf-8")
        ownership.acquire_ownership(
            self.root, writer_id=WRITER, workspace_id=WORKSPACE,
            runtime_instance_id=RUNTIME, lease_id=LEASE)
        self.context = broker.HostContext(
            self.root, REPO, WRITER, WORKSPACE, RUNTIME, LEASE)

    def tearDown(self):
        self.tmp.cleanup()

    def payload(self, argv):
        return {"argv_json": json.dumps(argv)}

    def test_shell_string_is_not_an_argv_array(self):
        with self.assertRaises(broker.BrokerError) as caught:
            broker.run_action(
                self.context, {"argv_json": '"git status"'},
                gh_json=reader(packet()))
        self.assertEqual(broker.ADS_RUN_INVALID, caught.exception.code)

    def test_read_action_uses_classifier_runner_and_never_terminalizes(self):
        executed = []

        def execute(argv, command_class, **kwargs):
            executed.append((list(argv), command_class, kwargs))
            return FakeResult(stdout="clean")

        with mock.patch.object(broker.lea, "execute_command", side_effect=execute):
            result = broker.run_action(
                self.context, self.payload(["git", "status", "--short"]),
                gh_json=reader(packet()))
        self.assertEqual("ADS_RUN0", result["code"])
        self.assertFalse(result["terminal"])
        self.assertEqual(broker.lea.CLASS_VCS_READ, result["class"])
        self.assertEqual(self.root, executed[0][2]["repo"])
        self.assertIsNotNone(ownership.read_ownership(self.root))

    def test_accepted_governance_git_show_is_read_only_and_not_allowed_files_scoped(self):
        accepted = "a" * 40
        argv = ["git", "show", f"{accepted}:.agents/registry.json"]
        executed = []

        def execute(actual, command_class, **kwargs):
            executed.append((list(actual), command_class, kwargs))
            return FakeResult(stdout='{"schema":"accepted"}')

        with mock.patch.object(broker.lea, "execute_command", side_effect=execute):
            result = broker.run_action(
                self.context,
                self.payload(argv),
                gh_json=reader(packet(accepted_control_plane_commit=accepted)),
            )
        self.assertEqual("ADS_RUN0", result["code"])
        self.assertEqual(broker.lea.CLASS_VCS_READ, result["class"])
        self.assertFalse(result["terminal"])
        self.assertEqual(argv, executed[0][0])
        self.assertEqual(self.root, executed[0][2]["repo"])

    def test_governance_git_show_rejects_non_current_revisions_before_child(self):
        accepted = "a" * 40
        foreign = "b" * 40
        denied = (
            ["git", "show", "HEAD:.agents/registry.json"],
            ["git", "show", f"{foreign}:.agents/registry.json"],
            ["git", "show", ":.agents/registry.json"],
            ["git", "show", "HEAD", "--", ".agents/registry.json"],
            ["git", "show", "HEAD", "--", ":(glob).agents/**"],
            ["git", "show", f"{accepted}:./.agents/registry.json"],
            ["git", "show", f"{accepted}:AGENTS.md", f"{accepted}:.agents/registry.json"],
        )
        for argv in denied:
            with self.subTest(argv=argv), \
                 mock.patch.object(broker.lea, "execute_command") as execute:
                with self.assertRaises(broker.BrokerError) as caught:
                    broker.run_action(
                        self.context,
                        self.payload(argv),
                        gh_json=reader(packet(accepted_control_plane_commit=accepted)),
                    )
                self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)
                execute.assert_not_called()

    def test_root_agents_governance_read_requires_exact_current_accepted_commit(self):
        accepted = "a" * 40
        argv = ["git", "show", f"{accepted}:AGENTS.md"]
        with mock.patch.object(
            broker.lea, "execute_command", return_value=FakeResult(stdout="# accepted")
        ) as execute:
            result = broker.run_action(
                self.context,
                self.payload(argv),
                gh_json=reader(packet(accepted_control_plane_commit=accepted)),
            )
        self.assertEqual("ADS_RUN0", result["code"])
        execute.assert_called_once()

    def test_non_governance_git_show_remains_usable(self):
        argv = ["git", "show", "HEAD:src/x.cpp"]
        with mock.patch.object(
            broker.lea, "execute_command", return_value=FakeResult(stdout="x")
        ) as execute:
            result = broker.run_action(
                self.context, self.payload(argv), gh_json=reader(packet()))
        self.assertEqual("ADS_RUN0", result["code"])
        self.assertEqual(broker.lea.CLASS_VCS_READ, result["class"])
        execute.assert_called_once()

    def test_raw_gh_is_denied_even_when_legacy_classifier_calls_it_read(self):
        with self.assertRaises(broker.BrokerError) as caught:
            broker.run_action(
                self.context,
                self.payload(["gh", "issue", "view", "2776"]),
                gh_json=reader(packet()))
        self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)

    def test_git_fetch_and_mutating_config_are_denied(self):
        for argv in (["git", "fetch", "origin"],
                     ["git", "config", "user.name", "x"]):
            with self.subTest(argv=argv):
                with self.assertRaises(broker.BrokerError) as caught:
                    broker.run_action(self.context, self.payload(argv),
                                      gh_json=reader(packet()))
                self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)

    def test_formatter_in_place_modes_are_denied(self):
        for argv in (["black", "src/x.cpp"],
                     ["ruff", "check", "--fix", "src"],
                     ["clang-format", "-i", "src/x.cpp"],
                     ["cmake", "-E", "remove", "src/x.cpp"]):
            with self.subTest(argv=argv):
                with self.assertRaises(broker.BrokerError) as caught:
                    broker.run_action(self.context, self.payload(argv),
                                      gh_json=reader(packet()))
                self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)

    def test_external_path_argument_is_denied_before_child(self):
        with self.assertRaises(broker.BrokerError) as caught:
            broker.run_action(
                self.context,
                self.payload(["pytest", "../../outside"]),
                gh_json=reader(packet()))
        self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)

    def test_same_generation_scope_drift_blocks_vcs_write_before_any_child(self):
        initial = packet()
        drifted = packet(allowed_files=["different/**"])
        assignment_reader = sequence_reader(initial, drifted)
        with mock.patch.object(broker.lea, "execute_command") as execute:
            with self.assertRaises(broker.BrokerError) as caught:
                broker.run_action(
                    self.context,
                    self.payload(["git", "add", "src/x.cpp"]),
                    gh_json=assignment_reader,
                )
        self.assertEqual(broker.ADS_ASSIGNMENT_UNAVAILABLE, caught.exception.code)
        self.assertEqual(2, len(assignment_reader.calls))
        execute.assert_not_called()

    def test_git_add_outside_allowed_files_never_reaches_git_add_child(self):
        executed = []

        def execute(argv, command_class, **kwargs):
            executed.append(tuple(argv))
            # The only permitted pre-denial child is the read-only branch guard.
            if tuple(argv) == ("git", "symbolic-ref", "--quiet", "--short", "HEAD"):
                return FakeResult(stdout="feature/test")
            raise AssertionError(f"unexpected child before scope refusal: {argv}")

        with mock.patch.object(broker.lea, "execute_command", side_effect=execute):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.run_action(
                    self.context,
                    self.payload(["git", "add", "README.md"]),
                    gh_json=reader(packet()))
        self.assertEqual(broker.ADS_RUN_DENIED, caught.exception.code)
        self.assertNotIn(("git", "add", "README.md"), executed)

    def test_push_success_does_not_create_terminal_or_release_host(self):
        expected = "9" * 40
        outputs = {
            ("git", "symbolic-ref", "--quiet", "--short", "HEAD"): "feature/test",
            ("git", "ls-remote", "origin", "refs/heads/feature/test"): expected + "\trefs/heads/feature/test",
            ("git", "merge-base", "--is-ancestor", expected, "HEAD"): "",
            ("git", "push", "origin", "HEAD:refs/heads/feature/test", "--no-verify"): "pushed",
        }

        def execute(argv, command_class, **kwargs):
            key = tuple(argv)
            self.assertIn(key, outputs)
            return FakeResult(stdout=outputs[key])

        with mock.patch.object(broker.lea, "execute_command", side_effect=execute):
            result = broker.run_action(
                self.context,
                self.payload(["git", "push", "origin",
                              "HEAD:refs/heads/feature/test"]),
                gh_json=reader(packet()))
        self.assertEqual("ADS_RUN0", result["code"])
        self.assertFalse(result["terminal"])
        self.assertIsNotNone(ownership.read_ownership(self.root))


if __name__ == "__main__":
    unittest.main()
