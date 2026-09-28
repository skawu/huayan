from __future__ import annotations

import json
import os
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

import executor_host_launcher as host


WRITER = "owner-maint-writer"
WORKSPACE = "owner-maint-workspace"
RUNTIME = "e" * 32
LEASE = "b" * 32
DISPATCH = "a" * 32
COMMIT = "c" * 40
START_HEAD = "d" * 40
MODEL = "openai/owner-maint-fixture"
ACCEPTED_ROOT = "# accepted owner-maintenance fixture\n"


def _assignment():
    packet = {
        "schema": "huayan-local-execution-packet/v1",
        "packet_id": "owner-maint-fixture",
        "issue": 2776,
        "pr": 2950,
        "repository": "skawu/huayan",
        "work_goal_id": "ADS-AVAILABILITY-MAINTENANCE",
        "package_id": "A0-A3-MAINTENANCE",
        "dispatch_id": DISPATCH,
        "round": 1,
        "writer_id": WRITER,
        "workspace_id": WORKSPACE,
        "lease_id": LEASE,
        "branch": "hotfix/2776-ads-availability-host-contract",
        "expected_remote_head": START_HEAD,
        "accepted_control_plane_commit": COMMIT,
        "assignment_generation": 1,
        "allowed_files": ["tools/ai-governance/**"],
        "allowed_maintained_tools": [],
        "allow_commit": False,
        "allow_push": False,
        "wall_deadline_seconds": 20,
    }
    return host.od.ExecutorAssignment(
        packet=packet,
        carrier=2950,
        source="fixture:owner-maintenance",
        assignment_generation=1,
    )


def _runtime_dirs(runtime_root: Path) -> None:
    for relative in (
        "tmp",
        "logs",
        "evidence",
        "host/accepted-ai-governance",
        "opencode-xdg/data",
        "opencode-xdg/cache",
        "opencode-xdg/config/opencode",
        "opencode-xdg/state",
    ):
        (runtime_root / relative).mkdir(parents=True, exist_ok=True)


def _write_fixture_commands(repo: Path, home: Path) -> None:
    debug = repo / "debug"
    run = repo / "run"
    debug.write_text(
        "\n".join([
            "from __future__ import annotations",
            "import os",
            "from pathlib import Path",
            f"HOME = {str(home)!r}",
            "data = Path(os.environ['XDG_DATA_HOME']) / 'opencode'",
            "cache = Path(os.environ['XDG_CACHE_HOME']) / 'opencode'",
            "config = Path(os.environ['XDG_CONFIG_HOME']) / 'opencode'",
            "state = Path(os.environ['XDG_STATE_HOME']) / 'opencode'",
            "tmp = Path(os.environ['TMP']) / 'opencode'",
            "paths = {",
            "    'home': HOME,",
            "    'data': str(data),",
            "    'bin': str(cache / 'bin'),",
            "    'log': str(data / 'log'),",
            "    'repos': str(data / 'repos'),",
            "    'cache': str(cache),",
            "    'config': str(config),",
            "    'state': str(state),",
            "    'tmp': str(tmp),",
            "}",
            "for key in ('home','data','bin','log','repos','cache','config','state','tmp'):",
            "    print(f'{key} {paths[key]}', flush=True)",
            "",
        ]),
        encoding="utf-8",
    )
    run.write_text(
        "\n".join([
            "from __future__ import annotations",
            "import json",
            "import os",
            "import sys",
            "from pathlib import Path",
            "target = Path(os.environ['TMP']) / 'owner-maintenance-fixture-session.json'",
            "target.parent.mkdir(parents=True, exist_ok=True)",
            "target.write_text(json.dumps({",
            "    'cwd': os.getcwd(),",
            "    'argv': sys.argv[1:],",
            "    'runtime_instance_id': os.environ.get('HUAYAN_ADS_RUNTIME_INSTANCE_ID'),",
            "}, sort_keys=True) + '\\n', encoding='utf-8')",
            "print(json.dumps({'fixture_host': 'rc0-no-terminal'}, sort_keys=True), flush=True)",
            "",
        ]),
        encoding="utf-8",
    )


def _snapshot_files(root: Path) -> set[str]:
    return {
        path.relative_to(root).as_posix()
        for path in root.rglob("*")
        if path.is_file()
    }


