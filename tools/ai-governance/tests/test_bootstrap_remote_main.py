"""Focused tests for the Native-v2 remote-main production bootstrap."""
from __future__ import annotations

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
    def test_run_native_requires_native_entry(self):
        with mock.patch.object(Path, "is_file", return_value=False):
            with self.assertRaises(brm.BootstrapError):
                brm.run_native(Path("/tmp/control"), agent_id="agent-A",
                               profile=None, issue=None, no_claim=False)

    def test_run_native_calls_native_v2_only(self):
        proc = mock.Mock(returncode=0)
        with mock.patch.object(Path, "is_file", return_value=True), \
             mock.patch.object(brm, "_run", return_value=proc) as run:
            rc = brm.run_native(
                Path("/tmp/control"), agent_id="agent-A", profile="local-senior-dev",
                issue=2552, no_claim=True)
        self.assertEqual(0, rc)
        cmd = run.call_args.args[0]
        joined = " ".join(str(v) for v in cmd)
        self.assertIn("native_v2.py", joined)
        self.assertIn("--agent-id agent-A", joined)
        self.assertIn("--profile local-senior-dev", joined)
        self.assertIn("--issue 2552", joined)
        self.assertIn("--no-claim", joined)
        self.assertNotIn("self_discovery_core.py", joined)
        self.assertNotIn("prepare_ready_v2.py", joined)

    def test_launcher_source_has_no_v1_production_calls(self):
        source = Path(brm.__file__).read_text(encoding="utf-8")
        self.assertNotIn("CONTROL_ISSUE", source)
        self.assertNotIn("prepare_ready_v2.py", source)
        self.assertNotIn('str(control_root / "tools/ai-governance/self_discovery_core.py")', source)
        self.assertIn("native_v2.py", source)

    def test_remote_main_movement_fails_closed(self):
        root = Path("/repo")
        completed = mock.Mock(returncode=0, stdout="", stderr="")
        with mock.patch.object(brm, "_run", return_value=completed), \
             mock.patch.object(brm, "remote_main_sha", side_effect=["b" * 40]):
            with self.assertRaises(brm.BootstrapError):
                brm.fetch_remote_main(root, "a" * 40)


if __name__ == "__main__":
    unittest.main()
