"""Install / release artifact report writers and clean-dir verification."""

import json
from pathlib import Path

from huayan_build import report as report_mod
from huayan_build.orchestrator import _verify_install_tree_clean

REPO_ROOT = Path(__file__).resolve().parents[3]


def _fake_repo(reports_dir: Path):
    return type("R", (), {"reports_dir": reports_dir})()


def test_write_install_report(tmp_path):
    repo = _fake_repo(tmp_path)
    out = report_mod.write_install_report(
        repo,
        tmp_path / "install",
        ok=True,
        file_count=12,
        executables=["hy-dummy", "HuayanApp"],
        dev_path_leaks=[],
        forbidden_files=[],
    )
    data = json.loads(out.read_text(encoding="utf-8"))
    assert data["schemaVersion"] == "1.0"
    assert data["command"] == "install"
    assert data["ok"] is True
    assert data["fileCount"] == 12
    assert data["executables"] == ["hy-dummy", "HuayanApp"]
    assert data["devPathLeaks"] == []
    assert data["forbiddenFiles"] == []
    assert data["cleanDirOk"] is True
    assert "generatedAt" in data


def test_write_install_report_dirty(tmp_path):
    repo = _fake_repo(tmp_path)
    out = report_mod.write_install_report(
        repo,
        tmp_path / "install",
        ok=True,
        file_count=1,
        executables=["hy-x"],
        dev_path_leaks=["foo.cmake:/root/"],
        forbidden_files=["CMakeCache.txt"],
    )
    data = json.loads(out.read_text(encoding="utf-8"))
    assert data["ok"] is False
    assert data["cleanDirOk"] is False


def test_write_release_report(tmp_path):
    pkg = tmp_path / "Huayan-1.0.0.0-Linux.tar.gz"
    pkg.write_bytes(b"x" * 64)
    repo = _fake_repo(tmp_path)
    out = report_mod.write_release_report(
        repo,
        [pkg],
        ok=True,
        unpacked_verified=True,
        checksums_file="build/reports/checksums.sha256",
        install_dir=str(tmp_path / "install"),
    )
    data = json.loads(out.read_text(encoding="utf-8"))
    assert data["schemaVersion"] == "1.0"
    assert data["command"] == "release"
    assert data["ok"] is True
    assert data["unpackedVerified"] is True
    assert len(data["packages"]) == 1
    assert data["packages"][0]["name"] == "Huayan-1.0.0.0-Linux.tar.gz"
    assert data["packages"][0]["size"] == 64
    assert len(data["packages"][0]["sha256"]) == 64


def test_verify_install_tree_clean_detects_leaks(tmp_path):
    installed = tmp_path / "install"
    (installed / "bin").mkdir(parents=True)
    (installed / "bin" / "hy-dummy").write_text("", encoding="utf-8")
    leak = installed / "lib" / "huayan.cmake"
    leak.parent.mkdir(parents=True)
    leak.write_text("set(X /root/secrets)", encoding="utf-8")
    forbidden = installed / "CMakeCache.txt"
    forbidden.write_text("x", encoding="utf-8")
    res = _verify_install_tree_clean(installed)
    assert res["executables"] == ["hy-dummy"]
    assert res["devPathLeaks"]
    assert "CMakeCache.txt" in res["forbiddenFiles"]


def test_verify_install_tree_clean_ok(tmp_path):
    installed = tmp_path / "install"
    (installed / "bin").mkdir(parents=True)
    (installed / "bin" / "hy-ok").write_text("", encoding="utf-8")
    (installed / "docs").mkdir(parents=True)
    (installed / "docs" / "readme.md").write_text("ok", encoding="utf-8")
    res = _verify_install_tree_clean(installed)
    assert res["devPathLeaks"] == []
    assert res["forbiddenFiles"] == []
    assert res["fileCount"] == 2
