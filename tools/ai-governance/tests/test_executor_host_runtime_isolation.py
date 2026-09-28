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
MODEL = "openai/gpt-5.1-codex"
ACCEPTED_ROOT = "# accepted Huayan root contract\n"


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


def _launch(tmp_path: Path, *, home: Path | None = None, **packet_over):
    runtime_root = tmp_path / ".huayan" / "ads-runtime" / RUNTIME
    for relative in (
        "tmp", "logs", "evidence", "host",
        "opencode-xdg/data", "opencode-xdg/cache",
        "opencode-xdg/config/opencode", "opencode-xdg/state",
    ):
        (runtime_root / relative).mkdir(parents=True, exist_ok=True)
    profile_home = home or (tmp_path / "home")
    executable = tmp_path / "bin" / "opencode"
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
        opencode_executable=str(executable),
        opencode_model=MODEL,
        opencode_auth_content=None,
        opencode_home=str(profile_home.resolve()),
        opencode_managed_candidates=(str(tmp_path / "managed-none"),),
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


def _accepted_instruction_target(launch) -> Path:
    return (
        launch.runtime_root
        / "opencode-xdg" / "config" / "opencode" / "AGENTS.md"
    )


def _prepare_mocks(monkeypatch, launch, home: Path, *, escape: str | None = None):
    _accepted_instruction_target(launch).write_text(ACCEPTED_ROOT, encoding="utf-8")
    monkeypatch.setattr(
        host.accepted_bootstrap,
        "read_control_source",
        lambda _root, _commit, path: (
            ACCEPTED_ROOT if path == host._ROOT_INSTRUCTIONS_SOURCE
            else (_ for _ in ()).throw(AssertionError(path))
        ),
    )
    monkeypatch.setattr(
        host,
        "_opencode_debug_paths",
        lambda *_: _debug_paths(launch, home, escape=escape),
    )
    monkeypatch.setattr(host, "_opencode_version", lambda *_: "1.2.3-test")


def test_host_env_isolates_xdg_and_drops_inherited_opencode_behavior(tmp_path, monkeypatch):
    monkeypatch.setenv("XDG_DATA_HOME", str(tmp_path / "foreign-data"))
    monkeypatch.setenv("XDG_CACHE_HOME", str(tmp_path / "foreign-cache"))
    monkeypatch.setenv("XDG_CONFIG_HOME", str(tmp_path / "foreign-config"))
    monkeypatch.setenv("XDG_STATE_HOME", str(tmp_path / "foreign-state"))
    monkeypatch.setenv("OPENCODE_CONFIG", "foreign.json")
    monkeypatch.setenv("OPENCODE_CONFIG_DIR", "foreign-dir")
    monkeypatch.setenv("OPENCODE_PERMISSION", '{"*":"allow"}')
    monkeypatch.setenv("OPENCODE_PLUGIN_META_FILE", "foreign-meta")
    monkeypatch.setenv("OPENCODE_TEST_HOME", "foreign-home")
    monkeypatch.setenv("OPENCODE_TEST_MANAGED_CONFIG_DIR", "foreign-managed")
    monkeypatch.setenv("npm_config_offline", "false")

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
    assert env["OPENCODE_DISABLE_DEFAULT_PLUGINS"] == "1"
    assert env["OPENCODE_DISABLE_EXTERNAL_SKILLS"] == "1"
    assert env["OPENCODE_DISABLE_CLAUDE_CODE"] == "1"
    assert env["OPENCODE_DISABLE_LSP_DOWNLOAD"] == "1"
    assert env["OPENCODE_DISABLE_MODELS_FETCH"] == "1"
    assert env["npm_config_offline"] == "true"
    assert env["TMP"] == str(launch.runtime_root / "tmp")
    assert "OPENCODE_CONFIG" not in env
    assert env["OPENCODE_CONFIG_DIR"] != "foreign-dir"
    assert "OPENCODE_PERMISSION" not in env
    assert "OPENCODE_PLUGIN_META_FILE" not in env
    assert "OPENCODE_TEST_HOME" not in env
    assert "OPENCODE_TEST_MANAGED_CONFIG_DIR" not in env


def test_model_profile_is_explicit_and_bounded(monkeypatch):
    monkeypatch.setenv(host._MODEL_ENV, MODEL)
    assert host._source_opencode_model(dict(host.os.environ)) == MODEL
    for invalid in ("", "gpt-only", "/gpt", "openai/", "openai/gpt 5", "openai/\x00gpt"):
        monkeypatch.setenv(host._MODEL_ENV, invalid)
        with pytest.raises(host.HostLaunchError) as exc:
            host._source_opencode_model(dict(host.os.environ))
        assert exc.value.code == host.HOST_OPENCODE_REFUSED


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


