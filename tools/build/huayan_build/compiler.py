"""C/C++ compiler discovery and ABI modelling.

The compiler family and ABI are the anchor that keeps Designer, Runtime,
the standard C++ backend and the shared libraries on a single toolchain.
The design forbids mixing ABIs (e.g. an MSVC built Qt with a MinGW built
backend), so :func:`abi_matches` is the single gate used by the orchestrator.
"""

from __future__ import annotations

import enum
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from . import tool as tool_mod
from .errors import BuildError, BuildErrorCode
from . import proc as proc_mod


class CompilerFamily(str, enum.Enum):
    MSVC = "msvc"
    MINGW = "mingw"
    GCC = "gcc"
    CLANG = "clang"
    UNKNOWN = "unknown"


@dataclass
class Compiler:
    """A discovered C/C++ compiler pair."""

    family: CompilerFamily
    c_path: str
    cxx_path: str
    version: Optional[str] = None
    arch: str = "x86_64"
    runtime_lib_dir: Optional[str] = None
    origin: str = "auto"

    @property
    def id(self) -> str:
        """A kit-style id such as ``msvc2022_64`` or ``gcc_64``."""
        if self.family is CompilerFamily.MSVC:
            # VS 2019 -> 19.2x, VS 2022 -> 19.3x. Map toolset minor to year.
            year = "2022"
            m = re.search(r"19\.(\d+)", self.version or "")
            if m:
                minor = int(m.group(1))
                if minor >= 40:
                    year = "2030"
                elif minor >= 30:
                    year = "2022"
                elif minor >= 20:
                    year = "2019"
                else:
                    year = "2017"
            return f"msvc{year}_64"
        if self.family is CompilerFamily.MINGW:
            return "mingw_64"
        if self.family is CompilerFamily.CLANG:
            return "clang_64"
        return "gcc_64"

    @property
    def abi(self) -> str:
        """Concrete ABI token used by :func:`abi_matches`."""
        if self.family is CompilerFamily.MSVC:
            return f"msvc-{self.arch}"
        # MinGW, GCC and Clang on Windows/Linux share the libstdc++/libc++ C++ ABI.
        return f"libstdc++-{self.arch}"

    def tool(self) -> tool_mod.Tool:
        return tool_mod.Tool(path=self.cxx_path, version=self.version)

    def to_dict(self) -> dict:
        return {
            "id": self.id,
            "family": self.family.value,
            "c": self.c_path,
            "cxx": self.cxx_path,
            "version": self.version,
            "arch": self.arch,
            "abi": self.abi,
            "runtimeLibDir": self.runtime_lib_dir,
        }


def detect_family_from_path(path: str) -> CompilerFamily:
    """Infer the compiler family from its executable path / name."""
    lowered = path.lower().replace("\\", "/")
    name = Path(path).name.lower()
    if "cl.exe" in name or "/msvc/" in lowered or "vc/tools/msvc" in lowered:
        return CompilerFamily.MSVC
    if "mingw" in lowered or "x86_64-w64-mingw32" in lowered:
        return CompilerFamily.MINGW
    if "clang" in name or "clang" in lowered:
        return CompilerFamily.CLANG
    if name.startswith("g++") or name.startswith("gcc") or "gcc" in lowered:
        return CompilerFamily.GCC
    return CompilerFamily.UNKNOWN


def detect_arch_from_triple(version_text: str, default: str = "x86_64") -> str:
    """Best effort target architecture detection from version output."""
    text = version_text.lower()
    if "x86_64" in text or "amd64" in text or "64-bit" in text:
        return "x86_64"
    if "aarch64" in text or "arm64" in text:
        return "aarch64"
    if "i686" in text or "i386" in text or "32-bit" in text:
        return "i686"
    return default


def abi_matches(compiler: Compiler, qt_abi: str) -> bool:
    """Return True when a compiler may be paired with a Qt kit of ``qt_abi``."""
    # MSVC kits only accept MSVC compilers of the matching arch.
    if qt_abi.startswith("msvc-"):
        return compiler.family is CompilerFamily.MSVC and compiler.abi == qt_abi
    # libstdc++/libc++ kits (mingw_64, gcc_64, clang_64) require matching
    # non-MSVc family and arch.
    if qt_abi.startswith("libstdc++-") or qt_abi.startswith("libc++-"):
        if compiler.family is CompilerFamily.MSVC:
            return False
        return compiler.abi == qt_abi
    return False


def discover_compiler(
    cxx_path: str,
    c_path: Optional[str] = None,
    runner: Optional[proc_mod.Runner] = None,
    runtime_lib_dir: Optional[str] = None,
    origin: str = "auto",
) -> Compiler:
    """Build a :class:`Compiler` from a C++ compiler path, probing its version."""
    family = detect_family_from_path(cxx_path)
    if family is CompilerFamily.UNKNOWN:
        raise BuildError(
            BuildErrorCode.COMPILER_NOT_FOUND,
            f"无法识别编译器类型：{cxx_path}",
            context={"path": cxx_path},
        )
    resolved_c = c_path or _companion_c(cxx_path, family)
    version_text = ""
    if runner is not None:
        result = runner.run([cxx_path, "--version"], timeout=30)
        if result.ok:
            version_text = result.stdout or result.stderr
    version = tool_mod.parse_version(version_text) if version_text else None
    arch = detect_arch_from_triple(version_text) if version_text else "x86_64"
    return Compiler(
        family=family,
        c_path=resolved_c,
        cxx_path=cxx_path,
        version=version,
        arch=arch,
        runtime_lib_dir=runtime_lib_dir,
        origin=origin,
    )


def _companion_c(cxx_path: str, family: CompilerFamily) -> str:
    p = Path(cxx_path)
    if family in (CompilerFamily.GCC, CompilerFamily.MINGW):
        return str(p.parent / (p.stem.replace("g++", "gcc", 1) or "gcc"))
    if family is CompilerFamily.CLANG:
        clang_name = "clang.exe" if p.suffix == ".exe" else "clang"
        return str(p.parent / clang_name)
    if family is CompilerFamily.MSVC:
        return cxx_path  # MSVC uses the same cl.exe for C and C++
    return cxx_path
