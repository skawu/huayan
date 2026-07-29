"""Third-party dependency lock / offline preparation tests."""

from pathlib import Path

from huayan_build import dependency as dependency_mod
from huayan_build import config as config_mod

REPO_ROOT = Path(__file__).resolve().parents[3]


def test_lock_file_present_and_parses():
    repo = config_mod.Repository(REPO_ROOT)
    lock = dependency_mod.load_dependency_lock(repo)
    assert lock.get("schemaVersion") == "1.0"
    assert lock.get("policy") == "offline"
    names = {d["name"] for d in lock.get("dependencies", [])}
    assert {"libmodbus", "spdlog", "paho.mqtt.c", "open62541", "rapidjson"} <= names


def test_all_locked_deps_prepared_and_match():
    repo = config_mod.Repository(REPO_ROOT)
    statuses = dependency_mod.check_dependencies(repo)
    assert statuses, "expected at least one locked dependency"
    for s in statuses:
        assert s.present, f"{s.name} should be prepared in this environment"
        assert s.commit_match is True, f"{s.name} commit should match the lock"
    # Must not raise.
    dependency_mod.assert_required_present(statuses)


def test_write_dependency_report(tmp_path):
    repo = config_mod.Repository(REPO_ROOT)
    repo.reports_dir = tmp_path  # redirect output into an isolated dir
    statuses = dependency_mod.check_dependencies(repo)
    out = dependency_mod.write_dependency_report(repo, statuses)
    assert out.exists()
    import json
    payload = json.loads(out.read_text(encoding="utf-8"))
    assert payload["schemaVersion"] == "1.0"
    assert payload["command"] == "dependency"
    assert payload["ok"] is True
    assert len(payload["dependencies"]) == len(statuses)
    assert all(d["commitMatch"] is True for d in payload["dependencies"])