def test_wellknown_auth_source_fails_closed_as_remote_config_authority(monkeypatch):
    monkeypatch.setenv("OPENCODE_AUTH_CONTENT", json.dumps({
        "https://example.invalid": {
            "type": "wellknown", "key": "TOKEN", "token": "secret"
        }
    }))
    with pytest.raises(host.HostLaunchError) as exc:
        host._source_opencode_auth_content(dict(host.os.environ))
    assert exc.value.code == host.HOST_OPENCODE_CREDENTIAL_REFUSED
    assert "remote configuration" in exc.value.detail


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


def test_windows_managed_config_is_refused_from_programdata(tmp_path):
    managed = tmp_path / "opencode" / "opencode.json"
    managed.parent.mkdir(parents=True)
    managed.write_text("{}", encoding="utf-8")
    with pytest.raises(host.HostLaunchError) as exc:
        host._require_no_managed_opencode_config(
            {"ProgramData": str(tmp_path)}, platform="win32"
        )
    assert exc.value.code == host.HOST_OPENCODE_REFUSED
    assert str(managed) in exc.value.detail


def test_resolve_executable_binds_absolute_existing_file(tmp_path, monkeypatch):
    executable = tmp_path / "bin" / "opencode"
    executable.parent.mkdir()
    executable.write_text("stub", encoding="utf-8")
    monkeypatch.setattr(host.shutil, "which", lambda *_args, **_kwargs: str(executable))
    assert host._resolve_opencode_executable({"PATH": "ignored"}) == str(executable.resolve())


def test_debug_paths_uses_current_all_paths_abi_once_and_exact_executable(tmp_path):
    executable = str(tmp_path / "accepted-opencode")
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
        paths = host._opencode_debug_paths(tmp_path, {"X": "1"}, executable)
    assert set(paths) == set(host._OPENCODE_DEBUG_PATH_KEYS)
    assert run.call_args.args[0] == [executable, "debug", "paths"]
    assert run.call_count == 1


def test_preflight_failure_happens_before_workspace_ownership(tmp_path):
    assignment = _assignment()
    blocked = host.HostLaunchError(host.HOST_OPENCODE_REFUSED, "missing model")
    with mock.patch.object(host, "_repo_root", return_value=tmp_path), \
         mock.patch.object(host.repository_profile, "repository", return_value="skawu/huayan"), \
         mock.patch.object(host, "_stable_identity"), \
         mock.patch.object(host, "_fresh_assignment", return_value=(None, assignment)), \
         mock.patch.object(host, "_require_assignment_control_plane"), \
         mock.patch.object(host, "_require_workspace_binding"), \
         mock.patch.object(host, "_require_generated_path_safety"), \
         mock.patch.object(host, "_preflight_opencode_profile", side_effect=blocked), \
         mock.patch.object(host.ownership, "acquire_ownership") as acquire:
        with pytest.raises(host.HostLaunchError) as exc:
            host.prepare_host(
                repo=tmp_path,
                writer_id="writer-a",
                workspace_id="workspace-a",
                accepted_commit=COMMIT,
                gh_json=lambda *_: None,
            )
    assert exc.value.code == host.HOST_OPENCODE_REFUSED
    acquire.assert_not_called()


def test_path_inventory_rejects_any_runtime_escape(tmp_path, monkeypatch):
    home = tmp_path / "home"
    home.mkdir()
    launch = _launch(tmp_path, home=home)
    _prepare_mocks(monkeypatch, launch, home, escape="log")
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_PATH_REFUSED
    assert "log path escapes" in exc.value.detail


def test_home_dot_opencode_fails_closed_before_private_host(tmp_path, monkeypatch):
    home = tmp_path / "home"
    home.mkdir()
    launch = _launch(tmp_path, home=home)
    (home / ".opencode").mkdir()
    _prepare_mocks(monkeypatch, launch, home)
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_PATH_REFUSED
    assert "HOME .opencode exists" in exc.value.detail


def test_managed_config_appearing_after_preflight_fails_closed(tmp_path):
    home = tmp_path / "home"
    home.mkdir()
    managed = tmp_path / "managed-late.json"
    launch = host.HostLaunch(
        **{
            **_launch(tmp_path, home=home).__dict__,
            "opencode_managed_candidates": (str(managed),),
        }
    )
    managed.write_text("{}", encoding="utf-8")
    with pytest.raises(host.HostLaunchError) as exc:
        host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_OPENCODE_REFUSED
    assert "appeared after Host preflight" in exc.value.detail


