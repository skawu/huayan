"""Qt Kit discovery and selection tests (no real Qt required)."""

import os
import tempfile
from pathlib import Path

from huayan_build import config as config_mod
from huayan_build import qt_kit as qt_kit_mod
from huayan_build.compiler import CompilerFamily
from huayan_build.errors import BuildError, BuildErrorCode
from huayan_build.local_override import LocalOverride
from huayan_build.qt_kit import QtKitCandidate

from fixtures import FakeKitProbe, FakePolicy, fake_runner, make_candidate, real_config, empty_override

REPO_ROOT = Path(__file__).resolve().parents[3]


def _repo():
    return config_mod.Repository(REPO_ROOT)


# ----------------------------------------------------------------------
# Pure selection logic
# ----------------------------------------------------------------------

def test_select_single():
    cands = [make_candidate("gcc_64")]
    chosen = qt_kit_mod.select_qt_kit(cands, FakePolicy(), "6.8.3", "linux", "host-auto")
    assert chosen.kit_id == "gcc_64"


def test_select_priority():
    cands = [make_candidate("msvc2022_64"), make_candidate("mingw_64"), make_candidate("gcc_64")]
    chosen = qt_kit_mod.select_qt_kit(cands, FakePolicy(), "6.8.3", "linux", "host-auto")
    # Linux preferred kits put gcc_64 first.
    assert chosen.kit_id == "gcc_64"


def test_select_explicit_selector():
    cands = [make_candidate("msvc2022_64"), make_candidate("gcc_64")]
    chosen = qt_kit_mod.select_qt_kit(cands, FakePolicy(), "6.8.3", "linux", "msvc2022_64")
    assert chosen.kit_id == "msvc2022_64"


def test_select_ambiguous():
    cands = [make_candidate("gcc_64"), make_candidate("gcc_64", prefix="/other/gcc_64")]
    try:
        qt_kit_mod.select_qt_kit(cands, FakePolicy(), "6.8.3", "linux", "host-auto")
        assert False
    except BuildError as exc:
        assert exc.code is BuildErrorCode.QT_KIT_AMBIGUOUS


def test_kit_id_distinguishes_architecture_and_llvm_mingw():
    """官方 Qt 在线安装器的并存 Kit 必须映射为互不相同的 kit id。"""
    assert qt_kit_mod.kit_id_from_prefix("C:/Qt/6.8.3/msvc2022_64", "windows") == "msvc2022_64"
    assert qt_kit_mod.kit_id_from_prefix("C:/Qt/6.8.3/msvc2022_arm64", "windows") == "msvc2022_arm64"
    assert qt_kit_mod.kit_id_from_prefix("C:/Qt/6.8.3/mingw_64", "windows") == "mingw_64"
    assert qt_kit_mod.kit_id_from_prefix("C:/Qt/6.8.3/llvm-mingw_64", "windows") == "llvm-mingw_64"
    assert qt_kit_mod.kit_id_from_prefix("/opt/Qt/6.8.3/gcc_64", "linux") == "gcc_64"


def test_arm64_kit_reports_aarch64_abi():
    """arm64 Kit 的 ABI 不得退化为 x86_64，否则会与主机编译器错配。"""
    assert make_candidate("msvc2022_arm64").abi == "msvc-aarch64"
    assert make_candidate("msvc2022_64").abi == "msvc-x86_64"


def test_select_windows_host_with_all_official_kits_installed():
    """真实宿主机：msvc2022_64 / msvc2022_arm64 / mingw_64 / llvm-mingw_64 并存。

    这是 Qt 在线安装器的常见组合，不得被判定为 Kit 歧义。
    """
    cands = [
        make_candidate("llvm-mingw_64", prefix="C:/Qt/6.8.3/llvm-mingw_64"),
        make_candidate("mingw_64", prefix="C:/Qt/6.8.3/mingw_64"),
        make_candidate("msvc2022_64", prefix="C:/Qt/6.8.3/msvc2022_64"),
        make_candidate("msvc2022_arm64", prefix="C:/Qt/6.8.3/msvc2022_arm64"),
    ]
    assert qt_kit_mod.select_qt_kit(
        cands, FakePolicy(), "6.8.3", "windows", "msvc2022_64"
    ).kit_id == "msvc2022_64"
    assert qt_kit_mod.select_qt_kit(
        cands, FakePolicy(), "6.8.3", "windows", "mingw_64"
    ).kit_id == "mingw_64"
    assert qt_kit_mod.select_qt_kit(
        cands, FakePolicy(), "6.8.3", "windows", "host-auto"
    ).kit_id == "mingw_64"


