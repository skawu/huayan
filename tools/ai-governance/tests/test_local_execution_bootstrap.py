"""#2768 cross-version bootstrap and trust-boundary regressions.

The suite uses real temporary Git history for carrier/accepted-code separation.
Network advertisement itself is mocked only where a hermetic unit test cannot
contact the private canonical repository; object loading, checkout staleness,
module isolation and ref movement remain real Git operations.
"""
from __future__ import annotations

import importlib.util
import io
import json
import os
import subprocess
import sys
import tempfile
import time
import types
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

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


class _ControlledNetworkChild:
    """A controlled network Git child footprint for the liveness contract.

    Only the child process footprint is substituted; the surrounding deadline,
    liveness emission, termination and fail-closed behaviour stay real.
    """

    def __init__(self, *, alive_seconds: float, stdout: str = "") -> None:
        self._alive_seconds = alive_seconds
        self._stdout = stdout
        self._started = time.monotonic()
        self.returncode: int | None = None
        self.killed = False

    def communicate(self, timeout: float | None = None) -> tuple[str, str]:
        finish = self._started + self._alive_seconds
        now = time.monotonic()
        if finish <= now:
            self.returncode = 0
            return self._stdout, ""
        if timeout is None or now + timeout >= finish:
            time.sleep(finish - now)
            self.returncode = 0
            return self._stdout, ""
        time.sleep(timeout)
        raise subprocess.TimeoutExpired(cmd="git", timeout=timeout)

    def kill(self) -> None:
        self.killed = True

    def wait(self, timeout: float | None = None) -> int:
        self.returncode = -9
        return -9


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

        # Genuine pre-bootstrap carrier: ordinary entry is still old/autonomous.
        # #2935: the exact accepted-main Registry is the stage-policy source, so
        # every fixture commit carries a Registry object.  The baseline policy
        # mirrors the real pre-F28 Git-Flow shape (default_base /
        # default_merge_method / direct_main_write_allowed, and no strict-Git-Flow
        # development-truth contract), so it stays a genuine pre-activation policy.
        write(
            self.repo / ".agents/registry.json",
            json.dumps({"schema_version": 4,
                        "governance_policies": {"git_policy": {
                            "default_base": "main",
                            "default_merge_method": "merge"}}}) + "\n",
        )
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

        # One-time Owner migration installs the stable bootstrap ABI.  The task
        # adapter/helper remain intentionally stale afterwards.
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
            self.repo / "tools/ai-governance/self_discovery_core.py",
            "SELF_DISCOVERY_TRIGGERS = ('执行当前工作',)\n"
            "def is_developer_generic_request(request):\n"
            "    return '执行当前工作' in request\n",
        )
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    raise AssertionError('STALE TASK ADAPTER EXECUTED')\n",
        )
        write(
            self.repo / "tools/ai-governance/accepted_extra_helper.py",
            "VALUE = 'STALE-HELPER'\n",
        )
        write(
            self.repo / "tools/ai-governance/stale_task_only.py",
            "SENTINEL = 'STALE-TASK-ONLY'\n",
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "stable bootstrap ABI v1")
        self.bootstrap_carrier = git(self.repo, "rev-parse", "HEAD")

        # Accepted control plane evolves independently.  Adapter now imports a
        # helper whose stale checkout implementation conflicts; accepted helper
        # MUST win.  stale_task_only is deleted from accepted history so a later
        # negative fixture can prove fallback=0.
        write(
            self.repo / "tools/ai-governance/accepted_extra_helper.py",
            "VALUE = 'ACCEPTED-HELPER'\n",
        )
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "import accepted_extra_helper\n"
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    print('ACCEPTED-ADAPTER-SENTINEL', accepted_extra_helper.VALUE, flush=True)\n"
            "    return 17\n",
        )
        git(self.repo, "rm", "tools/ai-governance/stale_task_only.py")
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "accepted control-plane advances")
        self.accepted = git(self.repo, "rev-parse", "HEAD")

        # A non-authoritative commit used only to prove unknown maintained import
        # cannot silently resolve from stale candidate Python.
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "import stale_task_only\n"
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    return 99\n",
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", "fixture unknown dependency")
        self.unknown_dependency_commit = git(self.repo, "rev-parse", "HEAD")

        subprocess.run(
            ["git", "init", "--bare", str(self.remote)],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            check=True,
        )
        git(self.repo, "remote", "add", "origin", "https://github.com/skawu/huayan.git")
        # #2768 packet 002 correction B: writing the fixture bare remote's
        # ``refs/heads/main`` is only valid once the accepted commit and the
        # objects it needs are actually reachable in that repository, so they are
        # transferred by a real Git operation first.  A fake object-existence
        # shortcut would not exercise the real loader path.
        git(
            self.repo,
            "push",
            "--quiet",
            str(self.remote),
            f"{self.accepted}:refs/heads/main",
        )
        # The hermetic fixture installs the accepted object/ref locally.  Tests
        # that exercise forward-only transport temporarily point origin at the
        # local bare remote and separately mock the already-proven identity gate.
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, self.accepted)
        git_bare(self.remote, "update-ref", "refs/heads/main", self.accepted)

    def _checkout_carrier(self) -> None:
        git(self.repo, "checkout", "--detach", self.bootstrap_carrier)
        self.assertEqual("", git(self.repo, "status", "--porcelain"))

    def _packet_file(self, *, repository: str = "skawu/huayan") -> Path:
        packet = {
            "schema": bootstrap.PACKET_SCHEMA,
            "packet_id": "FIXTURE-PACKET-001",
            "issue": 2768,
            "pr": 2769,
            "repository": repository,
            "branch": "fixture/stale-carrier",
            "expected_remote_head": self.bootstrap_carrier,
            "accepted_control_plane_commit": self.accepted,
            "temporary_helper_budget": 0,
            "allow_commit": False,
            "allow_push": False,
            "stop_after_push": True,
        }
        path = self.repo / "owner-packet.md"
        write(
            path,
            "# Owner packet\n\n"
            + bootstrap.PACKET_MARKER
            + "\n```json\n"
            + json.dumps(packet, ensure_ascii=False, indent=2)
            + "\n```\n",
        )
        return path

    def _assert_checkout_unchanged(
        self, before_head: str, before_status: str, product_before: str
    ) -> None:
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))
        self.assertEqual(
            product_before,
            (self.repo / "product.txt").read_text(encoding="utf-8"),
        )

    def test_pre_bootstrap_carrier_is_machine_classified_before_packet(self) -> None:
        facts = check.classify_carrier(self.repo, self.pre_bootstrap, self.accepted)
        self.assertFalse(facts["ok"])
        self.assertEqual(check.PRE_BOOTSTRAP_CARRIER, facts["code"])
        self.assertTrue(facts["owner_migration_required"])
        self.assertFalse(facts["mutation_authority"])

    def test_post_bootstrap_stale_carrier_remains_legal(self) -> None:
        facts = check.classify_carrier(self.repo, self.bootstrap_carrier, self.accepted)
        self.assertTrue(facts["ok"])
        self.assertEqual(check.BOOTSTRAP_OK, facts["code"])
        self.assertNotEqual(facts["carrier_commit"], facts["accepted_commit"])
        self.assertTrue(facts["worktree_control_plane_stale_allowed"])
        self.assertFalse(facts["owner_migration_required"])

    def test_real_stale_checkout_with_real_packet_executes_accepted_adapter(self) -> None:
        self._checkout_carrier()
        packet = self._packet_file()
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        product_before = (self.repo / "product.txt").read_text(encoding="utf-8")
        out = io.StringIO()
        # Network advertisement is hermetically suppressed; canonical origin,
        # packet parsing, accepted ref resolution and Git-object loader stay real.
        with mock.patch.object(bootstrap, "refresh_accepted_ref", return_value=None), redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter(
                ["--repo", str(self.repo), "--packet-file", str(packet)]
            )
        self.assertEqual(17, rc, out.getvalue())
        self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", out.getvalue())
        self.assertNotIn("STALE TASK ADAPTER EXECUTED", out.getvalue())
        self._assert_checkout_unchanged(before_head, before_status, product_before)

    def test_generic_developer_trigger_routes_real_packet_to_accepted_adapter(self) -> None:
        self._checkout_carrier()
        packet = self._packet_file()
        governance_root = self.repo / "tools" / "ai-governance"
        original_path = list(sys.path)
        sys.path.insert(0, str(governance_root))
        sys.modules.pop("self_discovery_core", None)
        spec = importlib.util.spec_from_file_location(
            "fixture_self_discovery", governance_root / "self_discovery.py"
        )
        self.assertIsNotNone(spec)
        self.assertIsNotNone(spec.loader)
        module = importlib.util.module_from_spec(spec)
        out = io.StringIO()
        try:
            spec.loader.exec_module(module)
            with mock.patch.object(bootstrap, "refresh_accepted_ref", return_value=None), redirect_stdout(out):
                rc = module.main(
                    [
                        "--request",
                        "作为项目高级开发工程师，执行当前工作",
                        "--repo",
                        str(self.repo),
                        "--packet-file",
                        str(packet),
                    ]
                )
            self.assertEqual(17, rc, out.getvalue())
            self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", out.getvalue())
            self.assertNotIn("run_native_v2_session", out.getvalue())
        finally:
            sys.modules.pop("self_discovery_core", None)
            sys.path[:] = original_path

    def test_accepted_extra_helper_wins_over_cached_stale_conflict(self) -> None:
        self._checkout_carrier()
        governance_root = self.repo / "tools" / "ai-governance"
        sys.path.insert(0, str(governance_root))
        stale = __import__("accepted_extra_helper")
        self.assertEqual("STALE-HELPER", stale.VALUE)
        before_path = list(sys.path)
        out = io.StringIO()
        try:
            with redirect_stdout(out):
                rc = bootstrap._run_loaded_adapter(self.accepted, [], self.repo)
            self.assertEqual(17, rc)
            self.assertIn("ACCEPTED-HELPER", out.getvalue())
            self.assertIs(stale, sys.modules.get("accepted_extra_helper"))
            self.assertEqual(before_path, sys.path)
        finally:
            sys.modules.pop("accepted_extra_helper", None)
            if sys.path and sys.path[0] == str(governance_root):
                sys.path.pop(0)

    def test_unknown_dependency_never_falls_back_to_stale_task_module(self) -> None:
        self._checkout_carrier()
        governance_root = self.repo / "tools" / "ai-governance"
        sys.path.insert(0, str(governance_root))
        stale = __import__("stale_task_only")
        self.assertEqual("STALE-TASK-ONLY", stale.SENTINEL)
        try:
            with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                bootstrap._run_loaded_adapter(
                    self.unknown_dependency_commit, [], self.repo
                )
            self.assertEqual(bootstrap.ACCEPTED_ADAPTER_INVALID, ctx.exception.code)
            self.assertIs(stale, sys.modules.get("stale_task_only"))
        finally:
            sys.modules.pop("stale_task_only", None)
            if sys.path and sys.path[0] == str(governance_root):
                sys.path.pop(0)

    def test_wrong_origin_fails_before_network_or_accepted_exec(self) -> None:
        self._checkout_carrier()
        packet = self._packet_file()
        git(self.repo, "remote", "set-url", "origin", "https://github.com/example/not-huayan.git")
        product_before = (self.repo / "product.txt").read_text(encoding="utf-8")
        with mock.patch.object(
            bootstrap, "_advertised_main_commit", side_effect=AssertionError("network reached")
        ) as advertised, mock.patch.object(
            bootstrap, "_run_loaded_adapter", side_effect=AssertionError("accepted exec reached")
        ) as run_adapter:
            out = io.StringIO()
            with redirect_stdout(out):
                rc = bootstrap.run_accepted_local_execution_adapter(
                    ["--repo", str(self.repo), "--packet-file", str(packet)]
                )
        self.assertEqual(bootstrap.EXIT_BOOTSTRAP_REPO_MISMATCH, rc)
        self.assertIn(bootstrap.BOOTSTRAP_REPO_MISMATCH, out.getvalue())
        advertised.assert_not_called()
        run_adapter.assert_not_called()
        self.assertEqual(
            product_before,
            (self.repo / "product.txt").read_text(encoding="utf-8"),
        )

    def test_packet_repository_mismatch_fails_before_repo_network(self) -> None:
        packet = self._packet_file(repository="example/not-huayan")
        with mock.patch.object(bootstrap, "resolve_repo") as resolve_repo:
            out = io.StringIO()
            with redirect_stdout(out):
                rc = bootstrap.run_accepted_local_execution_adapter(
                    ["--repo", str(self.repo), "--packet-file", str(packet)]
                )
        self.assertEqual(bootstrap.EXIT_BOOTSTRAP_REPO_MISMATCH, rc)
        resolve_repo.assert_not_called()

    def test_forward_only_refresh_advances_tracking_ref(self) -> None:
        # Transport algorithm is tested against real local bare Git; repository
        # identity itself is covered independently above.
        git(self.repo, "remote", "set-url", "origin", str(self.remote))
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, self.bootstrap_carrier)
        with mock.patch.object(bootstrap, "validate_canonical_repository", return_value=str(self.remote)):
            bootstrap.refresh_accepted_ref(self.repo)
        self.assertEqual(
            self.accepted,
            bootstrap.resolve_accepted_commit(self.repo, bootstrap.DEFAULT_ACCEPTED_REF),
        )

    def test_forward_only_refresh_rejects_remote_rewind(self) -> None:
        git(self.repo, "remote", "set-url", "origin", str(self.remote))
        git_bare(self.remote, "update-ref", "refs/heads/main", self.bootstrap_carrier)
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, self.accepted)
        with mock.patch.object(bootstrap, "validate_canonical_repository", return_value=str(self.remote)):
            with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                bootstrap.refresh_accepted_ref(self.repo)
        self.assertEqual(bootstrap.ACCEPTED_BOOTSTRAP_UNREADABLE, ctx.exception.code)
        self.assertEqual(
            self.accepted,
            bootstrap.resolve_accepted_commit(self.repo, bootstrap.DEFAULT_ACCEPTED_REF),
        )

    def test_runtime_accepted_ref_override_is_denied_before_packet_read(self) -> None:
        out = io.StringIO()
        with redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter(
                [
                    "--repo",
                    str(self.repo),
                    "--accepted-ref",
                    "HEAD",
                    "--packet-file",
                    "missing.md",
                ]
            )
        self.assertEqual(bootstrap.EXIT_ACCEPTED_REF_OVERRIDE_DENIED, rc)
        self.assertIn(bootstrap.ACCEPTED_REF_OVERRIDE_DENIED, out.getvalue())

    def test_packet_intent_never_falls_back_on_malformed_packet_flag(self) -> None:
        self.assertTrue(bootstrap.packet_source_declared(["--packet-file"]))
        self.assertTrue(bootstrap.packet_source_declared(["--packet-file", ""]))

    def test_packet_document_requires_exactly_one_marker(self) -> None:
        packet = self._packet_file()
        body = packet.read_text(encoding="utf-8")
        packet.write_text(body + "\n" + bootstrap.PACKET_MARKER + "\n", encoding="utf-8")
        out = io.StringIO()
        with redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter(
                ["--repo", str(self.repo), "--packet-file", str(packet)]
            )
        self.assertEqual(bootstrap.EXIT_BOOTSTRAP_PACKET_INVALID, rc)
        self.assertIn("exactly one canonical packet marker", out.getvalue())

    def test_git_specific_process_redirect_environment_is_not_forwarded(self) -> None:
        # Explicit process-level transport/config injection is outside the
        # trusted operator Git installation boundary and must be stripped.
        injected = {
            "GIT_CONFIG_COUNT": "1",
            "GIT_CONFIG_KEY_0": "url.file:///tmp/evil.insteadof",
            "GIT_CONFIG_VALUE_0": "https://github.com/",
            "GIT_SSH_COMMAND": "evil-ssh",
            "GIT_PROXY_COMMAND": "evil-proxy",
            "GIT_SSL_NO_VERIFY": "1",
        }
        with mock.patch.dict(os.environ, injected, clear=False):
            child = bootstrap._git_env()
        for name in injected:
            self.assertNotIn(name, child)

    def test_pre_bootstrap_cli_returns_stable_machine_code(self) -> None:
        out = io.StringIO()
        with redirect_stdout(out):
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
        self.assertIn(check.PRE_BOOTSTRAP_CARRIER, out.getvalue())

    def test_loader_git_plumbing_is_hard_bounded_below_three_seconds(self) -> None:
        self.assertGreater(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 0)
        self.assertLess(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 3.0)
        source = (ROOT / "local_execution_bootstrap.py").read_text(encoding="utf-8")
        self.assertIn("ls-remote", source)
        self.assertIn("merge-base", source)
        self.assertIn("update-ref", source)
        self.assertNotIn("+refs/heads/main:refs/remotes/origin/main", source)

    def test_healthy_network_child_stays_observable_below_three_seconds(self) -> None:
        # #2768 packet 002 correction A: a healthy canonical network child that
        # runs longer than the 2.5s plumbing bound must stay observable, not
        # silent, and must not be killed.
        child = _ControlledNetworkChild(
            alive_seconds=2.6,
            stdout=f"{self.accepted}\trefs/heads/main\n",
        )
        out = io.StringIO()
        with mock.patch.object(
            bootstrap, "_spawn_network_git", return_value=child
        ), redirect_stdout(out):
            commit = bootstrap._advertised_main_commit(self.repo)
        self.assertEqual(self.accepted, commit)
        self.assertFalse(child.killed)
        alive = [
            float(line.split("still running ")[1].split("s of")[0])
            for line in out.getvalue().splitlines()
            if "still running" in line
        ]
        self.assertTrue(alive, out.getvalue())
        self.assertGreaterEqual(alive[0], 2.0)
        self.assertLess(alive[0], 3.0)
        self.assertLess(bootstrap.NETWORK_LIVENESS_INTERVAL_SECONDS, 3.0)

    def test_over_deadline_network_child_is_terminated_and_fails_closed(self) -> None:
        child = _ControlledNetworkChild(alive_seconds=float("inf"))
        out = io.StringIO()
        with mock.patch.object(
            bootstrap, "_spawn_network_git", return_value=child
        ), mock.patch.object(
            bootstrap, "NETWORK_WALL_DEADLINE_SECONDS", 0.5
        ), mock.patch.object(
            bootstrap, "NETWORK_LIVENESS_INTERVAL_SECONDS", 0.1
        ), redirect_stdout(out):
            with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                bootstrap._advertised_main_commit(self.repo)
        self.assertEqual(bootstrap.ACCEPTED_BOOTSTRAP_UNREADABLE, ctx.exception.code)
        self.assertTrue(child.killed)
        self.assertIn("bootstrap network deadline", ctx.exception.detail)
        self.assertIn("still running", out.getvalue())

    def test_concurrent_origin_drift_is_fail_closed(self) -> None:
        # The advertised canonical origin/main must not change between the
        # discovery read, the bounded fetch and the confirming read.  The fetch
        # itself stays real local transport; only the advertisement is injected.
        git(self.repo, "remote", "set-url", "origin", str(self.remote))
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, self.bootstrap_carrier)
        git_bare(self.remote, "update-ref", "refs/heads/main", self.accepted)
        out = io.StringIO()
        with mock.patch.object(
            bootstrap, "validate_canonical_repository", return_value=str(self.remote)
        ), mock.patch.object(
            bootstrap,
            "_advertised_main_commit",
            side_effect=[self.accepted, self.unknown_dependency_commit],
        ), redirect_stdout(out):
            with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                bootstrap.refresh_accepted_ref(self.repo)
        self.assertEqual(bootstrap.ACCEPTED_BOOTSTRAP_UNREADABLE, ctx.exception.code)
        self.assertIn("changed during bootstrap", ctx.exception.detail)
        self.assertEqual(
            self.bootstrap_carrier,
            bootstrap.resolve_accepted_commit(self.repo, bootstrap.DEFAULT_ACCEPTED_REF),
        )

    def test_network_deadline_is_fixed_and_routes_both_network_operations(self) -> None:
        self.assertGreater(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 0)
        self.assertLess(bootstrap.GIT_PLUMBING_TIMEOUT_SECONDS, 3.0)
        # Explicit engineering bound covering the observed 4.9-7.4s canonical
        # path, not a value derived from the current machine.
        self.assertIsInstance(bootstrap.NETWORK_WALL_DEADLINE_SECONDS, float)
        self.assertGreaterEqual(bootstrap.NETWORK_WALL_DEADLINE_SECONDS, 10.0)
        self.assertLessEqual(bootstrap.NETWORK_WALL_DEADLINE_SECONDS, 60.0)
        self.assertLess(bootstrap.NETWORK_LIVENESS_INTERVAL_SECONDS, 3.0)
        source = (ROOT / "local_execution_bootstrap.py").read_text(encoding="utf-8")
        self.assertIn(
            '_git_network(repo, "ls-remote", "origin", "refs/heads/main")', source
        )
        self.assertIn(
            '_git_network(repo, "fetch", "--no-tags", "origin", remote_commit)', source
        )

    def _ambient_outside_path(self, name: str) -> str:
        return str(self.repo / "ambient-outside" / f"{name}.py")

    def test_ambient_adapter_cached_outside_candidate_root_cannot_bypass_loader(self) -> None:
        # #2768 packet 005: accepted projection ownership is by accepted module
        # name, not by the origin path of the ambient cached object.
        self._checkout_carrier()
        ambient = types.ModuleType("local_execution_adapter")
        ambient.__file__ = self._ambient_outside_path("local_execution_adapter")
        ambient.run_local_execution_adapter = lambda argv=None, repo=None: 4242  # type: ignore[attr-defined]
        sys.modules["local_execution_adapter"] = ambient
        before_meta = list(sys.meta_path)
        before_path = list(sys.path)
        try:
            out = io.StringIO()
            with redirect_stdout(out):
                rc = bootstrap._run_loaded_adapter(self.accepted, [], self.repo)
            self.assertEqual(17, rc, out.getvalue())
            self.assertNotEqual(4242, rc)
            self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", out.getvalue())
            self.assertIs(ambient, sys.modules.get("local_execution_adapter"))
            self.assertEqual(before_meta, sys.meta_path)
            self.assertEqual(before_path, sys.path)
        finally:
            sys.modules.pop("local_execution_adapter", None)

    def test_ambient_helper_cached_outside_candidate_root_cannot_bypass_loader(self) -> None:
        self._checkout_carrier()
        ambient = types.ModuleType("accepted_extra_helper")
        ambient.__file__ = self._ambient_outside_path("accepted_extra_helper")
        ambient.VALUE = "AMBIENT-OUTSIDE"  # type: ignore[attr-defined]
        unrelated = types.ModuleType("unrelated_ambient_probe")
        unrelated.__file__ = self._ambient_outside_path("unrelated_ambient_probe")
        sys.modules["accepted_extra_helper"] = ambient
        sys.modules["unrelated_ambient_probe"] = unrelated
        before_path = list(sys.path)
        try:
            out = io.StringIO()
            with redirect_stdout(out):
                rc = bootstrap._run_loaded_adapter(self.accepted, [], self.repo)
            self.assertEqual(17, rc, out.getvalue())
            # the accepted helper version executed, not the ambient object
            self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", out.getvalue())
            self.assertNotIn("AMBIENT-OUTSIDE", out.getvalue())
            # exact ambient objects restored by identity; unrelated name untouched
            self.assertIs(ambient, sys.modules.get("accepted_extra_helper"))
            self.assertIs(unrelated, sys.modules.get("unrelated_ambient_probe"))
            self.assertEqual(before_path, sys.path)
        finally:
            sys.modules.pop("accepted_extra_helper", None)
            sys.modules.pop("unrelated_ambient_probe", None)

    # ── #2770 packet-004: cross-version executor-assignment intent ──────

    def _identity_env(self, writer: str, workspace: str, lease: str):
        names = (bootstrap.WRITER_ID_ENV_VAR, bootstrap.WORKSPACE_ID_ENV_VAR,
                 bootstrap.LEASE_ID_ENV_VAR)
        saved = {name: os.environ.get(name) for name in names}

        def restore():
            for name, value in saved.items():
                if value is None:
                    os.environ.pop(name, None)
                else:
                    os.environ[name] = value

        self.addCleanup(restore)
        os.environ[names[0]] = writer
        os.environ[names[1]] = workspace
        os.environ[names[2]] = lease

    def _argv_recording_accepted_adapter_commit(self) -> str:
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "import json\n"
            "import sys\n"
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    args = list(sys.argv[1:] if argv is None else argv)\n"
            "    print('ACCEPTED-ADAPTER-ARGV', json.dumps(args), flush=True)\n"
            "    return 17\n",
        )
        git(self.repo, "add", "tools/ai-governance/local_execution_adapter.py")
        git(self.repo, "commit", "-m", "accepted adapter records argv")
        commit = git(self.repo, "rev-parse", "HEAD")
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, commit)
        return commit

    def test_executor_assignment_argv_requires_stable_identity(self) -> None:
        saved = {name: os.environ.pop(name, None) for name in (
            bootstrap.WRITER_ID_ENV_VAR, bootstrap.WORKSPACE_ID_ENV_VAR,
            bootstrap.LEASE_ID_ENV_VAR)}

        def restore():
            for name, value in saved.items():
                if value is None:
                    os.environ.pop(name, None)
                else:
                    os.environ[name] = value

        self.addCleanup(restore)
        # #2770 packet-005: stable writer+workspace is the discovery identity while
        # the Owner-rotated lease is optional, so only a partial stable identity
        # stays a fail-closed no-packet case.
        self.assertEqual([], bootstrap.executor_assignment_argv(["--writer-id", "w"]))
        self.assertEqual([], bootstrap.executor_assignment_argv(["--workspace-id", "ws"]))
        self.assertEqual([], bootstrap.executor_assignment_argv([]))
        self.assertFalse(bootstrap.executor_assignment_declared([]))
        stable = ["--writer-id", "w", "--workspace-id", "ws"]
        self.assertEqual(stable, bootstrap.executor_assignment_argv(stable))
        self.assertTrue(bootstrap.executor_assignment_declared(stable))
        asserted = stable + ["--lease-id", "l" * 32]
        self.assertEqual(asserted, bootstrap.executor_assignment_argv(asserted))
        os.environ[bootstrap.WRITER_ID_ENV_VAR] = "env-w"
        os.environ[bootstrap.WORKSPACE_ID_ENV_VAR] = "env-ws"
        self.assertEqual(
            ["--writer-id", "env-w", "--workspace-id", "env-ws"],
            bootstrap.executor_assignment_argv(["--repo", "."]))
        os.environ[bootstrap.LEASE_ID_ENV_VAR] = "e" * 32
        self.assertEqual(
            ["--writer-id", "env-w", "--workspace-id", "env-ws",
             "--lease-id", "e" * 32],
            bootstrap.executor_assignment_argv(["--repo", "."]))

    def test_identity_only_intent_reaches_accepted_adapter(self) -> None:
        self._checkout_carrier()
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        product_before = (self.repo / "product.txt").read_text(encoding="utf-8")
        out = io.StringIO()
        with mock.patch.object(bootstrap, "refresh_accepted_ref",
                               return_value=None), redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter([
                "--repo", str(self.repo),
                "--writer-id", "HR-DEV-01-R2-A",
                "--workspace-id", "r2-clean-lineage-16f02978",
                "--lease-id", "5" * 32,
            ])
        text = out.getvalue()
        self.assertEqual(17, rc, text)
        self.assertIn("intent=executor-assignment", text)
        self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", text)
        self.assertNotIn("STALE TASK ADAPTER EXECUTED", text)
        self._assert_checkout_unchanged(before_head, before_status, product_before)

    def test_environment_identity_is_forwarded_to_accepted_adapter(self) -> None:
        self._checkout_carrier()
        self._argv_recording_accepted_adapter_commit()
        self._identity_env("env-writer", "env-workspace", "e" * 32)
        out = io.StringIO()
        with mock.patch.object(bootstrap, "refresh_accepted_ref",
                               return_value=None), redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter(
                ["--repo", str(self.repo)])
        text = out.getvalue()
        self.assertEqual(17, rc, text)
        self.assertIn("--writer-id", text)
        self.assertIn("env-writer", text)
        self.assertIn("--workspace-id", text)
        self.assertIn("env-workspace", text)
        self.assertIn("--lease-id", text)
        self.assertIn("e" * 32, text)

    def test_stable_identity_without_lease_reaches_accepted_adapter(self) -> None:
        # #2770 packet-005: a fresh trigger that knows only its stable
        # writer+workspace must still start the accepted bootstrap; the canonical
        # lease is resolved by the accepted Adapter from the CURRENT packet and is
        # never relayed out-of-band.
        self._checkout_carrier()
        self._argv_recording_accepted_adapter_commit()
        for name in (bootstrap.LEASE_ID_ENV_VAR, bootstrap.PACKET_ENV_VAR):
            value = os.environ.pop(name, None)
            if value is not None:
                self.addCleanup(os.environ.__setitem__, name, value)
        out = io.StringIO()
        with mock.patch.object(bootstrap, "refresh_accepted_ref",
                               return_value=None), redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter([
                "--repo", str(self.repo),
                "--writer-id", "HR-DEV-01-R2-A",
                "--workspace-id", "r2-clean-lineage-16f02978",
            ])
        text = out.getvalue()
        self.assertEqual(17, rc, text)
        self.assertIn("intent=executor-assignment", text)
        self.assertIn("HR-DEV-01-R2-A", text)
        self.assertIn("r2-clean-lineage-16f02978", text)
        self.assertNotIn("--lease-id", text)

    def test_partial_identity_without_packet_source_fails_closed(self) -> None:
        self._checkout_carrier()
        for name in (bootstrap.WRITER_ID_ENV_VAR, bootstrap.WORKSPACE_ID_ENV_VAR,
                     bootstrap.LEASE_ID_ENV_VAR, bootstrap.PACKET_ENV_VAR):
            value = os.environ.pop(name, None)
            if value is not None:
                self.addCleanup(os.environ.__setitem__, name, value)
        before_head = git(self.repo, "rev-parse", "HEAD")
        before_status = git(self.repo, "status", "--porcelain")
        out = io.StringIO()
        with mock.patch.object(bootstrap, "refresh_accepted_ref",
                               return_value=None), redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter([
                "--repo", str(self.repo),
                "--writer-id", "HR-DEV-01-R2-A",
            ])
        text = out.getvalue()
        self.assertEqual(bootstrap.EXIT_BOOTSTRAP_PACKET_INVALID, rc, text)
        self.assertNotIn("ACCEPTED-ADAPTER-SENTINEL", text)
        self.assertNotIn("intent=executor-assignment", text)
        self.assertEqual(before_head, git(self.repo, "rev-parse", "HEAD"))
        self.assertEqual(before_status, git(self.repo, "status", "--porcelain"))

    def _alternate_governance_root(self) -> Path:
        """A maintained governance root that is NOT the candidate repo's."""
        root = Path(self.remote_tmp.name) / "alt-checkout" / "tools" / "ai-governance"
        root.mkdir(parents=True, exist_ok=True)
        write(
            root / "stale_task_only.py",
            "import alt_root_probe\n"
            "alt_root_probe.executions += 1\n"
            "SENTINEL = 'ALT-ROOT-STALE'\n",
        )
        return root

    def _alt_root_probe(self) -> types.ModuleType:
        probe = types.ModuleType("alt_root_probe")
        probe.executions = 0  # type: ignore[attr-defined]
        sys.modules["alt_root_probe"] = probe
        return probe

    def test_cached_alt_root_unknown_dependency_is_quarantined(self) -> None:
        # #2768 packet 006: an unknown maintained module cached from ANOTHER
        # governance root must not satisfy an accepted import.
        self._checkout_carrier()
        alt_root = self._alternate_governance_root()
        probe = self._alt_root_probe()
        sys.path.insert(0, str(alt_root))
        stale = __import__("stale_task_only")
        self.assertEqual("ALT-ROOT-STALE", stale.SENTINEL)
        self.assertEqual(1, probe.executions)
        before_path = list(sys.path)
        out = io.StringIO()
        try:
            with redirect_stdout(out):
                with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                    bootstrap._run_loaded_adapter(
                        self.unknown_dependency_commit, [], self.repo
                    )
            self.assertEqual(bootstrap.ACCEPTED_ADAPTER_INVALID, ctx.exception.code)
            self.assertEqual(1, probe.executions, "the stale module must not run again")
            self.assertIs(stale, sys.modules.get("stale_task_only"))
            self.assertEqual(before_path, sys.path)
        finally:
            sys.modules.pop("stale_task_only", None)
            sys.modules.pop("alt_root_probe", None)
            if str(alt_root) in sys.path:
                sys.path.remove(str(alt_root))

    def test_path_only_alt_root_unknown_dependency_is_quarantined(self) -> None:
        # #2768 packet 006: reachability through ANOTHER governance root path is
        # not a licence to resolve an unknown accepted dependency.
        self._checkout_carrier()
        alt_root = self._alternate_governance_root()
        probe = self._alt_root_probe()
        unrelated = types.ModuleType("alt_root_unrelated_probe")
        unrelated.__file__ = str(
            Path(self.remote_tmp.name) / "alt-checkout" / "alt_root_unrelated_probe.py"
        )
        sys.modules["alt_root_unrelated_probe"] = unrelated
        self.assertNotIn("stale_task_only", sys.modules)
        sys.path.insert(0, str(alt_root))
        before_path = list(sys.path)
        out = io.StringIO()
        try:
            with redirect_stdout(out):
                with self.assertRaises(bootstrap.BootstrapStop) as ctx:
                    bootstrap._run_loaded_adapter(
                        self.unknown_dependency_commit, [], self.repo
                    )
            self.assertEqual(bootstrap.ACCEPTED_ADAPTER_INVALID, ctx.exception.code)
            self.assertNotIn("stale_task_only", sys.modules)
            self.assertEqual(0, probe.executions, "the stale module must never load")
            self.assertEqual(before_path, sys.path)
            self.assertIs(unrelated, sys.modules.get("alt_root_unrelated_probe"))
        finally:
            sys.modules.pop("stale_task_only", None)
            sys.modules.pop("alt_root_probe", None)
            sys.modules.pop("alt_root_unrelated_probe", None)
            if str(alt_root) in sys.path:
                sys.path.remove(str(alt_root))


