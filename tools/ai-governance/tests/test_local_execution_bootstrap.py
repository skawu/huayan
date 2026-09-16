"""#2768 real cross-version bootstrap regressions.

These tests use real temporary Git history. They deliberately create a stale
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


def git_bare(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", "--git-dir", str(repo), *args],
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
        self.remote_tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.remote_tmp.cleanup)
        self.repo = Path(self.tmp.name)
        self.remote = Path(self.remote_tmp.name) / "origin.git"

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

        # Acquire the stable ABI once. This represents the one-time Owner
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
        # The real generic entry imports self_discovery_core before it routes to
        # the bootstrap. A deliberately tiny *stale* core is sufficient for the
        # fixture; execution Authority still has to come from accepted adapter
        # code, not a current test module injected into the subprocess.
        write(
            self.repo / "tools/ai-governance/self_discovery_core.py",
            "SELF_DISCOVERY_TRIGGERS = ('执行当前工作',)\n"
            "def is_developer_generic_request(request):\n"
            "    return '执行当前工作' in request\n",
        )
        write(
            self.repo / "tools/ai-governance/stale_task_only.py",
            "SENTINEL = 'STALE-TASK-ONLY'\n",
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

        # Accepted ADS advances while the task carrier stays stale. The accepted
        # adapter is intentionally distinguishable from the task-tree adapter so
        # executing the wrong implementation fails loudly.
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

        subprocess.run(
            ["git", "init", "--bare", str(self.remote)],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            check=True,
        )
        git(self.repo, "remote", "add", "origin", str(self.remote))
        git(self.repo, "push", "origin", f"{self.accepted}:refs/heads/main")
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, self.accepted)

    def _checkout_carrier(self) -> None:
        git(self.repo, "checkout", "--detach", self.bootstrap_carrier)
        self.assertEqual("", git(self.repo, "status", "--porcelain"))

    def _assert_checkout_unchanged(self, before_head: str, before_status: str,
                                   product_before: str) -> None:
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))
        self.assertEqual(
            product_before,
            (self.repo / "product.txt").read_text(encoding="utf-8"),
        )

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
        self._assert_checkout_unchanged(before_head, before_status, product_before)

    def test_real_generic_developer_trigger_enters_accepted_adapter(self) -> None:
        """The actual generic entry, not a current-module mock, crosses versions."""
        self._checkout_carrier()
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        product_before = (self.repo / "product.txt").read_text(encoding="utf-8")

        proc = subprocess.run(
            [
                sys.executable,
                str(self.repo / "tools/ai-governance/self_discovery.py"),
                "--request",
                "作为项目高级开发工程师，执行当前工作",
                "--repo",
                str(self.repo),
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
        self.assertNotIn("run_native_v2_session", proc.stdout + proc.stderr)
        self._assert_checkout_unchanged(before_head, before_status, product_before)

    def test_candidate_sys_path_and_module_cache_cannot_leak_into_accepted_adapter(self) -> None:
        """An unmodelled accepted dependency must fail closed, never import stale code."""
        self._checkout_carrier()
        governance_root = self.repo / "tools" / "ai-governance"
        sys.path.insert(0, str(governance_root))
        stale_module = __import__("stale_task_only")
        self.assertEqual("STALE-TASK-ONLY", stale_module.SENTINEL)
        before_path = list(sys.path)
        sources = {
            "tools/ai-governance/agent_governance/observable_process.py":
                "VALUE = 'accepted-observable'\n",
            "tools/ai-governance/control_plane_guard.py":
                "VALUE = 'accepted-guard'\n",
            "tools/ai-governance/local_execution_adapter.py":
                "import stale_task_only\n"
                "def run_local_execution_adapter(argv=None, repo=None):\n"
                "    return 99\n",
        }
        try:
            with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                bootstrap._run_loaded_adapter(
                    sources, self.accepted, [], self.repo
                )
            self.assertEqual(bootstrap.ACCEPTED_ADAPTER_INVALID, ctx.exception.code)
            self.assertIs(stale_module, sys.modules.get("stale_task_only"))
            self.assertEqual(before_path, sys.path)
        finally:
            sys.modules.pop("stale_task_only", None)
            if sys.path and sys.path[0] == str(governance_root):
                sys.path.pop(0)

    def test_runtime_accepted_ref_override_is_denied_before_adapter_entry(self) -> None:
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        buffer = io.StringIO()
        with redirect_stdout(buffer):
            rc = bootstrap.run_accepted_local_execution_adapter(
                [
                    "--repo",
                    str(self.repo),
                    "--accepted-ref",
                    "HEAD",
                    "--packet-file",
                    "unused-owner-packet.md",
                ]
            )
        self.assertEqual(bootstrap.EXIT_ACCEPTED_REF_OVERRIDE_DENIED, rc)
        self.assertIn(bootstrap.ACCEPTED_REF_OVERRIDE_DENIED, buffer.getvalue())
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))

    def test_refresh_advances_default_accepted_ref_only_by_fast_forward(self) -> None:
        git(
            self.repo,
            "update-ref",
            bootstrap.DEFAULT_ACCEPTED_REF,
            self.bootstrap_carrier,
        )
        bootstrap.refresh_accepted_ref(self.repo)
        self.assertEqual(
            self.accepted,
            bootstrap.resolve_accepted_commit(
                self.repo, bootstrap.DEFAULT_ACCEPTED_REF
            ),
        )

    def test_refresh_rejects_remote_rewind_and_keeps_local_authority(self) -> None:
        git_bare(
            self.remote,
            "update-ref",
            "refs/heads/main",
            self.bootstrap_carrier,
        )
        with self.assertRaises(bootstrap.BootstrapStop) as ctx:
            bootstrap.refresh_accepted_ref(self.repo)
        self.assertEqual(bootstrap.ACCEPTED_BOOTSTRAP_UNREADABLE, ctx.exception.code)
        self.assertEqual(
            self.accepted,
            bootstrap.resolve_accepted_commit(
                self.repo, bootstrap.DEFAULT_ACCEPTED_REF
            ),
        )

    def test_packet_intent_never_falls_back_on_malformed_packet_flag(self) -> None:
        self.assertTrue(bootstrap.packet_source_declared(["--packet-file"]))
        self.assertTrue(
            bootstrap.packet_source_declared(["--packet-file", ""])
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
        source = (ROOT / "local_execution_bootstrap.py").read_text(encoding="utf-8")
        self.assertIn("ls-remote", source)
        self.assertIn("merge-base", source)
        self.assertIn("update-ref", source)
        self.assertNotIn("+refs/heads/main:refs/remotes/origin/main", source)


if __name__ == "__main__":
    unittest.main()
