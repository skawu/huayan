"""Focused tests for the Native-v2 remote-default-branch production bootstrap."""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import bootstrap_remote_main as brm


class AgentIdentityTests(unittest.TestCase):
    def test_explicit_agent_id_wins(self):
        with mock.patch.dict(os.environ, {brm.AGENT_ID_ENV: "env-agent"}, clear=False):
            self.assertEqual("cli-agent", brm.resolve_agent_id("cli-agent"))

    def test_env_agent_id_is_accepted(self):
        with mock.patch.dict(os.environ, {brm.AGENT_ID_ENV: "env-agent"}, clear=False):
            self.assertEqual("env-agent", brm.resolve_agent_id())

    def test_missing_agent_id_fails_closed(self):
        with mock.patch.dict(os.environ, {}, clear=True):
            with self.assertRaises(brm.BootstrapError):
                brm.resolve_agent_id()

    def test_whitespace_agent_id_fails_closed(self):
        with self.assertRaises(brm.BootstrapError):
            brm.resolve_agent_id("bad agent")


class NativeBootstrapTests(unittest.TestCase):
    def test_run_native_requires_complete_native_entry(self):
        with mock.patch.object(Path, "is_file", return_value=False):
            with self.assertRaises(brm.BootstrapError):
                brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                               profile=None, issue=None, no_claim=False)

    def test_no_claim_calls_native_v2_only_and_does_not_materialize_workspace(self):
        proc = mock.Mock(returncode=0, stdout=json.dumps({"ok": True, "dry_run": True}), stderr="")
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", return_value=proc) as run:
            rc = brm.run_native(
                Path("/tmp/control"), agent_id="agent-A", profile="local-senior-dev",
                issue=2552, no_claim=True)
        self.assertEqual(0, rc)
        self.assertEqual(1, run.call_count)
        joined = " ".join(str(v) for v in run.call_args.args[0])
        self.assertIn("native_v2.py", joined)
        self.assertIn("--no-claim", joined)
        self.assertNotIn("self_discovery_core.py", joined)
        self.assertNotIn("prepare_ready_v2.py", joined)

    def test_selected_execution_drives_closure_engine_in_same_invocation(self):
        native = {
            "ok": True,
            "selected": {
                "issue": 2552,
                "mode": "fresh",
                "canonical_branch": "chore/2552-task",
                "claim": {"start_sha": "a" * 40},
                "dispatch_id": "D-1",
                "work_goal_id": "WG-1",
                "package_id": "P-1",
                "route": "docs.formal",
                "validation_profile": "docs",
            },
        }
        workspace = {
            "ok": True,
            "code": "WORKSPACE-V2-READY",
            "workspace": {"path": "/tmp/huayan-task-2552", "branch": "chore/2552-task",
                          "head_sha": "a" * 40, "reused": False, "authority": False},
        }
        execution = {"ok": True, "code": "RESULT-V2-WAITING-REVIEW",
                     "blocked": False, "needs_decision": False,
                     "active_pr": 3000, "head_sha": "b" * 40}
        procs = [
            mock.Mock(returncode=0, stdout=json.dumps(native), stderr=""),
            mock.Mock(returncode=0, stdout=json.dumps(workspace), stderr=""),
            mock.Mock(returncode=0, stdout=json.dumps(execution), stderr=""),
        ]
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", side_effect=procs) as run, \
             mock.patch("builtins.print") as printer:
            rc = brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                                profile=None, issue=2552, no_claim=False)
        self.assertEqual(0, rc)
        self.assertEqual(3, run.call_count)
        ex_cmd = " ".join(str(v) for v in run.call_args_list[2].args[0])
        self.assertIn("native_v2_execute.py", ex_cmd)
        self.assertIn("--dispatch-id D-1", ex_cmd)
        self.assertIn("--workspace /tmp/huayan-task-2552", ex_cmd)
        rendered = "\n".join(str(c.args[0]) for c in printer.call_args_list if c.args)
        self.assertNotIn("NATIVE-V2-HANDOFF", rendered)
        self.assertIn("RESULT-V2-WAITING-REVIEW", rendered)
        source = Path(brm.__file__).read_text(encoding="utf-8")
        self.assertNotIn("NATIVE-V2-HANDOFF", source)

    def test_selected_execution_canonical_block_is_reported(self):
        native = {
            "ok": True,
            "selected": {
                "issue": 2552, "mode": "fresh",
                "canonical_branch": "chore/2552-task",
                "claim": {"start_sha": "a" * 40},
                "dispatch_id": "D-1", "work_goal_id": "WG-1",
                "package_id": "P-1", "route": "docs.formal",
                "validation_profile": "docs",
            },
        }
        workspace = {
            "ok": True, "code": "WORKSPACE-V2-READY",
            "workspace": {"path": "/tmp/huayan-task-2552",
                          "branch": "chore/2552-task", "head_sha": "a" * 40,
                          "reused": False, "authority": False},
        }
        execution = {"ok": True, "code": "EXECUTE-IMPLEMENTATION-PENDING",
                     "blocked": True, "needs_decision": True,
                     "reason": "no deliverable implementation delta"}
        procs = [
            mock.Mock(returncode=0, stdout=json.dumps(native), stderr=""),
            mock.Mock(returncode=0, stdout=json.dumps(workspace), stderr=""),
            mock.Mock(returncode=3, stdout=json.dumps(execution), stderr=""),
        ]
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", side_effect=procs), \
             mock.patch("builtins.print"):
            rc = brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                                profile=None, issue=2552, no_claim=False)
        self.assertEqual(0, rc)

    def test_launcher_source_has_no_v1_production_calls(self):
        source = Path(brm.__file__).read_text(encoding="utf-8")
        self.assertNotIn("CONTROL_ISSUE", source)
        self.assertNotIn("prepare_ready_v2.py", source)
        self.assertNotIn('str(control_root / "tools/ai-governance/self_discovery_core.py")', source)
        self.assertIn("native_v2.py", source)
        self.assertIn("native_v2_workspace.py", source)
        self.assertIn("remote_default_branch", source)

    def test_remote_default_branch_is_resolved_from_origin_head(self):
        proc = mock.Mock(
            returncode=0,
            stdout="ref: refs/heads/main\tHEAD\naaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\tHEAD\n",
            stderr="",
        )
        with mock.patch.object(brm, "_run", return_value=proc):
            self.assertEqual("main", brm.remote_default_branch(Path("/repo")))

    def test_remote_default_branch_ambiguity_fails_closed(self):
        proc = mock.Mock(
            returncode=0,
            stdout="ref: refs/heads/main\tHEAD\nref: refs/heads/release\tHEAD\n",
            stderr="",
        )
        with mock.patch.object(brm, "_run", return_value=proc):
            with self.assertRaises(brm.BootstrapError):
                brm.remote_default_branch(Path("/repo"))

    def test_remote_default_branch_movement_fails_closed(self):
        root = Path("/repo")
        completed = mock.Mock(returncode=0, stdout="", stderr="")
        with mock.patch.object(brm, "_run", return_value=completed), \
             mock.patch.object(brm, "remote_default_branch", side_effect=["main", "main"]), \
             mock.patch.object(brm, "remote_main_sha", return_value="b" * 40):
            with self.assertRaises(brm.BootstrapError):
                brm.fetch_remote_main(root, "main", "a" * 40)

    def test_remote_profile_default_branch_must_match_origin_head(self):
        data = {
            "governance_policies": {
                "native_v2_control_plane": {"default_branch": "main"},
                "git_policy": {"default_base": "main"},
            }
        }
        fake = mock.mock_open(read_data=json.dumps(data))
        with mock.patch.object(Path, "read_text", fake):
            brm.verify_remote_profile_default_branch(Path("/tmp/control"), "main")
        fake_bad = mock.mock_open(read_data=json.dumps(data))
        with mock.patch.object(Path, "read_text", fake_bad):
            with self.assertRaises(brm.BootstrapError):
                brm.verify_remote_profile_default_branch(Path("/tmp/control"), "release")


if __name__ == "__main__":
    unittest.main()
