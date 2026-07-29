"""Compiler discovery and ABI modelling tests."""

from huayan_build import compiler as compiler_mod
from huayan_build.compiler import CompilerFamily
from huayan_build.errors import BuildError, BuildErrorCode


def test_detect_family():
    assert compiler_mod.detect_family_from_path("/usr/bin/g++") is CompilerFamily.GCC
    assert compiler_mod.detect_family_from_path("C:/Qt/Tools/mingw/bin/g++.exe") is CompilerFamily.MINGW
    assert compiler_mod.detect_family_from_path("/usr/bin/clang++") is CompilerFamily.CLANG
    assert compiler_mod.detect_family_from_path("C:/VS/2022/cl.exe") is CompilerFamily.MSVC
    assert compiler_mod.detect_family_from_path("/weird/xyz") is CompilerFamily.UNKNOWN


def test_abi_msvc():
    c = compiler_mod.Compiler(CompilerFamily.MSVC, "cl.exe", "cl.exe", version="19.38", arch="x86_64")
    assert c.abi == "msvc-x86_64"
    assert c.id == "msvc2022_64"

    gcc = compiler_mod.Compiler(CompilerFamily.GCC, "gcc", "g++", version="13.2", arch="x86_64")
    assert gcc.abi == "libstdc++-x86_64"
    # MSVC kit requires MSVC compiler of matching arch.
    assert compiler_mod.abi_matches(c, "msvc-x86_64") is True
    assert compiler_mod.abi_matches(gcc, "msvc-x86_64") is False


def test_abi_libstdcpp():
    gcc = compiler_mod.Compiler(CompilerFamily.GCC, "gcc", "g++", version="13.2", arch="x86_64")
    mingw = compiler_mod.Compiler(CompilerFamily.MINGW, "x86_64-w64-mingw32-gcc", "x86_64-w64-mingw32-g++", version="13.2", arch="x86_64")
    clang = compiler_mod.Compiler(CompilerFamily.CLANG, "clang", "clang++", version="17.0", arch="x86_64")
    msvc = compiler_mod.Compiler(CompilerFamily.MSVC, "cl.exe", "cl.exe", version="19.38", arch="x86_64")

    assert compiler_mod.abi_matches(gcc, "libstdc++-x86_64") is True
    assert compiler_mod.abi_matches(mingw, "libstdc++-x86_64") is True
    assert compiler_mod.abi_matches(clang, "libstdc++-x86_64") is True
    # A non-MSVc compiler must not satisfy an MSVC kit.
    assert compiler_mod.abi_matches(gcc, "msvc-x86_64") is False
    assert compiler_mod.abi_matches(msvc, "libstdc++-x86_64") is False


def test_discover_compiler_unknown():
    try:
        compiler_mod.discover_compiler("/usr/bin/notacompiler")
        assert False
    except BuildError as exc:
        assert exc.code is BuildErrorCode.COMPILER_NOT_FOUND


def test_companion_c():
    gcc_c = compiler_mod._companion_c("/usr/bin/g++", CompilerFamily.GCC)
    assert gcc_c.endswith("gcc")
    clang_c = compiler_mod._companion_c("/usr/bin/clang++", CompilerFamily.CLANG)
    assert clang_c.endswith("clang")
    msvc_c = compiler_mod._companion_c("C:/VS/cl.exe", CompilerFamily.MSVC)
    assert msvc_c.endswith("cl.exe")
