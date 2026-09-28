from __future__ import annotations

import types
from pathlib import Path
from unittest import mock

import pytest

import executor_host_launcher as host


DISPATCH = "a" * 32
LEASE = "b" * 32
COMMIT = "c" * 40


def _assignment():
    packet = {
        "packet_id": "p",
        "issue": 2776,
        "pr": 2938,
        "repository": "skawu/huayan",
        "work_goal_id": "WG",
        "package_id": "PKG",
        "dispatch_id": DISPATCH,
        "round": 1,
        "writer_id": "writer-a",
        "workspace_id": "workspace-a",
        "lease_id": LEASE,
        "branch": "feature/demo",
        "expected_remote_head": "d" * 40,
        "accepted_control_plane_commit": COMMIT,
        "assignment_generation": 7,
    }
    return host.od.ExecutorAssignment(
        packet=packet, carrier=2938,
        source="pr:2938#assignment-generation-7", assignment_generation=7,
    )


def _launch(tmp_path: Path):
    return host.HostLaunch(
        repository_root=tmp_path,
        repository="skawu/huayan",
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id="e" * 32,
        lease_id=LEASE,
        assignment=_assignment(),
        accepted_commit=COMMIT,
        runtime_root=tmp_path / ".huayan/ads-runtime" / ("e" * 32),
        accepted_python_root=tmp_path / "accepted",
        broker_path=tmp_path / "accepted/executor_host_broker.py",
    )


def _result(rc=0, *, stalled=False, timed_out=False, classification="EXITED"):
    return types.SimpleNamespace(
        rc=rc, stalled=stalled, timed_out=timed_out,
        classification=classification,
    )


def test_generated_runtime_path_requires_ignore_and_untracked_proofs(tmp_path):
    calls = []

    def fake(argv, root, timeout=30.0):
        calls.append(tuple(argv))
        if argv[1] == "check-ignore":
            return _result(0)
        if argv[1] == "ls-files":
            return _result(1)
        raise AssertionError(argv)

    with mock.patch.object(host, "_git_result", side_effect=fake):
        host._require_generated_path_safety(tmp_path)
    assert sum(1 for call in calls if call[1] == "check-ignore") == 1
    assert sum(1 for call in calls if call[1] == "ls-files") == 1
    assert all(".huayan/ads-runtime/.ads-host-probe" in call for call in calls)


def test_tracked_generated_path_is_refused(tmp_path):
    def fake(argv, root, timeout=30.0):
        return _result(0)

    with mock.patch.object(host, "_git_result", side_effect=fake):
        with pytest.raises(host.HostLaunchError) as exc:
            host._require_generated_path_safety(tmp_path)
    assert exc.value.code == host.HOST_WORKSPACE_REFUSED
    assert "tracked" in exc.value.detail


def test_durable_terminal_wins_even_if_child_later_stalls(tmp_path):
    terminal = {"result_id": "r1", "status": "waiting-review"}
    with mock.patch.object(host, "prepare_host", return_value=_launch(tmp_path)), \
         mock.patch.object(host, "_terminal_readback", return_value=terminal):
        rc = host.run_executor_host(
            ["--writer-id", "writer-a", "--workspace-id", "workspace-a"],
            child_runner=lambda launch: _result(
                137, stalled=True, classification="STALLED"
            ),
        )
    assert rc == 0


def test_stall_without_terminal_is_recovery_blocking(tmp_path):
    blocked = host.HostLaunchError(
        host.HOST_EXIT_WITHOUT_TERMINAL,
        "exact ownership retained",
    )
    with mock.patch.object(host, "prepare_host", return_value=_launch(tmp_path)), \
         mock.patch.object(host, "_terminal_readback", side_effect=blocked):
        with pytest.raises(host.HostLaunchError) as exc:
            host.run_executor_host(
                ["--writer-id", "writer-a", "--workspace-id", "workspace-a"],
                child_runner=lambda launch: _result(
                    137, stalled=True, classification="STALLED"
                ),
            )
    assert exc.value.code == host.HOST_CHILD_BLOCKED
    assert "ownership is retained" in exc.value.detail


def test_agent_source_has_exact_ads_allowlist_and_mutation_denies():
    source = (
        Path(__file__).resolve().parents[3]
        / ".agents/adapters/opencode/agents/huayan-executor.md"
    ).read_text(encoding="utf-8")
    assert "ads_*" not in source
    for name in ("ads_context", "ads_edit", "ads_run", "ads_terminal"):
        assert f"{name}: allow" in source
    for name in (
        "edit", "write", "apply_patch", "bash", "external_directory",
        "task", "question", "skill", "lsp",
    ):
        assert f"{name}: deny" in source
    for forbidden in ("skill: allow", "lsp: allow", "task: allow", "bash: allow"):
        assert forbidden not in source