def _launch(repo: Path, home: Path) -> host.HostLaunch:
    runtime_root = repo / ".huayan" / "ads-runtime" / RUNTIME
    _runtime_dirs(runtime_root)
    accepted_python_root = runtime_root / "host" / "accepted-ai-governance"
    config_root = runtime_root / "opencode-xdg" / "config" / "opencode"
    (config_root / "AGENTS.md").write_text(ACCEPTED_ROOT, encoding="utf-8")
    return host.HostLaunch(
        repository_root=repo,
        repository="skawu/huayan",
        writer_id=WRITER,
        workspace_id=WORKSPACE,
        runtime_instance_id=RUNTIME,
        lease_id=LEASE,
        assignment=_assignment(),
        accepted_commit=COMMIT,
        runtime_root=runtime_root,
        accepted_python_root=accepted_python_root,
        broker_path=accepted_python_root / "executor_host_broker.py",
        opencode_executable=sys.executable,
        opencode_model=MODEL,
        opencode_auth_content=None,
        opencode_home=str(home),
        opencode_managed_candidates=(),
    )


class OwnerMaintenanceHostProofTest(unittest.TestCase):
    def test_fake_host_session_is_contained_and_rc0_is_nonterminal(self):
        with tempfile.TemporaryDirectory() as raw_tmp:
            tmp_root = Path(raw_tmp).resolve()
            repo = tmp_root / "repo"
            sibling = tmp_root / "caller"
            home = tmp_root / "home"
            for path in (repo, sibling, home):
                path.mkdir()
            (repo / ".git").mkdir()
            _write_fixture_commands(repo, home)
            launch = _launch(repo, home)

            host.ownership.acquire_ownership(
                repo,
                writer_id=WRITER,
                workspace_id=WORKSPACE,
                runtime_instance_id=RUNTIME,
                lease_id=LEASE,
            )

            before = _snapshot_files(tmp_root)
            result_reads: list[list[str]] = []

            def no_result_reader(command, label):
                del label
                result_reads.append(list(command))
                return []

            def accepted_source(_root, _commit, path):
                if path == host._ROOT_INSTRUCTIONS_SOURCE:
                    return ACCEPTED_ROOT
                raise AssertionError(path)

            previous_cwd = Path.cwd()
            os.chdir(sibling)
            try:
                with mock.patch.object(host, "prepare_host", return_value=launch), \
                     mock.patch.object(
                         host.accepted_bootstrap,
                         "read_control_source",
                         side_effect=accepted_source,
                     ), \
                     mock.patch.object(
                         host, "_opencode_version", return_value="fixture-1"
                     ):
                    with self.assertRaises(host.HostLaunchError) as caught:
                        host.run_executor_host(
                            [
                                "--repo", str(repo),
                                "--writer-id", WRITER,
                                "--workspace-id", WORKSPACE,
                            ],
                            gh_json=no_result_reader,
                        )
            finally:
                os.chdir(previous_cwd)

            self.assertEqual(host.HOST_EXIT_WITHOUT_TERMINAL, caught.exception.code)

            marker = (
                launch.runtime_root
                / "tmp"
                / "owner-maintenance-fixture-session.json"
            )
            session = json.loads(marker.read_text(encoding="utf-8"))
            self.assertEqual(repo.resolve(), Path(session["cwd"]).resolve())
            self.assertEqual(RUNTIME, session["runtime_instance_id"])
            argv_text = " ".join(session["argv"])
            for forbidden in ("#2776", "#2950", LEASE, DISPATCH, START_HEAD):
                self.assertNotIn(forbidden, argv_text)

            inventory = json.loads(
                (launch.runtime_root / "evidence" / "opencode-path-inventory.json")
                .read_text(encoding="utf-8")
            )
            self.assertTrue(inventory["all_mutable_paths_runtime_contained"])
            self.assertEqual(RUNTIME, inventory["runtime_instance_id"])
            self.assertTrue(inventory["accepted_root_instructions_exact"])

            after = _snapshot_files(tmp_root)
            created = after - before
            runtime_prefix = (
                repo.relative_to(tmp_root)
                / ".huayan"
                / "ads-runtime"
                / RUNTIME
            ).as_posix() + "/"
            self.assertTrue(created)
            self.assertTrue(
                all(path.startswith(runtime_prefix) for path in created),
                sorted(created),
            )

            live = host.ownership.read_ownership(repo)
            self.assertIsNotNone(live)
            self.assertEqual(RUNTIME, live.runtime_instance_id)
            self.assertTrue(result_reads)
            self.assertFalse(any(
                any(str(item).startswith("body=") for item in command)
                for command in result_reads
            ))

            with self.assertRaises(
                host.ownership.WorkspaceOwnershipError
            ) as duplicate:
                host.ownership.acquire_ownership(
                    repo,
                    writer_id=WRITER,
                    workspace_id=WORKSPACE,
                    runtime_instance_id="f" * 32,
                    lease_id=LEASE,
                )
            self.assertEqual(
                host.ownership.WORKSPACE_OWNERSHIP_HELD,
                duplicate.exception.code,
            )


if __name__ == "__main__":
    unittest.main()