def test_select_version_mismatch():
    cands = [make_candidate("gcc_64", version="6.7.0")]
    try:
        qt_kit_mod.select_qt_kit(cands, FakePolicy(), "6.8.3", "linux", "host-auto")
        assert False
    except BuildError as exc:
        assert exc.code is BuildErrorCode.QT_NOT_FOUND


# ----------------------------------------------------------------------
# Compiler resolution per kit
# ----------------------------------------------------------------------

def test_find_compiler_gcc():
    c = qt_kit_mod.find_compiler_for_kit("gcc_64", "linux", fake_runner())
    assert c.family is CompilerFamily.GCC


def test_find_compiler_clang():
    c = qt_kit_mod.find_compiler_for_kit("clang_64", "linux", fake_runner())
    assert c.family is CompilerFamily.CLANG


def test_find_compiler_msvc_via_override():
    ov = LocalOverride(present=True, compiler_cxx="/fake/cl.exe")
    c = qt_kit_mod.find_compiler_for_kit("msvc2022_64", "windows", fake_runner(), ov)
    assert c.family is CompilerFamily.MSVC
    assert c.id == "msvc2022_64"


def test_find_compiler_mingw_via_override():
    ov = LocalOverride(present=True, compiler_cxx="/fake/mingw/bin/g++.exe")
    c = qt_kit_mod.find_compiler_for_kit("mingw_64", "windows", fake_runner(), ov)
    assert c.family is CompilerFamily.MINGW


# ----------------------------------------------------------------------
# End-to-end discovery with fakes
# ----------------------------------------------------------------------

def test_discover_kit_gcc_linux():
    probe = FakeKitProbe([make_candidate("gcc_64", prefix="/opt/Qt/6.8.3/gcc_64")])
    kit = qt_kit_mod.discover_kit(
        _repo(), empty_override(), real_config(REPO_ROOT), fake_runner(), "linux", "host-auto", probe=probe
    )
    assert kit.kit_id == "gcc_64"
    assert kit.compiler.family is CompilerFamily.GCC
    assert kit.cmake.path.endswith("cmake")
    assert kit.ninja.path.endswith("ninja")


def test_discover_kit_msvc_windows():
    probe = FakeKitProbe([make_candidate("msvc2022_64", prefix="C:/Qt/6.8.3/msvc2022_64")])
    ov = LocalOverride(present=True, compiler_cxx="/fake/cl.exe")
    kit = qt_kit_mod.discover_kit(
        _repo(), ov, real_config(REPO_ROOT), fake_runner(), "windows", "host-auto", probe=probe
    )
    assert kit.kit_id == "msvc2022_64"
    assert kit.compiler.family is CompilerFamily.MSVC


def test_discover_kit_abi_mismatch():
    # gcc candidate selected but we force an MSVC compiler via override.
    probe = FakeKitProbe([make_candidate("gcc_64", prefix="/opt/Qt/6.8.3/gcc_64")])
    ov = LocalOverride(present=True, compiler_cxx="/fake/cl.exe")
    try:
        qt_kit_mod.discover_kit(
            _repo(), ov, real_config(REPO_ROOT), fake_runner(), "linux", "host-auto", probe=probe
        )
        assert False
    except BuildError as exc:
        assert exc.code is BuildErrorCode.COMPILER_ABI_MISMATCH


