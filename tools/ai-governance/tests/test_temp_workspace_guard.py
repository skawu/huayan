#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused Q16 tests: agent temporary workspace repository-safety gate.

Simulated violations run inside disposable git fixture repos created under the
real repo-local ``temp/`` root itself -- which simultaneously proves that
persistent (ignored) temp content is allowed.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]  # tools/ai-governance
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import temp_workspace_guard as guard  # noqa: E402

REPO = ROOT.parent.parent  # repository root (tools/ai-governance -> repo)


def _git(cwd: Path, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run(["git"] + list(args), cwd=str(cwd),
                          capture_output=True, text=True,
                          encoding="utf-8", errors="replace")


class TempGuardRealRepoTest(unittest.TestCase):
    """Gate runs against the real repository (no fixture isolation needed)."""

    def test_persistent_temp_content_is_allowed(self):
        temp = REPO / "temp"
        temp.mkdir(exist_ok=True)
        scratch = temp / "q16-persistence-probe.txt"
        scratch.write_text("persistent scratch", encoding="utf-8")
        try:
            report = guard.safety_gate(REPO)
            self.assertTrue(report["ok"], report["violations"])
            self.assertTrue(report["checks"]["persistent_temp_allowed"]["ok"])
            self.assertIn("temp/q16-persistence-probe.txt",
                          report["checks"]["persistent_temp_allowed"]["paths"])
            self.assertTrue(report["checks"]["gitignore_effective"]["ok"])
            self.assertEqual(report["checks"]["no_tracked_temp"]["paths"], [])
            self.assertEqual(report["checks"]["no_staged_temp"]["paths"], [])
            self.assertEqual(report["checks"]["no_pr_diff_temp"]["paths"], [])
        finally:
            scratch.unlink(missing_ok=True)

    def test_gitignore_protection_effective(self):
        self.assertTrue(guard.gitignore_protects(REPO))

    def test_registry_policy_authority_false_and_github_only_recovery(self):
        policy = guard.registry_policy(REPO)
        guard.assert_policy_contract(policy)  # must not raise
        self.assertIs(policy["authority"], False)
        self.assertEqual(policy["recovery"], "github-and-remote-branch-only")
        self.assertTrue(policy["persistent"])

    def test_gate_cli_passes_on_clean_repo(self):
        proc = subprocess.run(
            [sys.executable, str(ROOT / "temp_workspace_guard.py"),
             "--gate", "--json"],
            cwd=str(REPO), capture_output=True, text=True,
            encoding="utf-8", errors="replace")
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        report = json.loads(proc.stdout)
        self.assertTrue(report["ok"])

    def test_registry_policy_contract_rejects_authority(self):
        with self.assertRaises(guard.TempGuardError):
            guard.assert_policy_contract({"schema_version": "x", "authority": True})
        with self.assertRaises(guard.TempGuardError):
            guard.assert_policy_contract({"recovery": "local-temp-cache"})


class _FixtureRepoTest(unittest.TestCase):
    """Disposable git fixture repos under the repo-local temp/ root."""

    def setUp(self):
        REPO.joinpath("temp").mkdir(exist_ok=True)
        self.fixture = REPO / "temp" / f"q16-fixture-{abs(id(self))}"
        self.fixture.mkdir(parents=True, exist_ok=True)
        _git(self.fixture, "init", "-q")
        _git(self.fixture, "config", "user.email", "q16@test.local")
        _git(self.fixture, "config", "user.name", "Q16 Fixture")
        (self.fixture / ".gitignore").write_text("temp/\n", encoding="utf-8")
        (self.fixture / "seed.txt").write_text("seed", encoding="utf-8")
        _git(self.fixture, "add", ".gitignore", "seed.txt")
        _git(self.fixture, "commit", "-q", "-m", "seed")
        _git(self.fixture, "branch", "origin/main")  # PR-diff base proxy

    def tearDown(self):
        shutil.rmtree(self.fixture, ignore_errors=True)

    def _force_add_temp(self, name="temp/x.bin"):
        path = self.fixture / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(b"\x00scratch")
        # force-add is the ONLY way an ignored path becomes tracked
        proc = _git(self.fixture, "add", "-f", name)
        self.assertEqual(proc.returncode, 0, proc.stderr)
        return name

    def test_tracked_temp_is_detected(self):
        name = self._force_add_temp("temp/tracked.bin")
        _git(self.fixture, "commit", "-q", "-m", "track temp")  # tracked+committed
        tracked = guard.tracked_temp_paths(self.fixture)
        self.assertIn(name, tracked)
        committed = guard.committed_temp_paths(self.fixture, "origin/main")
        self.assertIn(name, committed)

    def test_staged_temp_is_detected(self):
        name = self._force_add_temp("temp/staged.bin")
        staged = guard.staged_temp_paths(self.fixture)
        self.assertIn(name, staged)

    def test_force_added_temp_equals_tracked_violation(self):
        # an ignored path that is tracked can only come from a force-add
        name = self._force_add_temp("temp/forced.bin")
        self.assertIn(name, guard.tracked_temp_paths(self.fixture))
        self.assertIn(name, guard.staged_temp_paths(self.fixture))

    def test_rename_into_temp_is_detected_as_staged(self):
        (self.fixture / "mover.txt").write_text("m", encoding="utf-8")
        _git(self.fixture, "add", "mover.txt")
        _git(self.fixture, "commit", "-q", "-m", "mover")
        # physical move + force-add (git mv refuses an ignored destination)
        (self.fixture / "temp").mkdir(exist_ok=True)
        (self.fixture / "mover.txt").replace(self.fixture / "temp" / "mover.txt")
        _git(self.fixture, "rm", "--cached", "-q", "mover.txt")
        self._force_add_temp("temp/mover.txt")
        staged = guard.staged_temp_paths(self.fixture)
        self.assertTrue(any("temp/mover.txt" in p for p in staged),
                        staged)

    def test_normal_temp_content_is_never_tracked(self):
        (self.fixture / "temp").mkdir(exist_ok=True)
        (self.fixture / "temp" / "scratch.txt").write_text("s", encoding="utf-8")
        _git(self.fixture, "add", "temp/scratch.txt")  # ignored -> no-op
        self.assertEqual(guard.tracked_temp_paths(self.fixture), [])
        self.assertEqual(guard.staged_temp_paths(self.fixture), [])


if __name__ == "__main__":
    unittest.main()
