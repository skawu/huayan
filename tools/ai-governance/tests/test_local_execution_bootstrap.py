"""#2768 real cross-version bootstrap regressions.

These tests use real temporary Git history.  They deliberately create a stale
carrier and a newer accepted control-plane commit so the proof does not depend
on patching/importing only the current worktree modules.
"""
from __future__ import annotations

import io
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_local_execution_bootstrap as check  # noqa: E402
import local_execution_bootstrap as bootstrap  # noqa: E402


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


def write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


class CrossVersionBootstrapTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.repo = Path(self.tmp.name)
        git(self.repo, "init", "-b", "main")
        git(self.repo, "config", "user.name", "bootstrap-test")
        git(self.repo, "config", "user.email", "bootstrap@example.invalid")

        # A real pre-bootstrap carrier: generic entry still points at the old
        # autonomous path and the stable ABI does not exist.
        write(
            self.repo / "tools/ai-governance/bootstrap_remote_main.py",
            "def main(argv=None):\n    return run_native_v2_session(argv)\n",
        )
        write(
            self.repo / "tools/ai-governance/self_discovery.py",
            "def main(argv=None):\n    return run_native_v2_session(argv)\n",
        )
        write(self.repo / "product.txt", "original-product\n")
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "pre-bootstrap carrier")
        self.pre_bootstrap = git(self.repo, "rev-parse", "HEAD")

        # Acquire the stable ABI once.  This represents the one-time Owner
        # migration boundary that future stale task branches retain.
        for name in (
            "local_execution_bootstrap.py",
            "bootstrap_remote_main.py",
            "self_discovery.py",
        ):
            write(
                self.repo / "tools/ai-governance" / name,
                (ROOT / name).read_text(encoding="utf-8"),
            )
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    raise AssertionError('STALE TASK ADAPTER EXECUTED')\n",
        )
        write(
            self.repo
            / "tools/ai-governance/agent_governance/observable_process.py",
            "VALUE = 'carrier-observable'\n",
        )
        write(
            self.repo / "tools/ai-governance/control_plane_guard.py",
            "VALUE = 'carrier-guard'\n",
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "stable bootstrap ABI v1")
        self.bootstrap_carrier = git(self.repo, "rev-parse", "HEAD")

        # Accepted ADS advances while the task carrier stays stale.  The
        # accepted adapter is intentionally distinguishable from the task-tree
        # adapter so executing the wrong one fails loudly.
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    print('ACCEPTED-ADAPTER-SENTINEL', flush=True)\n"
            "    return 17\n",
        )
        write(
            self.repo
            / "tools/ai-governance/agent_governance/observable_process.py",
            "VALUE = 'accepted-observable'\n",
        )
        write(
            self.repo / "tools/ai-governance/control_plane_guard.py",
            "VALUE = 'accepted-guard'\n",
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "accepted control-plane advances")
        self.accepted = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", "refs/remotes/origin/main", self.accepted)

    def _checkout_carrier(self) -> None:
        git(self.repo, "checkout", "--detach", self.bootstrap_carrier)
        self.assertEqual("", git(self.repo, "status", "--porcelain"))

    def test_pre_bootstrap_carrier_is_machine_classified_before_packet(self) -> None:
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        facts = check.classify_carrier(
            self.repo, self.pre_bootstrap, self.accepted
        )
        self.assertFalse(facts["ok"])
        self.assertEqual(check.PRE_BOOTSTRAP_CARRIER, facts["code"])
        self.assertTrue(facts["owner_migration_required"])
        self.assertFalse(facts["mutation_authority"])
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))

    def test_post_bootstrap_stale_carrier_remains_legal(self) -> None:
        facts = check.classify_carrier(
            self.repo, self.bootstrap_carrier, self.accepted
        )
        self.assertTrue(facts["ok"])
        self.assertEqual(check.BOOTSTRAP_OK, facts["code"])
        self.assertNotEqual(facts["carrier_commit"], facts["accepted_commit"])
        self.assertTrue(facts["worktree_control_plane_stale_allowed"])
        self.assertFalse(facts["owner_migration_required"])

    def test_real_stale_checkout_executes_accepted_adapter_not_task_adapter(self) -> None:
        self._checkout_carrier()
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        product_before = (self.repo / "product.txt").read_text(encoding="utf-8")

        proc = subprocess.run(
            [
                sys.executable,
                str(self.repo / "tools/ai-governance/local_execution_bootstrap.py"),
                "--repo",
                str(self.repo),
                "--accepted-ref",
                self.accepted,
                "--packet-file",
                "unused-owner-packet.md",
            ],
            cwd=self.repo,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            check=False,
        )
        self.assertEqual(17, proc.returncode, proc.stdout + proc.stderr)
        self.assertIn("ACCEPTED-ADAPTER-SENTINEL", proc.stdout)
        self.assertNotIn("STALE TASK ADAPTER EXECUTED", proc.stdout + proc.stderr)
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))
        self.assertEqual(
            product_before,
            (self.repo / "product.txt").read_text(encoding="utf-8"),
        )

    def test_pre_bootstrap_cli_returns_stable_machine_code(self) -> None:
        buffer = io.StringIO()
        with redirect_stdout(buffer):
            rc = check.main(
                [
                    "--repo",
                    str(self.repo),
                    "--carrier-ref",
                    self.pre_bootstrap,
                    "--accepted-ref",
                    self.accepted,
                ]
            )
        self.assertEqual(check.EXIT_PRE_BOOTSTRAP_CARRIER, rc)
        self.assertIn(check.PRE_BOOTSTRAP_CARRIER, buffer.getvalue())

    def test_loader_git_plumbing_is_hard_bounded_below_three_seconds(self) -> None:
        self.assertGreater(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 0)
        self.assertLess(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 3.0)


if __name__ == "__main__":
    unittest.main()
