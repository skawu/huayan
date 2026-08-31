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

    def test_selected_execution_publishes_developer_execution_context(self):
        """S2-B1: post-materialization publishes a dispatch-bound continuation
        context (must_continue=true) instead of invoking the closure engine on
        an empty workspace."""
        native = {
            "ok": True,
            "selected": {
                "issue": 2552,
                "mode": "fresh",
                "canonical_branch": "chore/2552-task",
                "claim": {"start_sha": "a" * 40, "claim_id": "CLAIM-1"},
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
        procs = [
            mock.Mock(returncode=0, stdout=json.dumps(native), stderr=""),
            mock.Mock(returncode=0, stdout=json.dumps(workspace), stderr=""),
        ]
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", side_effect=procs) as run, \
             mock.patch("builtins.print") as printer:
            rc = brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                                profile=None, issue=2552, no_claim=False)
        self.assertEqual(0, rc)
        # exactly two subprocesses: resolver + workspace; NO engine call
        self.assertEqual(2, run.call_count)
        rendered = "\n".join(str(c.args[0]) for c in printer.call_args_list if c.args)
        self.assertIn("DEVELOPER-EXECUTION-CONTEXT", rendered)
        self.assertIn('"must_continue": true', rendered)
        self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", rendered)
        self.assertNotIn("NATIVE-V2-HANDOFF", rendered)
        # the context is dispatch-bound and carries the continuation command
        self.assertIn('"claim_id": "CLAIM-1"', rendered)
        self.assertIn("native_v2_continuation.py", rendered)
        self.assertIn("--dispatch-id D-1", rendered)
        self.assertIn("--claim-id CLAIM-1", rendered)
        source = Path(brm.__file__).read_text(encoding="utf-8")
        self.assertNotIn("NATIVE-V2-HANDOFF", source)
        self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", source)

    def test_selected_execution_context_is_exact_and_dispatch_bound(self):
        native = {
            "ok": True,
            "selected": {
                "issue": 2562, "mode": "resume",
                "canonical_branch": "chore/2562-task",
                "claim": {"start_sha": "b" * 40, "claim_id": "CLAIM-9"},
                "dispatch_id": "DISP-9",
                "work_goal_id": "WG-9",
                "package_id": "PKG-9",
                "route": "docs.formal",
                "validation_profile": "",
            },
        }
        workspace = {
            "ok": True, "code": "WORKSPACE-V2-READY",
            "workspace": {"path": "/tmp/ws-2562", "branch": "chore/2562-task",
                          "head_sha": "b" * 40, "reused": True,
                          "authority": False},
        }
        procs = [
            mock.Mock(returncode=0, stdout=json.dumps(native), stderr=""),
            mock.Mock(returncode=0, stdout=json.dumps(workspace), stderr=""),
        ]
        printed = {}
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", side_effect=procs), \
             mock.patch("builtins.print",
                        side_effect=lambda *a, **k: printed.update(
                            raw=str(a[0]) if a else "")):
            rc = brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                                profile=None, issue=2562, no_claim=False)
        self.assertEqual(0, rc)
        payload = json.loads(printed["raw"])
        context = payload["developer_execution_context"]
        self.assertEqual("DEVELOPER-EXECUTION-CONTEXT", context["code"])
        self.assertTrue(context["must_continue"])
        self.assertFalse(context["terminal"])
        self.assertEqual("DISP-9", context["dispatch_id"])
        self.assertEqual("CLAIM-9", context["claim_id"])
        self.assertEqual(2562, context["issue"])
        self.assertEqual("/tmp/ws-2562", context["workspace"])
        self.assertEqual("b" * 40, context["start_sha"])
        self.assertEqual("agent-A", context["agent_id"])
        self.assertIn("implement", context["next"])
        cmd = context["continuation_command"]
        for needle in ("native_v2_continuation.py", "--dispatch-id DISP-9",
                       "--claim-id CLAIM-9", "--issue 2562",
                       "--start-sha " + "b" * 40):
            self.assertIn(needle, cmd)
        self.assertTrue(payload["must_continue"])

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
