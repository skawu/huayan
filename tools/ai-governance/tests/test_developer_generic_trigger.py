"""Regression tests for the HR-DEV-01 generic Self-discovery entry (#2703)."""
from __future__ import annotations

import os
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import self_discovery as sd
import self_discovery_core as core


class DeveloperGenericTriggerTest(unittest.TestCase):

    def assertModeBoth(self, request, expected, **kwargs):
        """Canonical core and stable entry must classify the same request identically."""
        self.assertEqual(core.detect_mode(request, **kwargs), expected)
        self.assertEqual(sd.detect_mode(request, **kwargs), expected)
        self.assertIs(sd.detect_mode, core.detect_mode)

    def test_project_senior_developer_current_work_enters_self_discovery(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_hr_dev_01_current_work_enters_self_discovery(self):
        self.assertModeBoth(
            "作为 HR-DEV-01，执行当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_whitespace_variation_is_supported(self):
        self.assertModeBoth(
            "作为 项目高级开发工程师，\n执行 当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_existing_ready_trigger_remains_supported(self):
        self.assertModeBoth(
            "执行当前 Ready 工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_explicit_issue_pointer_keeps_explicit_mode(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作 #33",
            sd.MODE_EXPLICIT,
            has_issue_pointer=True,
        )

    def test_owner_new_requirement_keeps_intake_only_precedence(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作",
            sd.MODE_INTAKE_ONLY,
            has_owner_new_requirement=True,
        )

    def test_owner_generic_prompt_is_not_absorbed(self):
        self.assertModeBoth(
            "作为产品负责人，执行当前工作",
            sd.MODE_EXPLICIT,
        )

    # ── #2770 packet-004: bounded routing of the generic trigger ────────

    _IDENTITY = ("--writer-id", "HR-DEV-01-R2-A",
                 "--workspace-id", "r2-clean-lineage-16f02978",
                 "--lease-id", "5" * 32)

    def route(self, argv, *, env=None):
        import local_execution_adapter as lea
        import local_execution_bootstrap as bootstrap

        calls = []

        def fake_bootstrap(forward=None, **kwargs):
            calls.append(("bootstrap", [str(a) for a in (forward or ())]))
            return 17

        def fake_adapter(forward=None, **kwargs):
            calls.append(("adapter", [str(a) for a in (forward or ())]))
            return 19

        names = (bootstrap.WRITER_ID_ENV_VAR, bootstrap.WORKSPACE_ID_ENV_VAR,
                 bootstrap.LEASE_ID_ENV_VAR, bootstrap.PACKET_ENV_VAR)
        saved = {name: os.environ.get(name) for name in names}

        def restore():
            for name, value in saved.items():
                if value is None:
                    os.environ.pop(name, None)
                else:
                    os.environ[name] = value

        self.addCleanup(restore)
        for name in names:
            os.environ.pop(name, None)
        for name, value in (env or {}).items():
            os.environ[name] = value
        with mock.patch.object(bootstrap, "run_accepted_local_execution_adapter",
                               side_effect=fake_bootstrap), \
                mock.patch.object(lea, "run_local_execution_adapter",
                                  side_effect=fake_adapter):
            rc = sd._run_bounded_local_execution(list(argv))
        return rc, calls

    def test_identity_only_trigger_routes_to_cross_version_bootstrap(self):
        rc, calls = self.route(self._IDENTITY)
        self.assertEqual(17, rc)
        self.assertEqual(1, len(calls))
        self.assertEqual("bootstrap", calls[0][0])
        self.assertEqual(list(self._IDENTITY), calls[0][1])

    def test_environment_identity_routes_to_cross_version_bootstrap(self):
        import local_execution_bootstrap as bootstrap
        rc, calls = self.route([], env={
            bootstrap.WRITER_ID_ENV_VAR: "env-writer",
            bootstrap.WORKSPACE_ID_ENV_VAR: "env-workspace",
            bootstrap.LEASE_ID_ENV_VAR: "e" * 32,
        })
        self.assertEqual(17, rc)
        self.assertEqual(["bootstrap"], [name for name, _ in calls])

    def test_no_identity_and_no_packet_keeps_in_worktree_fail_closed_path(self):
        # #2776: the physical workspace may legitimately carry an
        # Owner-provisioned executor-identity receipt (#2770 packet-007), which
        # the generic entry then recovers.  This negative case is about "no
        # identity at all", so it pins that precondition instead of depending on
        # the ambient workspace state.
        with mock.patch.object(sd, "_recovered_identity_argv", return_value=[]):
            rc, calls = self.route([])
        self.assertEqual(19, rc)
        self.assertEqual(["adapter"], [name for name, _ in calls])

    def test_partial_identity_is_not_an_assignment_intent(self):
        rc, calls = self.route(["--writer-id", "HR-DEV-01-R2-A"])
        self.assertEqual(19, rc)
        self.assertEqual(["adapter"], [name for name, _ in calls])

    def test_stable_identity_without_lease_is_an_assignment_intent(self):
        # #2770 packet-005: the Owner-rotated lease is read from the CURRENT
        # carrier packet, so discovery needs only the stable writer+workspace
        # and must never wait for an out-of-band lease relay.
        rc, calls = self.route([
            "--writer-id", "HR-DEV-01-R2-A",
            "--workspace-id", "r2-clean-lineage-16f02978",
        ])
        self.assertEqual(17, rc)
        self.assertEqual(["bootstrap"], [name for name, _ in calls])

    def test_stable_identity_env_without_lease_is_an_assignment_intent(self):
        import local_execution_bootstrap as bootstrap
        rc, calls = self.route([], env={
            bootstrap.WRITER_ID_ENV_VAR: "env-writer",
            bootstrap.WORKSPACE_ID_ENV_VAR: "env-workspace",
        })
        self.assertEqual(17, rc)
        self.assertEqual(["bootstrap"], [name for name, _ in calls])

    def test_explicit_packet_file_keeps_the_accepted_r1_route(self):
        rc, calls = self.route(["--packet-file", "packet.md"])
        self.assertEqual(17, rc)
        self.assertEqual(["bootstrap"], [name for name, _ in calls])

    def test_identity_only_trigger_relays_no_task_or_packet_pointer(self):
        # #2928 §7/§8: the generic entry carries only the stable executor identity
        # and lets the accepted bootstrap/adapter resolve and materialize the
        # exact assignment; no Issue/PR/packet/checkout pointer is relayed.
        rc, calls = self.route(self._IDENTITY)
        self.assertEqual(17, rc)
        forwarded = calls[0][1]
        self.assertEqual(list(self._IDENTITY), forwarded)
        self.assertNotIn("--packet-file", forwarded)
        self.assertNotIn("--issue", forwarded)
        self.assertNotIn("--pr", forwarded)
        # no Issue/PR/comment-style pointer is relayed (the Owner-rotated lease
        # id is a bounded identity fact, not a task pointer)
        self.assertFalse([arg for arg in forwarded
                          if arg.isdigit() and len(arg) <= 6])

    def test_legacy_audit_generic_ready_uses_same_detection(self):
        self.assertTrue(
            sd._is_generic_ready(
                ["--request", "作为项目高级开发工程师，执行当前工作"]
            )
        )


if __name__ == "__main__":
    unittest.main()