def test_discover_qt6_dir_env_points_at_cmake_dir():
    """install-qt-action sets Qt6_DIR to the cmake package dir (.../lib/cmake/Qt6).

    The probe must tolerate that shape and derive the installation prefix.
    """
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('message(STATUS "Qt6")\n')
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["Qt6_DIR"] = str(cmake_dir)
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("Qt6_DIR", None)
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands


def test_discover_qt_dir_env_points_at_prefix():
    """QT_DIR / QTDIR point at the installation prefix root."""
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('message(STATUS "Qt6")\n')
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["QT_DIR"] = str(prefix)
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("QT_DIR", None)
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands


def test_discover_install_qt_action_workspace_layout():
    """install-qt-action installs Qt under $GITHUB_WORKSPACE/Qt/<ver>/<kit>."""
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "Qt" / "6.8.3" / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('message(STATUS "Qt6")\n')
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["GITHUB_WORKSPACE"] = tmp
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("GITHUB_WORKSPACE", None)
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands


def test_discover_qt_root_dir_env_points_at_prefix():
    """install-qt-action reliably exports QT_ROOT_DIR to the install prefix on CI.

    This is the single most robust signal and must be honoured even when
    Qt6_DIR / QTDIR / QT_DIR are not exported.
    """
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('message(STATUS "Qt6")\n')
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["QT_ROOT_DIR"] = str(prefix)
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("QT_ROOT_DIR", None)
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands


def test_discover_install_qt_action_runner_workspace_layout():
    """Real CI layout: Qt under GITHUB_WORKSPACE/../Qt/<ver>/<kit>.

    On GitHub runners Qt is installed under RUNNER_WORKSPACE/Qt (i.e. the
    parent of GITHUB_WORKSPACE). RUNNER_WORKSPACE is not always exported, so
    the probe must also scan GITHUB_WORKSPACE/../Qt.
    """
    with tempfile.TemporaryDirectory() as tmp:
        repo = Path(tmp) / "huayan"
        repo.mkdir()
        prefix = Path(tmp) / "Qt" / "6.8.3" / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('message(STATUS "Qt6")\n')
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["GITHUB_WORKSPACE"] = str(repo)
        # Deliberately NOT setting RUNNER_WORKSPACE to reproduce the failing case.
        saved = os.environ.pop("RUNNER_WORKSPACE", None)
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("GITHUB_WORKSPACE", None)
            if saved is not None:
                os.environ["RUNNER_WORKSPACE"] = saved
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands


def test_discover_qt6_version_in_impl_file():
    """Official Qt6 installs publish PACKAGE_VERSION in Qt6ConfigVersionImpl.cmake.

    Qt6ConfigVersion.cmake only ``include()`` s the *Impl file; reading the main
    file alone finds no version and silently drops the candidate (the real CI
    failure). The probe must read the *Impl file too.
    """
    with tempfile.TemporaryDirectory() as tmp:
        prefix = Path(tmp) / "gcc_64"
        cmake_dir = prefix / "lib" / "cmake" / "Qt6"
        cmake_dir.mkdir(parents=True)
        (cmake_dir / "Qt6Config.cmake").write_text('include("${CMAKE_CURRENT_LIST_DIR}/Qt6ConfigVersionImpl.cmake")\n')
        # Main version file includes the Impl; the version lives ONLY in the Impl.
        (cmake_dir / "Qt6ConfigVersion.cmake").write_text(
            'include("${CMAKE_CURRENT_LIST_DIR}/Qt6ConfigVersionImpl.cmake")\n'
        )
        (cmake_dir / "Qt6ConfigVersionImpl.cmake").write_text('set(PACKAGE_VERSION "6.8.3")\n')
        (prefix / "plugins").mkdir()
        (prefix / "qml").mkdir()
        os.environ["QT_ROOT_DIR"] = str(prefix)
        try:
            probe = qt_kit_mod.RealKitProbe()
            cands = probe.discover("linux", empty_override())
        finally:
            os.environ.pop("QT_ROOT_DIR", None)
    assert any(
        c.kit_id == "gcc_64" and c.qt_version == "6.8.3" and c.qt_prefix == str(prefix)
        for c in cands
    ), cands
