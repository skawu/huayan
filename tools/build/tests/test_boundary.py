"""Static Qt / standard C++ boundary gate tests."""

import json
import re
import shutil
from pathlib import Path

from huayan_build import boundary as boundary_mod
from huayan_build import config as config_mod

REPO_ROOT = Path(__file__).resolve().parents[3]


def _read_boundaries_json():
    path = REPO_ROOT / "tools" / "architecture" / "boundaries.json"
    if not path.exists():
        return None
    return json.loads(path.read_text(encoding="utf-8"))


def _parse_cmake_stdcpp_root_exceptions():
    """Parse HUAYAN_STDCPP_ROOT_EXCEPTIONS from HuayanStandardCpp.cmake."""
    cmake_file = REPO_ROOT / "cmake" / "HuayanStandardCpp.cmake"
    text = cmake_file.read_text(encoding="utf-8")
    lines = text.splitlines()
    in_block = False
    exceptions = []
    for line in lines:
        stripped = line.strip()
        if 'set(HUAYAN_STDCPP_ROOT_EXCEPTIONS' in stripped:
            in_block = True
            continue
        if in_block:
            # End when the CACHE INTERNAL line closes the set()
            if ")" in stripped:
                break
            # Only match lines that are bare double-quoted paths (skip CACHE etc.)
            if stripped.startswith('"'):
                m = re.match(r'"([^"]+)"', stripped)
                if m:
                    exceptions.append(m.group(1))
    return exceptions


def test_boundaries_consistency():
    """CMake HUAYAN_STDCPP_ROOT_EXCEPTIONS must be a subset of boundaries.json
    qt_legacy_exceptions, and every legacy exception under a forbidden root
    must appear in the CMake list."""
    bj = _read_boundaries_json()
    assert bj is not None, "tools/architecture/boundaries.json not found"

    json_exceptions = set(bj.get("qt_legacy_exceptions", []))
    json_forbidden_roots = set(bj.get("qt_forbidden_roots", []))
    cmake_exceptions = set(_parse_cmake_stdcpp_root_exceptions())

    # CMake exceptions must be in JSON exceptions (no new exceptions in CMake)
    extra_in_cmake = cmake_exceptions - json_exceptions
    assert not extra_in_cmake, (
        f"HUAYAN_STDCPP_ROOT_EXCEPTIONS contains paths not in boundaries.json "
        f"qt_legacy_exceptions: {extra_in_cmake}"
    )

    # Every JSON legacy exception that lives under a forbidden root must be
    # in the CMake exception list (so the configure-time gate also exempts it).
    for exc in json_exceptions:
        exc_path = Path(exc)
        for root in json_forbidden_roots:
            root_path = Path(root)
            try:
                _ = exc_path.relative_to(root_path)
            except ValueError:
                continue
            assert exc in cmake_exceptions, (
                f"qt_legacy_exception '{exc}' is under forbidden root "
                f"'{root}' but is NOT in HUAYAN_STDCPP_ROOT_EXCEPTIONS"
            )
            break

    # Exception must be limited to src/storage/rustfs (the only known Qt
    # adapter under a stdcpp root).  The CMake list and the subset of JSON
    # exceptions that overlap with forbidden roots must match exactly.
    expected_cmake_exceptions = {
        e for e in json_exceptions
        if any(_is_under_exc(e, r) for r in json_forbidden_roots)
    }
    assert cmake_exceptions == expected_cmake_exceptions, (
        f"CMake exceptions {cmake_exceptions} != "
        f"expected (JSON exceptions under forbidden roots) {expected_cmake_exceptions}"
    )


def _is_under_exc(exc: str, root: str) -> bool:
    try:
        Path(exc).relative_to(Path(root))
        return True
    except ValueError:
        return False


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


def test_write_boundary_report(tmp_path):
    repo = config_mod.Repository(REPO_ROOT)
    repo.reports_dir = tmp_path  # redirect output into an isolated dir
    report = boundary_mod.BoundaryReport(ok=True, violations=[], scanned=7)
    out = boundary_mod.write_boundary_report(repo, report, scope="backend-local")
    assert out.exists()
    payload = __import__("json").loads(out.read_text(encoding="utf-8"))
    assert payload["schemaVersion"] == "1.0"
    assert payload["command"] == "boundary"
    assert payload["scope"] == "backend-local"
    assert payload["ok"] is True
    assert payload["scanned"] == 7
    assert payload["violations"] == []
    assert "generatedAt" in payload