def test_tampered_runtime_accepted_instructions_fail_before_opencode_probe(tmp_path, monkeypatch):
    home = tmp_path / "home"
    home.mkdir()
    launch = _launch(tmp_path, home=home)
    _accepted_instruction_target(launch).write_text("tampered\n", encoding="utf-8")
    monkeypatch.setattr(
        host.accepted_bootstrap,
        "read_control_source",
        lambda _root, _commit, path: ACCEPTED_ROOT,
    )
    with mock.patch.object(host, "_opencode_debug_paths") as paths:
        with pytest.raises(host.HostLaunchError) as exc:
            host._prepare_opencode_environment(launch)
    assert exc.value.code == host.HOST_PROJECTION_REFUSED
    paths.assert_not_called()


def test_path_inventory_v4_proves_profile_and_mutable_path_containment(tmp_path, monkeypatch):
    home = tmp_path / "home"
    home.mkdir()
    launch = _launch(tmp_path, home=home)
    _prepare_mocks(monkeypatch, launch, home)

    env = host._prepare_opencode_environment(launch)
    evidence = launch.runtime_root / "evidence" / "opencode-path-inventory.json"
    payload = json.loads(evidence.read_text(encoding="utf-8"))
    assert payload["schema"] == "huayan.executor-host-opencode-paths/v4"
    assert payload["all_mutable_paths_runtime_contained"] is True
    assert payload["home_opencode_absent"] is True
    assert payload["managed_config_absent"] is True
    assert payload["accepted_root_instructions_exact"] is True
    assert payload["project_config_disabled"] is True
    assert payload["default_plugins_disabled"] is True
    assert payload["external_skills_disabled"] is True
    assert payload["claude_compatibility_disabled"] is True
    assert payload["lsp_download_disabled"] is True
    assert payload["inherited_opencode_environment"] is False
    assert payload["external_user_config_injected"] is False
    assert payload["opencode_version"] == "1.2.3-test"
    assert payload["opencode_executable"] == launch.opencode_executable
    assert payload["model"] == MODEL
    assert payload["runtime_instance_id"] == RUNTIME
    assert set(payload["paths"]) == set(host._OPENCODE_DEBUG_PATH_KEYS) | {"db", "config_dir"}
    assert env["OPENCODE_DB"].startswith(str(launch.runtime_root))
    assert env["OPENCODE_CONFIG_DIR"].startswith(str(launch.runtime_root))
    assert env[host._MODEL_ENV] == MODEL
    assert env["npm_config_offline"] == "true"
    assert "OPENCODE_CONFIG_CONTENT" not in env


def test_runtime_projection_writes_only_accepted_content_under_runtime_config_dir(tmp_path, monkeypatch):
    launch = _launch(tmp_path)
    allowed = {
        host._AGENT_TARGET: host._AGENT_MARKER,
        host._TOOL_TARGET: host._TOOL_MARKER,
    }
    sources = {
        host._AGENT_SOURCE: f"<!-- {host._AGENT_MARKER} -->\nagent\n",
        host._TOOL_SOURCE: f"// {host._TOOL_MARKER}\ntool\n",
        host._ROOT_INSTRUCTIONS_SOURCE: ACCEPTED_ROOT,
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
    assert (destination / "AGENTS.md").read_text(encoding="utf-8") == ACCEPTED_ROOT
    assert not (tmp_path / ".opencode").exists()


def test_ads_tool_adapter_is_package_free_and_does_not_leak_host_npm_offline():
    source = (
        Path(__file__).resolve().parents[3]
        / ".agents/adapters/opencode/tools/ads.ts"
    ).read_text(encoding="utf-8")
    assert 'from "@opencode-ai/plugin"' not in source
    assert "tool.schema" not in source
    for name in ("context", "edit", "run", "terminal"):
        assert f"export const {name} = {{" in source
    assert "delete env.npm_config_offline" in source
    assert "delete env.NPM_CONFIG_OFFLINE" in source
    assert "env: brokerEnvironment()" in source


def test_run_host_child_uses_deadline_json_format_bound_executable_and_model(tmp_path, monkeypatch):
    launch = _launch(tmp_path, wall_deadline_seconds=47)
    child_env = {"X": "1", host._MODEL_ENV: MODEL}
    monkeypatch.setattr(host, "_prepare_opencode_environment", lambda _: child_env)
    result = types.SimpleNamespace(rc=0, timed_out=False, stalled=False)
    with mock.patch.object(host.obs, "run_observable", return_value=result) as run:
        assert host._run_host_child(launch) is result
    assert run.call_args.kwargs["timeout"] == 47.0
    assert run.call_args.kwargs["env"] == child_env
    argv = run.call_args.args[0]
    assert argv[0] == launch.opencode_executable
    assert "--pure" in argv
    assert "--standalone" not in argv
    assert "--attach" not in argv
    assert argv[argv.index("--format") + 1] == "json"
    assert argv[argv.index("--model") + 1] == MODEL
    prompt = argv[-1]
    assert "already injected as a system instruction" in prompt
    assert "working-tree AGENTS.md" in prompt
    assert "Read AGENTS.md" not in prompt
