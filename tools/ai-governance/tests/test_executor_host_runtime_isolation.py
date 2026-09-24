from __future__ import annotations

import json
import types
from pathlib import Path
from unittest import mock

import pytest

import executor_host_launcher as host


RUNTIME = "e" * 32
LEASE = "b" * 32
COMMIT = "c" * 40


def _assignment(**over):
    packet = {
        "packet_id": "p",
        "issue": 2776,
        "pr": 2938,
        "repository": "skawu/huayan",
        "work_goal_id": "WG",
        "package_id": "PKG",
        "dispatch_id": "a" * 32,
        "round": 1,
        "writer_id": "writer-a",
        "workspace_id": "workspace-a",
        "lease_id": LEASE,
        "branch": "feature/demo",
        "expected_remote_head": "d" * 40,
        "accepted_control_plane_commit": COMMIT,
        "assignment_generation": 7,
        "wall_deadline_seconds": 91,
    }
    packet.update(over)
    return host.od.ExecutorAssignment(
        packet=packet,
        carrier=2938,
        source="pr:2938#assignment-generation-7",
        assignment_generation=7,
    )


def _launch(tmp_path: Path, **packet_over):
    runtime_root = tmp_path / ".huayan" / "ads-runtime" / RUNTIME
    for relative in (
        "tmp", "logs", "evidence", "host",
        "opencode-xdg/data", "opencode-xdg/cache",
        "opencode-xdg/config", "opencode-xdg/state",
    ):
        (runtime_root / relative).mkdir(parents=True, exist_ok=True)
    return host.HostLaunch(
        repository_root=tmp_path,
        repository="skawu/huayan",
        writer_id="writer-a",
        workspace_id="workspace-a",
        runtime_instance_id=RUNTIME,
        lease_id=LEASE,
        assignment=_assignment(**packet_over),
        accepted_commit=COMMIT,
        runtime_root=runtime_root,
        accepted_python_root=runtime_root / "host" / "accepted-ai-governance",
        broker_path=runtime_root / "host" / "accepted-ai-governance" / "executor_host_broker.py",
    )


def test_host_env_isolates_all_xdg_and_db_paths(tmp_path, monkeypatch):
    monkeypatch.setenv("XDG_DATA_HOME", str(tmp_path / "foreign-data"))
    monkeypatch.setenv("XDG_CACHE_HOME", str(tmp_path / "foreign-cache"))
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path / "foreign-config"))
    monkeypatch.setenv("XDG_STATE_HOME", str(tmp_path / "foreign-state"))
    monkeypatch.setenv("OPENCODE_CONFIG", "foreign.json")
    monkeypatch.setenv("OPENCODE_CONFIG_DIR", "foreign-dir")
    monkeypatch.setenv("OPENCODE_PERMISSION", '{"*":"allow"}')

    launch = _launch(tmp_path)
    env = host._host_env(launch)
    xdg = launch.runtime_root / "opencode-xdg"
    assert env["XDG_DATA_HOME"] == str(xdg / "data")
    assert env["XDG_CACHE_HOME"] == str(xdg / "cache")
    assert env["XDG_CONFIG_HOME"] == str(xdg / "config")
    assert env["XDG_STATE_HOME"] == str(xdg / "state")
    assert env["OPENCODE_DB"] == str(xdg / "data" / "opencode" / "opencode.db")
    assert env["TMP"] == str(launch.runtime_root / "tmp")
    assert "OPENCODE_CONFIG" not in env
    assert "OPENCODE_CONFIG_DIR" not in env
    assert "OPENCODE_PERMISSION" not in env


def test_oauth_auth_source_fails_closed_before_private_host(tmp_path, monkeypatch):
    data_home = tmp_path / "data"
    auth = data_home / "opencode" / "auth.json"
    auth.parent.mkdir(parents=True)
    auth.write_text(json.dumps({
        "openai": {
            "type": "oauth",
            "refresh": "refresh-secret",
            "access": "access-secret",
            "expires": 9999999999999,
        }
    }), encoding="utf-8")
    monkeypatch.setenv("XDG_DATA_HOME", str(data_home))
    monkeypatch.delenv("OPENCODE_AUTH_CONTENT", raising=False)

    with pytest.raises(host.HostLaunchError) as exc:
        host._source_opencode_auth_content(dict(host.os.environ))
    assert exc.value.code == host.HOST_OPENCODE_CREDENTIAL_REFUSED
    assert "OAuth credentials are rotating state" in exc.value.detail


def test_static_api_auth_can_be_injected_without_copying_file(tmp_path, monkeypatch):
    data_home = tmp_path / "data"
    auth = data_home / "opencode" / "auth.json"
    auth.parent.mkdir(parents=True)
    auth.write_text(json.dumps({
        "openai": {"type": "api", "key": "secret-key"}
    }), encoding="utf-8")
    monkeypatch.setenv("XDG_DATA_HOME", str(data_home))
    monkeypatch.delenv("OPENCODE_AUTH_CONTENT", raising=False)

    content = host._source_opencode_auth_content(dict(host.os.environ))
    assert json.loads(content)["openai"]["type"] == "api"


def test_path_inventory_rejects_any_runtime_escape(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    monkeypatch.setattr(host, "_source_opencode_config_content", lambda *_: None)
    monkeypatch.setattr(host, "_source_opencode_auth_content", lambda *_: None)

    def debug(root, selector, env):
        del root, env
        if selector == "log":
            return str(tmp_path / "outside" / "log")
        return str(launch.runtime_root / "opencode-xdg" / selector)

    monkeypatch.setattr(host, "_opencode_debug_path", debug)
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_PATH_REFUSED
    assert "log path escapes" in exc.value.detail


def test_path_inventory_is_written_only_after_all_paths_are_contained(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    monkeypatch.setattr(host, "_source_opencode_config_content", lambda *_: None)
    monkeypatch.setattr(host, "_source_opencode_auth_content", lambda *_: None)

    def debug(root, selector, env):
        del root, env
        if selector == "db":
            return str(launch.runtime_root / "opencode-xdg" / "data" / "opencode" / "opencode.db")
        return str(launch.runtime_root / "opencode-xdg" / selector)

    monkeypatch.setattr(host, "_opencode_debug_path", debug)
    env = host._prepare_opencode_environment(launch)
    evidence = launch.runtime_root / "evidence" / "opencode-path-inventory.json"
    payload = json.loads(evidence.read_text(encoding="utf-8"))
    assert payload["all_runtime_contained"] is True
    assert payload["runtime_instance_id"] == RUNTIME
    assert set(payload["paths"]) == set(host._OPENCODE_PATH_SELECTORS)
    assert env["OPENCODE_DB"].startswith(str(launch.runtime_root))


def test_run_host_child_uses_assignment_wall_deadline(tmp_path, monkeypatch):
    launch = _launch(tmp_path, wall_deadline_seconds=47)
    monkeypatch.setattr(host, "_prepare_opencode_environment", lambda _: {"X": "1"})
    result = types.SimpleNamespace(rc=0, timed_out=False, stalled=False)
    with mock.patch.object(host.obs, "run_observable", return_value=result) as run:
        assert host._run_host_child(launch) is result
    assert run.call_args.kwargs["timeout"] == 47.0
    assert run.call_args.kwargs["env"] == {"X": "1"}
    assert "--pure" in run.call_args.args[0]
