"""Static Qt / standard C++ boundary gate tests."""

import shutil
from pathlib import Path

from huayan_build import boundary as boundary_mod
from huayan_build import config as config_mod

REPO_ROOT = Path(__file__).resolve().parents[3]


def test_real_repo_boundary_clean():
    repo = config_mod.Repository(REPO_ROOT)
    report = boundary_mod.check_qt_boundary(repo)
    assert report.ok, [v.__dict__ for v in report.violations]


def test_detects_qt_link_in_forbidden_root():
    repo = config_mod.Repository(REPO_ROOT)
    probe_dir = repo.root / "services" / "_boundary_probe_tmp"
    probe_dir.mkdir(parents=True, exist_ok=True)
    try:
        cmake = probe_dir / "CMakeLists.txt"
        cmake.write_text(
            "target_link_libraries(my_stdcpp_service PRIVATE Qt6::Core)\n", encoding="utf-8"
        )
        report = boundary_mod.check_qt_boundary(repo)
        assert report.ok is False
        assert any("services/_boundary_probe_tmp" in v.path for v in report.violations)
    finally:
        shutil.rmtree(probe_dir, ignore_errors=True)


def test_detects_finding_qt_in_forbidden_root():
    repo = config_mod.Repository(REPO_ROOT)
    probe_dir = repo.root / "src" / "foundation" / "_boundary_probe_tmp"
    probe_dir.mkdir(parents=True, exist_ok=True)
    try:
        cmake = probe_dir / "CMakeLists.txt"
        cmake.write_text("find_package(Qt6 REQUIRED COMPONENTS Core)\n", encoding="utf-8")
        report = boundary_mod.check_qt_boundary(repo)
        assert report.ok is False
    finally:
        shutil.rmtree(probe_dir, ignore_errors=True)


def test_exempt_qt_dir_not_flagged():
    repo = config_mod.Repository(REPO_ROOT)
    # src/common is a qt_legacy_exception; a Qt link there must not be flagged.
    probe_dir = repo.root / "src" / "common" / "_boundary_probe_tmp"
    probe_dir.mkdir(parents=True, exist_ok=True)
    try:
        cmake = probe_dir / "CMakeLists.txt"
        cmake.write_text("target_link_libraries(HuayanShared PRIVATE Qt6::Core)\n", encoding="utf-8")
        report = boundary_mod.check_qt_boundary(repo)
        assert all("src/common/_boundary_probe_tmp" not in v.path for v in report.violations)
    finally:
        shutil.rmtree(probe_dir, ignore_errors=True)
