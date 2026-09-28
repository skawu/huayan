from __future__ import annotations

from pathlib import Path
from unittest import mock

import pytest

import executor_host_launcher as host


DISPATCH = "a" * 32
LEASE = "b" * 32
COMMIT = "c" * 40
RUNTIME = "e" * 32
FOREIGN_RUNTIME = "f" * 32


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
        packet=packet,
        carrier=2938,
        source="pr:2938#assignment-generation-7",
        assignment_generation=7,
    )


def _launch(tmp_path: Path):
    return host.HostLaunch(
        repository_root=tmp_path,
        repository="skawu/huayan",
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id=RUNTIME,
        lease_id=LEASE,
        assignment=_assignment(),
        accepted_commit=COMMIT,
        runtime_root=tmp_path / ".huayan/ads-runtime" / RUNTIME,
        accepted_python_root=tmp_path / "accepted",
        broker_path=tmp_path / "accepted/executor_host_broker.py",
    )


def test_exact_owner_cannot_accept_foreign_runtime_result(tmp_path):
    (tmp_path / ".git").mkdir()
    host.ownership.acquire_ownership(
        tmp_path,
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id=RUNTIME,
        lease_id=LEASE,
    )
    result = host.result_v2.build_result(
        issue=2776,
        work_goal_id="WG",
        package_id="PKG",
        dispatch_id=DISPATCH,
        status=host.result_v2.STATUS_BLOCKED,
        round=1,
        agent_id=FOREIGN_RUNTIME,
        evidence={"host-terminal-summary": "foreign runtime"},
        required_evidence=(),
        question_or_action="foreign runtime",
        recommended_next_action="Owner action",
    )
    comments = [{"id": 1, "body": host.result_v2.render_result(result)}]
    with mock.patch.object(host.result_v2, "fetch_comments", return_value=comments):
        with pytest.raises(host.HostLaunchError) as exc:
            host._terminal_readback(_launch(tmp_path), gh_json=lambda *_: [])
    assert exc.value.code == host.HOST_TERMINAL_READBACK_REFUSED
    assert "foreign runtime_instance_id" in exc.value.detail
    live = host.ownership.read_ownership(tmp_path)
    assert live is not None
    assert live.runtime_instance_id == RUNTIME