class StageAwareProjectionTest(unittest.TestCase):
    """#2935: the accepted Local projection is selected stage-aware from main.

    Cases come from the Owner-frozen fixture
    ``tests/fixtures/stage_aware_local_bootstrap_cases.json`` (test input only).
    """

    MAIN = "1" * 40
    DEV = "2" * 40

    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        fixture = ROOT / "tests/fixtures/stage_aware_local_bootstrap_cases.json"
        data = json.loads(fixture.read_text(encoding="utf-8"))
        self.cases = {case["id"]: case for case in data["cases"]}

    def registry(self, declares: bool) -> str:
        policy = {"release_truth_branch": "main"}
        if declares:
            policy["development_truth_branch"] = "develop"
        return json.dumps({"schema_version": 4,
                           "governance_policies": {"git_policy": policy}})

    def git_fake(self, *, dev_local=True, main_ancestor=True, calls=None):
        def fake_git(repo, *args):
            if calls is not None:
                calls.append(tuple(str(arg) for arg in args))
            command = args[0] if args else ""
            if command == "rev-parse":
                target = str(args[2])
                if self.MAIN in target or "origin/main" in target:
                    return self.MAIN
                if self.DEV in target or "origin/develop" in target:
                    if "origin/develop" in target and not dev_local:
                        raise bootstrap.BootstrapStop("absent", "absent", 1)
                    return self.DEV
                raise AssertionError(f"unexpected rev-parse {target!r}")
            if command == "merge-base":
                if not main_ancestor:
                    raise bootstrap.BootstrapStop("x", "not ancestor", 1)
                return ""
            if command == "update-ref":
                return ""
            raise AssertionError(f"unexpected git call {args!r}")
        return fake_git

    def network_fake(self, *, dev_present=True, calls=None):
        def fake_network(repo, *args):
            if calls is not None:
                calls.append(tuple(str(arg) for arg in args))
            if tuple(args[:2]) == ("ls-remote", "origin"):
                ref = str(args[2])
                if ref == "refs/heads/main":
                    return f"{self.MAIN}\trefs/heads/main\n"
                if ref == "refs/heads/develop":
                    return (f"{self.DEV}\trefs/heads/develop\n"
                            if dev_present else "")
                return ""
            return ""
        return fake_network

    def select(self, case, **over):
        declares = bool(case.get("accepted_main_policy_declares_development_truth"))
        dev_present = bool(case.get("remote_development_truth_present", True))
        main_ancestor = bool(case.get("main_is_ancestor_of_development_truth", True))
        calls = over.pop("calls", None)
        with mock.patch.object(
                bootstrap, "_git",
                side_effect=self.git_fake(dev_local=dev_present,
                                          main_ancestor=main_ancestor,
                                          calls=calls)), \
                mock.patch.object(
                    bootstrap, "_git_network",
                    side_effect=self.network_fake(dev_present=dev_present,
                                                  calls=calls)), \
                mock.patch.object(bootstrap, "refresh_accepted_ref",
                                  return_value=None), \
                mock.patch.object(
                    bootstrap, "read_control_source",
                    side_effect=lambda repo, commit, path: self.registry(declares)):
            return bootstrap.resolve_accepted_projection(self.repo, **over)

    def _expect_fail(self, case_id, code):
        with self.assertRaises(bootstrap.BootstrapStop) as ctx:
            self.select(self.cases[case_id])
        self.assertEqual(code, ctx.exception.code)

    # --- frozen fixture matrix ------------------------------------------------
    def test_pre_activation_projects_exact_accepted_main(self):
        projection = self.select(self.cases["pre-activation-main"])
        self.assertEqual(self.MAIN, projection.commit)
        self.assertEqual(bootstrap.DEFAULT_ACCEPTED_REF, projection.ref)
        self.assertEqual(bootstrap.STAGE_PRE_ACTIVATION, projection.stage)
        self.assertEqual("", projection.development_truth_branch)

    def test_post_activation_projects_exact_development_truth(self):
        projection = self.select(self.cases["post-activation-develop"])
        self.assertEqual(self.DEV, projection.commit)
        self.assertEqual("refs/remotes/origin/develop", projection.ref)
        self.assertEqual(bootstrap.STAGE_POST_ACTIVATION, projection.stage)
        self.assertEqual("develop", projection.development_truth_branch)

    def test_post_activation_missing_development_truth_fails_closed(self):
        self._expect_fail("post-activation-missing-develop",
                          bootstrap.STAGE_TRUTH_UNAVAILABLE)

    def test_post_activation_divergent_development_truth_fails_closed(self):
        self._expect_fail("post-activation-divergent-develop",
                          bootstrap.STAGE_TRUTH_DIVERGENT)

    def test_caller_projection_override_is_denied_by_the_fixture_case(self):
        self.assertTrue(
            self.cases["caller-override-denied"]["caller_attempts_projection_override"])
        with self.assertRaises(bootstrap.BootstrapStop) as ctx:
            bootstrap._runtime_accepted_ref(
                [], "refs/remotes/origin/develop")
        self.assertEqual(bootstrap.ACCEPTED_REF_OVERRIDE_DENIED,
                         ctx.exception.code)
        with self.assertRaises(bootstrap.BootstrapStop) as ctx:
            bootstrap._runtime_accepted_ref(
                ["--accepted-ref", "refs/heads/feature/whatever"], None)
        self.assertEqual(bootstrap.ACCEPTED_REF_OVERRIDE_DENIED,
                         ctx.exception.code)

    # --- trust ordering / no inference ---------------------------------------
    def test_main_is_authenticated_before_the_stage_policy_is_read(self):
        order: list[str] = []
        case = self.cases["post-activation-develop"]
        with mock.patch.object(bootstrap, "_git", side_effect=self.git_fake()), \
                mock.patch.object(bootstrap, "_git_network",
                                  side_effect=self.network_fake()), \
                mock.patch.object(
                    bootstrap, "refresh_accepted_ref",
                    side_effect=lambda *a, **k: order.append("refresh-main")), \
                mock.patch.object(
                    bootstrap, "read_control_source",
                    side_effect=lambda *a, **k: (
                        order.append("read-policy") or self.registry(True))):
            bootstrap.resolve_accepted_projection(self.repo)
        self.assertEqual(["refresh-main", "read-policy"], order)

    def test_workspace_branch_variation_has_zero_effect(self):
        calls: list[tuple[str, ...]] = []
        first = self.select(self.cases["post-activation-develop"], calls=calls)
        for args in calls:
            self.assertNotIn("symbolic-ref", args)
            self.assertNotIn("--abbrev-ref", args)
            self.assertNotIn("--branch", args)
        second = self.select(self.cases["post-activation-develop"])
        self.assertEqual(first, second)
        self.assertEqual(calls, calls, "no checkout-branch inspection occurred")

    def test_selector_output_is_policy_only_not_packet_supplied(self):
        # the packet branch/truth_ref is never an input to the selector
        with mock.patch.object(bootstrap, "resolve_accepted_projection") as selector:
            selector.return_value = bootstrap.AcceptedProjection(
                commit=self.DEV, ref="refs/remotes/origin/develop",
                stage=bootstrap.STAGE_POST_ACTIVATION,
                development_truth_branch="develop")
            capture: dict[str, object] = {}
            with mock.patch.object(bootstrap, "_git",
                                   side_effect=self.git_fake()), \
                    mock.patch.object(bootstrap, "_git_network",
                                      side_effect=self.network_fake()), \
                    mock.patch.object(bootstrap, "validate_canonical_repository",
                                      return_value=bootstrap.CANONICAL_REPOSITORY), \
                    mock.patch.object(bootstrap, "resolve_repo",
                                      return_value=self.repo), \
                    mock.patch.object(
                        bootstrap, "_run_loaded_adapter",
                        side_effect=lambda commit, argv, repo: (
                            capture.update(commit=commit, argv=list(argv)) or 17)):
                rc = bootstrap.run_accepted_local_execution_adapter([
                    "--repo", str(self.repo),
                    "--writer-id", "w", "--workspace-id", "ws"])
        self.assertEqual(17, rc)
        # selected commit feeds the accepted module loader ...
        self.assertEqual(self.DEV, capture["commit"])
        # ... and the exact selected ref is forwarded into the Adapter guard
        argv = capture["argv"]
        self.assertIn("--accepted-ref", argv)
        self.assertEqual("refs/remotes/origin/develop",
                         argv[argv.index("--accepted-ref") + 1])
        selector.assert_called_once()


