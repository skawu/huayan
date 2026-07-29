"""CMakeUserPresets generation tests."""

from pathlib import Path

from huayan_build import config as config_mod
from huayan_build import preset as preset_mod
from huayan_build.compiler import Compiler, CompilerFamily
from huayan_build.qt_kit import QtKit
from huayan_build.tool import Tool

REPO_ROOT = Path(__file__).resolve().parents[3]


class _Recipe:
    name = "dev"
    scope = "desktop-core"
    pipeline = "dev"
    build_type = "Debug"
    kit_selector = "host-auto"


class _Scope:
    name = "desktop-core"


def _kit():
    c = Compiler(CompilerFamily.GCC, "/usr/bin/gcc", "/usr/bin/g++", version="13.2", arch="x86_64")
    return QtKit(
        kit_id="gcc_64",
        qt_version="6.8.3",
        qt_prefix="/opt/Qt/6.8.3/gcc_64",
        qt_cmake_package_dir="/opt/Qt/6.8.3/gcc_64/lib/cmake/Qt6",
        compiler=c,
        cmake=Tool("/usr/bin/cmake", "3.27.0"),
        ninja=Tool("/usr/bin/ninja", "1.11.1"),
        arch="x86_64",
        abi="libstdc++-x86_64",
    )


def test_preset_deterministic():
    recipe = _Recipe()
    scope = _Scope()
    kit = _kit()
    work = REPO_ROOT / "build" / "work" / "dev"
    p1 = preset_mod.generate_preset(recipe, scope, kit, work)
    p2 = preset_mod.generate_preset(recipe, scope, kit, work)
    assert p1 == p2


def test_preset_references_scope_and_kit():
    recipe = _Recipe()
    scope = _Scope()
    kit = _kit()
    work = REPO_ROOT / "build" / "work" / "dev"
    p = preset_mod.generate_preset(recipe, scope, kit, work)
    cp = p["configurePresets"][0]
    assert cp["name"] == "huayan-dev"
    assert cp["generator"] == "Ninja"
    assert cp["cacheVariables"]["HUAYAN_SCOPE"] == "desktop-core"
    assert cp["cacheVariables"]["CMAKE_CXX_COMPILER"] == "/usr/bin/g++"
    # CMAKE_PREFIX_PATH points at the Qt installation prefix.
    assert cp["cacheVariables"]["CMAKE_PREFIX_PATH"] == "/opt/Qt/6.8.3/gcc_64"
    assert cp["binaryDir"] == str(work)
