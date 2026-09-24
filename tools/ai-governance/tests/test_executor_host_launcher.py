from __future__ import annotations

import types
from pathlib import Path
from unittest import mock

import pytest

import executor_host_launcher as host


DISPATCH = "a" * 32
LEASE = "b" * 32
COMMIT = "c" * 40


def assignment(**over):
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
    packet.update(over)
    return host.od.ExecutorAssignment(
        packet=packet, carrier=int(packet["pr"]),
        source="pr:2938#assignment-generation-7", assignment_generation=7,
    )


def launch(tmp_path: Path):
    return host.HostLaunch(
        repository_root=tmp_path,
        repository="skawu/huayan",
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id="e" * 32,
        lease_id=LEASE,
        assignment=assignment(),
        accepted_commit=COMMIT,
        runtime_root=tmp_path / ".huayan/ads-runtime" / ("e" * 32),
        accepted_python_root=tmp_path / "accepted",
        broker_path=tmp_path / "accepted/executor_host_broker.py",
    )


def test_generic_host_cli_rejects_task_and_epoch_pointers_before_prepare():
    with mock.patch.object(host, "prepare_host") as prepare:
        with pytest.raises(host.HostLaunchError) as exc:
            host.run_executor_host([
                "--writer-id", "writer-a",
                "--workspace-id", "workspace-a",
                "--lease-id", LEASE,
            ])
    assert exc.value.code == host.HOST_CONTEXT_INVALID
    prepare.assert_not_called()


def test_assignment_control_plane_must_equal_exact_running_projection():
    with pytest.raises(host.HostLaunchError) as exc:
        host._require_assignment_control_plane(
            assignment(accepted_control_plane_commit="f" * 40), COMMIT
        )
    assert exc.value.code == host.HOST_CONTROL_PLANE_STALE


def test_opencode_command_is_private_standalone_generic_and_has_no_task_pointer(tmp_path):
    argv = host._opencode_argv(tmp_path)
    assert argv[:2] == ["opencode", "run"]
    assert "--standalone" in argv
    assert argv[argv.index("--dir") + 1] == str(tmp_path)
    assert argv[argv.index("--agent") + 1] == "huayan-executor"
    prompt = argv[-1]
    for leaked in ("#2776", "#2938", LEASE, DISPATCH):
        assert leaked not in prompt


def test_runtime_root_is_project_local(tmp_path):
    runtime, accepted = host._runtime_paths(tmp_path, "e" * 32)
    assert runtime == (
        tmp_path / ".huayan" / "ads-runtime" / ("e" * 32)
    ).resolve()
    assert accepted.is_dir()
    for part in ("tmp", "logs", "evidence", "host"):
        assert (runtime / part).is_dir()


def test_existing_unmanaged_opencode_file_fails_closed(tmp_path):
    target = tmp_path / ".opencode/opencode.json"
    target.parent.mkdir(parents=True)
    target.write_text("{}", encoding="utf-8")
    with pytest.raises(host.HostLaunchError) as exc:
        host._inventory_opencode(
            tmp_path,
            {
                host._AGENT_TARGET: host._AGENT_MARKER,
                host._TOOL_TARGET: host._TOOL_MARKER,
            },
        )
    assert exc.value.code == host.HOST_OPENCODE_REFUSED


def test_child_rc_zero_with_exact_fence_still_held_is_not_terminal(tmp_path):
    current = types.SimpleNamespace(
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id="e" * 32,
        lease_id=LEASE,
    )
    with mock.patch.object(host.ownership, "read_ownership", return_value=current):
        with pytest.raises(host.HostLaunchError) as exc:
            host._terminal_readback(launch(tmp_path), gh_json=lambda *_: None)
    assert exc.value.code == host.HOST_EXIT_WITHOUT_TERMINAL


def test_terminal_requires_current_dispatch_result_after_fence_release(tmp_path):
    with mock.patch.object(host.ownership, "read_ownership", return_value=None), \
         mock.patch.object(host.result_v2, "fetch_comments", return_value=[]):
        with pytest.raises(host.HostLaunchError) as exc:
            host._terminal_readback(launch(tmp_path), gh_json=lambda *_: [])
    assert exc.value.code == host.HOST_TERMINAL_READBACK_REFUSED


def test_terminal_result_after_release_is_accepted(tmp_path):
    result = host.result_v2.build_result(
        issue=2776,
        work_goal_id="WG",
        package_id="PKG",
        dispatch_id=DISPATCH,
        status=host.result_v2.STATUS_BLOCKED,
        round=1,
        agent_id="e" * 32,
        evidence={"host-terminal-summary": "blocked for test"},
        required_evidence=(),
        question_or_action="blocked for test",
        recommended_next_action="Owner action",
    )
    comments = [{"id": 1, "body": host.result_v2.render_result(result)}]
    with mock.patch.object(host.ownership, "read_ownership", return_value=None), \
         mock.patch.object(host.result_v2, "fetch_comments", return_value=comments):
        selected = host._terminal_readback(
            launch(tmp_path), gh_json=lambda *_: []
        )
    assert selected["result_id"] == result["result_id"]


def test_host_env_binds_runtime_and_strips_old_epoch_state(tmp_path, monkeypatch):
    monkeypatch.setenv("HUAYAN_LOCAL_LEASE_ID", "old")
    monkeypatch.setenv("HUAYAN_LOCAL_ASSIGNMENT_GENERATION", "9")
    monkeypatch.setenv("HUAYAN_LOCAL_EXECUTION_PACKET_FILE", "stale")
    env = host._host_env(launch(tmp_path))
    assert env["HUAYAN_ADS_REPO_ROOT"] == str(tmp_path)
    assert env["HUAYAN_ADS_EXECUTOR_PROFILE"] == "EXECUTOR.DEVELOPER"
    assert env["HUAYAN_ADS_RUNTIME_INSTANCE_ID"] == "e" * 32
    assert env["HUAYAN_ADS_LEASE_ID"] == LEASE
    assert "HUAYAN_LOCAL_LEASE_ID" not in env
    assert "HUAYAN_LOCAL_ASSIGNMENT_GENERATION" not in env
    assert "HUAYAN_LOCAL_EXECUTION_PACKET_FILE" not in env
