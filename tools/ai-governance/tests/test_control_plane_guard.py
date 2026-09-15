from __future__ import annotations

import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import control_plane_guard as guard


def git(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", "-C", str(repo), *args],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        encoding="utf-8",
        errors="replace",
        check=True,
    )
    return proc.stdout.strip()


class ControlPlaneGuardTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.repo = Path(self.tmp.name)
        git(self.repo, "init", "-b", "main")
        git(self.repo, "config", "user.name", "test")
        git(self.repo, "config", "user.email", "test@example.invalid")
        (self.repo / "AGENTS.md").write_text("v1\n", encoding="utf-8")
        (self.repo / ".agents").mkdir()
        (self.repo / ".agents" / "registry.json").write_text("{}\n", encoding="utf-8")
        (self.repo / "tools" / "ai-governance").mkdir(parents=True)
        (self.repo / "tools" / "ai-governance" / "marker.txt").write_text(
            "v1\n", encoding="utf-8"
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "baseline")
        self.base = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", self.base)

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_work_branch_can_be_stale_while_accepted_control_plane_is_latest(self) -> None:
        git(self.repo, "checkout", "-b", "work")
        git(self.repo, "checkout", "main")
        (self.repo / "AGENTS.md").write_text("v2\n", encoding="utf-8")
        git(self.repo, "add", "AGENTS.md")
        git(self.repo, "commit", "-m", "governance update")
        latest = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", latest)
        git(self.repo, "checkout", "work")

        snap = guard.snapshot(
            self.repo,
            "refs/remotes/origin/main",
            "HEAD",
            self.base,
        )
        self.assertTrue(snap["worktree_control_plane_stale"])
        self.assertTrue(snap["packet_control_plane_stale"])
        self.assertEqual(latest, snap["accepted_commit"])

    def test_product_only_main_advance_does_not_stale_packet(self) -> None:
        (self.repo / "product.txt").write_text("product\n", encoding="utf-8")
        git(self.repo, "add", "product.txt")
        git(self.repo, "commit", "-m", "product-only")
        latest = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", latest)

        snap = guard.snapshot(
            self.repo,
            "refs/remotes/origin/main",
            "HEAD",
            self.base,
        )
        self.assertFalse(snap["packet_control_plane_stale"])

    def test_governance_change_stales_packet(self) -> None:
        (self.repo / ".agents" / "registry.json").write_text(
            '{"version": 2}\n', encoding="utf-8"
        )
        git(self.repo, "add", ".agents/registry.json")
        git(self.repo, "commit", "-m", "governance update")
        latest = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", latest)

        snap = guard.snapshot(
            self.repo,
            "refs/remotes/origin/main",
            "HEAD",
            self.base,
        )
        self.assertTrue(snap["packet_control_plane_stale"])

    def test_owner_acceptance_rejects_stale_agent_fingerprint(self) -> None:
        before = guard.snapshot(
            self.repo,
            "refs/remotes/origin/main",
            "HEAD",
        )
        evidence_fingerprint = str(before["accepted_fingerprint"])

        (self.repo / "AGENTS.md").write_text("v2\n", encoding="utf-8")
        git(self.repo, "add", "AGENTS.md")
        git(self.repo, "commit", "-m", "accepted governance update")
        latest = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", latest)

        proc = subprocess.run(
            [
                sys.executable,
                str(ROOT / "control_plane_guard.py"),
                "--repo",
                str(self.repo),
                "--accepted-ref",
                "refs/remotes/origin/main",
                "--expect-fingerprint",
                evidence_fingerprint,
            ],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
        )
        self.assertEqual(42, proc.returncode)
        self.assertIn("FAIL CONTROL_PLANE_STALE", proc.stdout)


if __name__ == "__main__":
    unittest.main()