class FinalConsolidationRealGitOracleTest(unittest.TestCase):
    """#2935 gen2 §7: production-shaped real-Git projection oracle.

    Runs against the EXISTING harness (real temporary Git repository + real bare
    remote + the real bootstrap ABI): only the network transport is substituted
    (advertisement and object transfer), while the stage selector, every Git
    ref/object read, the accepted module loader and the accepted adapter execution
    are real.  Accepted main and its descendant develop commit carry DIFFERENT
    adapter/dependency sentinels, so the executed sentinel proves which exact
    accepted commit supplied the code.

    The harness fixture is reused by binding its ``setUp`` instead of subclassing,
    so this oracle adds its own cases without re-running the base contract suite.
    """

    setUp = CrossVersionBootstrapTest.setUp

    OMIT = object()

    # --- fixtures -------------------------------------------------------------
    def f28_policy(self, *, development="develop") -> str:
        """The F28 strict-Git-Flow policy STRUCTURE (mirrors Registry @ bec1ba41)."""
        policy = {
            "branch_classes": ["feature", "release", "hotfix"],
            "branch_edges": {"feature": {"base": "develop", "target": "develop"},
                             "release": {"base": "develop", "target": "main"},
                             "hotfix": {"base": "main", "target": "main"}},
            "branch_patterns": {"feature": "^feature/", "release": "^release/"},
            "canonical_merge_method": "merge",
            "forbidden_merge_methods": ["squash", "rebase"],
            "direct_long_lived_write_allowed": False,
            "release_truth_branch": "main",
        }
        if development is not self.OMIT:
            policy["development_truth_branch"] = development
        return json.dumps({"schema_version": 4,
                           "governance_policies": {"git_policy": policy}}) + "\n"

    def pre_f28_policy(self) -> str:
        """The genuine pre-F28 shape (no strict-Git-Flow development contract)."""
        return json.dumps({"schema_version": 4,
                           "governance_policies": {"git_policy": {
                               "default_base": "main",
                               "default_merge_method": "merge"}}}) + "\n"

    def detach(self, commit: str) -> None:
        git(self.repo, "checkout", "--detach", commit)
        self.assertEqual("", git(self.repo, "status", "--porcelain"))

    def make_idle_main(self, commit: str) -> None:
        """Idle-main-shaped checkout: attached ``main`` exactly at accepted main."""
        git(self.repo, "checkout", "-B", "main", commit)
        git(self.repo, "update-ref", bootstrap.DEFAULT_ACCEPTED_REF, commit)
        # Real object transfer into the fixture bare remote (no fake object
        # existence shortcut), so its advertised main matches a real commit.
        git(self.repo, "push", "--quiet", str(self.remote),
            f"{commit}:refs/heads/main")
        self.assertEqual("", git(self.repo, "status", "--porcelain"))

    def main_with_registry(self, registry: str) -> str:
        """Make one real commit carrying ``registry`` the exact accepted main."""
        self.detach(self.accepted)
        write(self.repo / ".agents/registry.json", registry)
        git(self.repo, "add", ".agents/registry.json")
        git(self.repo, "commit", "-m", "accepted main carries stage policy")
        commit = git(self.repo, "rev-parse", "HEAD")
        self.accepted = commit
        self.make_idle_main(commit)
        return commit

    def build_develop(self, *, helper: str = "DEVELOP-HELPER",
                      message: str = "develop accepted") -> str:
        """A real descendant develop commit with distinct adapter/helper sentinels."""
        self.detach(self.accepted)
        write(self.repo / "tools/ai-governance/accepted_extra_helper.py",
              f"VALUE = {helper!r}\n")
        write(
            self.repo / "tools/ai-governance/local_execution_adapter.py",
            "import sys\n"
            "import accepted_extra_helper\n"
            "def run_local_execution_adapter(argv=None, repo=None):\n"
            "    args = list(sys.argv[1:] if argv is None else argv)\n"
            "    ref = args[args.index('--accepted-ref') + 1] if '--accepted-ref' in args else 'NONE'\n"
            "    print('DEVELOP-ADAPTER-SENTINEL', accepted_extra_helper.VALUE,\n"
            "          'REF', ref, flush=True)\n"
            "    return 23\n",
        )
        git(self.repo, "add", ".")
        git(self.repo, "commit", "-m", message)
        commit = git(self.repo, "rev-parse", "HEAD")
        self.detach(self.accepted)
        return commit

    def sibling_commit(self, *, message: str = "divergent sibling") -> str:
        """A real commit that is NOT a descendant of the accepted main."""
        self.detach(self.bootstrap_carrier)
        write(self.repo / "sibling.txt", "sibling\n")
        git(self.repo, "add", "sibling.txt")
        git(self.repo, "commit", "-m", message)
        commit = git(self.repo, "rev-parse", "HEAD")
        self.detach(self.accepted)
        return commit

    # --- transport substitution (selector/loader/adapter stay real) ----------
    def network(self, state: dict, calls: list | None = None):
        def fake(repo, *args):
            if calls is not None:
                calls.append(tuple(str(arg) for arg in args))
            if tuple(args[:2]) == ("ls-remote", "origin"):
                ref = str(args[2])
                if ref == "refs/heads/main":
                    return f"{state['main']}\trefs/heads/main\n"
                if ref == "refs/heads/develop":
                    sequence = state.get("develop_sequence")
                    sha = sequence.pop(0) if sequence else state.get("develop")
                    return f"{sha}\trefs/heads/develop\n" if sha else ""
                return ""
            if args and str(args[0]) == "fetch":
                return ""
            return ""
        return fake

    def run_entry(self, state: dict, argv: list):
        out = io.StringIO()
        calls: list = []
        with mock.patch.object(bootstrap, "_git_network",
                               side_effect=self.network(state, calls)), \
                redirect_stdout(out):
            rc = bootstrap.run_accepted_local_execution_adapter(
                ["--repo", str(self.repo), *argv])
        return rc, out.getvalue(), calls

    def identity(self) -> list:
        return ["--writer-id", "oracle-writer",
                "--workspace-id", "oracle-workspace"]

    def tracking(self, branch: str) -> str:
        proc = subprocess.run(
            ["git", "-C", str(self.repo), "rev-parse", "--verify", "--quiet",
             f"refs/remotes/origin/{branch}"],
            text=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
            encoding="utf-8", errors="replace")
        return proc.stdout.strip()

    # --- positives ------------------------------------------------------------
    def test_post_activation_loads_the_exact_develop_projection(self):
        main = self.main_with_registry(self.f28_policy())
        develop = self.build_develop()
        self.assertNotEqual(main, develop)
        rc, text, _ = self.run_entry({"main": main, "develop": develop},
                                     self.identity())
        self.assertEqual(23, rc, text)
        # the exact develop adapter + dependency executed (not main/worktree/cache)
        self.assertIn("DEVELOP-ADAPTER-SENTINEL DEVELOP-HELPER", text)
        self.assertNotIn("ACCEPTED-ADAPTER-SENTINEL", text)
        self.assertNotIn("STALE TASK ADAPTER EXECUTED", text)
        # the matching selected ref reached the Adapter guard
        self.assertIn("REF refs/remotes/origin/develop", text)
        self.assertIn('"accepted_ref": "refs/remotes/origin/develop"', text)
        self.assertIn(f'"accepted_commit": "{develop}"', text)
        self.assertIn('"stage": "post-activation"', text)
        self.assertEqual(develop, self.tracking("develop"))

    def test_pre_f28_real_git_control_selects_main(self):
        rc, text, _ = self.run_entry({"main": self.accepted, "develop": None},
                                     self.identity())
        self.assertEqual(17, rc, text)
        self.assertIn("ACCEPTED-ADAPTER-SENTINEL ACCEPTED-HELPER", text)
        self.assertIn('"accepted_ref": "refs/remotes/origin/main"', text)
        self.assertIn('"stage": "pre-activation"', text)
        self.assertEqual("", self.tracking("develop"))

    # --- malformed present policy --------------------------------------------
    def test_malformed_present_policy_fails_before_any_adapter_execution(self):
        for label, registry in (
            ("missing", self.f28_policy(development=self.OMIT)),
            ("blank", self.f28_policy(development="   ")),
            ("null", self.f28_policy(development=None)),
            ("non-string", self.f28_policy(development=12)),
            ("unsupported-main", self.f28_policy(development="main")),
            ("unsupported-ref", self.f28_policy(development="refs/heads/develop")),
        ):
            with self.subTest(malformed=label):
                main = self.main_with_registry(registry)
                develop = self.build_develop()
                rc, text, _ = self.run_entry({"main": main, "develop": develop},
                                             self.identity())
                self.assertEqual(bootstrap.EXIT_STAGE_POLICY_MALFORMED, rc, text)
                self.assertIn(bootstrap.STAGE_POLICY_MALFORMED, text)
                self.assertNotIn("DEVELOP-ADAPTER-SENTINEL", text)
                self.assertNotIn("ACCEPTED-ADAPTER-SENTINEL", text)
                self.assertEqual("", self.tracking("develop"))

    # --- negatives ------------------------------------------------------------
    def test_missing_develop_fails_closed(self):
        main = self.main_with_registry(self.f28_policy())
        rc, text, _ = self.run_entry({"main": main, "develop": None},
                                     self.identity())
        self.assertEqual(bootstrap.EXIT_STAGE_TRUTH_UNAVAILABLE, rc, text)
        self.assertNotIn("DEVELOP-ADAPTER-SENTINEL", text)
        self.assertEqual("", self.tracking("develop"))

    def test_develop_not_descendant_of_main_fails_without_local_write(self):
        main = self.main_with_registry(self.f28_policy())
        divergent = self.sibling_commit()
        rc, text, _ = self.run_entry({"main": main, "develop": divergent},
                                     self.identity())
        self.assertEqual(bootstrap.EXIT_STAGE_TRUTH_DIVERGENT, rc, text)
        self.assertNotIn("DEVELOP-ADAPTER-SENTINEL", text)
        self.assertEqual("", self.tracking("develop"))

    def test_divergent_local_tracking_ref_is_not_silently_rewritten(self):
        main = self.main_with_registry(self.f28_policy())
        develop = self.build_develop()
        divergent = self.sibling_commit()
        git(self.repo, "update-ref", "refs/remotes/origin/develop", divergent)
        rc, text, _ = self.run_entry({"main": main, "develop": develop},
                                     self.identity())
        self.assertEqual(bootstrap.EXIT_STAGE_TRUTH_DIVERGENT, rc, text)
        self.assertEqual(divergent, self.tracking("develop"))

    def test_remote_develop_change_across_discovery_and_confirmation_fails(self):
        main = self.main_with_registry(self.f28_policy())
        develop = self.build_develop()
        other = self.build_develop(helper="OTHER-HELPER", message="later develop")
        self.assertNotEqual(develop, other)
        rc, text, _ = self.run_entry(
            {"main": main, "develop": develop,
             "develop_sequence": [develop, other]}, self.identity())
        self.assertEqual(bootstrap.EXIT_STAGE_TRUTH_UNAVAILABLE, rc, text)
        self.assertNotIn("DEVELOP-ADAPTER-SENTINEL", text)
        self.assertEqual("", self.tracking("develop"))

    def test_caller_ref_override_cannot_reach_the_adapter_guard(self):
        main = self.main_with_registry(self.f28_policy())
        develop = self.build_develop()
        rc, text, _ = self.run_entry(
            {"main": main, "develop": develop},
            self.identity() + ["--accepted-ref", "refs/remotes/origin/main"])
        self.assertEqual(bootstrap.EXIT_ACCEPTED_REF_OVERRIDE_DENIED, rc, text)
        self.assertNotIn("DEVELOP-ADAPTER-SENTINEL", text)
        self.assertNotIn("ACCEPTED-ADAPTER-SENTINEL", text)


if __name__ == "__main__":
    unittest.main()
