from __future__ import annotations

import json
import types
from pathlib import Path
from types import SimpleNamespace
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
        "opencode-xdg/config/opencode", "opencode-xdg/state",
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


def _debug_paths(launch, home: Path, *, escape: str | None = None):
    xdg = launch.runtime_root / "opencode-xdg"
    paths = {
        "home": str(home),
        "data": str(xdg / "data" / "opencode"),
        "bin": str(xdg / "cache" / "opencode" / "bin"),
        "log": str(xdg / "data" / "opencode" / "log"),
        "repos": str(xdg / "data" / "opencode" / "repos"),
        "cache": str(xdg / "cache" / "opencode"),
        "config": str(xdg / "config" / "opencode"),
        "state": str(xdg / "state" / "opencode"),
        "tmp": str(launch.runtime_root / "tmp" / "opencode"),
    }
    if escape is not None:
        paths[escape] = str(launch.repository_root / "outside" / escape)
    return paths


def test_host_env_isolates_all_xdg_db_and_config_paths(tmp_path, monkeypatch):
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
    assert env["OPENCODE_CONFIG_DIR"] == str(xdg / "config" / "opencode")
    assert env["OPENCODE_DISABLE_PROJECT_CONFIG"] == "1"
    assert env["TMP"] == str(launch.runtime_root / "tmp")
    assert "OPENCODE_CONFIG" not in env
    assert env["OPENCODE_CONFIG_DIR"] != "foreign-dir"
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


def test_debug_paths_uses_current_all_paths_abi_once(tmp_path):
    stdout = "\n".join([
        f"home       {tmp_path / 'home'}",
        f"data       {tmp_path / 'data'}",
        f"bin        {tmp_path / 'bin'}",
        f"log        {tmp_path / 'log'}",
        f"repos      {tmp_path / 'repos'}",
        f"cache      {tmp_path / 'cache'}",
        f"config     {tmp_path / 'config'}",
        f"state      {tmp_path / 'state'}",
        f"tmp        {tmp_path / 'tmp'}",
    ])
    result = SimpleNamespace(
        rc=0, timed_out=False, stalled=False,
        first_output_timed_out=False, stdout=stdout,
        classification="PASS",
    )
    with mock.patch.object(host.obs, "run_observable", return_value=result) as run:
        paths = host._opencode_debug_paths(tmp_path, {"X": "1"})
    assert set(paths) == set(host._OPENCODE_DEBUG_PATH_KEYS)
    assert run.call_args.args[0] == ["opencode", "debug", "paths"]
    assert run.call_count == 1


def test_path_inventory_rejects_any_runtime_escape(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    home = tmp_path / "home"
    home.mkdir()
    monkeypatch.setattr(host, "_source_opencode_config_content", lambda *_: None)
    monkeypatch.setattr(host, "_source_opencode_auth_content", lambda *_: None)
    monkeypatch.setattr(
        host, "_opencode_debug_paths",
        lambda *_: _debug_paths(launch, home, escape="log"),
    )
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_PATH_REFUSED
    assert "log path escapes" in exc.value.detail


def test_home_dot_opencode_fails_closed_before_private_host(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    home = tmp_path / "home"
    (home / ".opencode").mkdir(parents=True)
    monkeypatch.setattr(host, "_source_opencode_config_content", lambda *_: None)
    monkeypatch.setattr(host, "_source_opencode_auth_content", lambda *_: None)
    monkeypatch.setattr(host, "_opencode_debug_paths", lambda *_: _debug_paths(launch, home))
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_PATH_REFUSED
    assert "HOME .opencode exists" in exc.value.detail


def test_path_inventory_is_written_only_after_all_mutable_paths_are_contained(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    home = tmp_path / "home"
    home.mkdir()
    monkeypatch.setattr(host, "_source_opencode_config_content", lambda *_: None)
    monkeypatch.setattr(host, "_source_opencode_auth_content", lambda *_: None)
    monkeypatch.setattr(host, "_opencode_debug_paths", lambda *_: _debug_paths(launch, home))

    env = host._prepare_opencode_environment(launch)
    evidence = launch.runtime_root / "evidence" / "opencode-path-inventory.json"
    payload = json.loads(evidence.read_text(encoding="utf-8"))
    assert payload["schema"] == "huayan.executor-host-opencode-paths/v2"
    assert payload["all_mutable_paths_runtime_contained"] is True
    assert payload["home_opencode_absent"] is True
    assert payload["project_config_disabled"] is True
    assert payload["runtime_instance_id"] == RUNTIME
    assert set(payload["paths"]) == set(host._OPENCODE_DEBUG_PATH_KEYS) | {"db", "config_dir"}
    assert env["OPENCODE_DB"].startswith(str(launch.runtime_root))
    assert env["OPENCODE_CONFIG_DIR"].startswith(str(launch.runtime_root))


def test_runtime_projection_writes_only_under_runtime_config_dir(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    allowed = {
        host._AGENT_TARGET: host._AGENT_MARKER,
        host._TOOL_TARGET: host._TOOL_MARKER,
    }
    sources = {
        host._AGENT_SOURCE: f"<!-- {host._AGENT_MARKER} -->\nagent\n",
        host._TOOL_SOURCE: f"// {host._TOOL_MARKER}\ntool\n",
    }
    monkeypatch.setattr(
        host.accepted_bootstrap,
        "read_control_source",
        lambda _root, _commit, path: sources[path],
    )
    destination = launch.runtime_root / "opencode-xdg" / "config" / "opencode"
    host._write_managed_projection(tmp_path, COMMIT, allowed, destination)
    assert (destination / "agents" / "huayan-executor.md").is_file()
    assert (destination / "tools" / "ads.ts").is_file()
    assert not (tmp_path / ".opencode").exists()


def test_run_host_child_uses_assignment_wall_deadline(tmp_path, monkeypatch):
    launch = _launch(tmp_path, wall_deadline_seconds=47)
    monkeypatch.setattr(host, "_prepare_opencode_environment", lambda _: {"X": "1"})
    result = types.SimpleNamespace(rc=0, timed_out=False, stalled=False)
    with mock.patch.object(host.obs, "run_observable", return_value=result) as run:
        assert host._run_host_child(launch) is result
    assert run.call_args.kwargs["timeout"] == 47.0
    assert run.call_args.kwargs["env"] == {"X": "1"}
    assert "--pure" in run.call_args.args[0]
