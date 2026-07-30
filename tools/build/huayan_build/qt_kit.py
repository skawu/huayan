"""Qt Kit discovery and selection.

The orchestrator anchors the entire toolchain on the host Qt Kit: Qt
version + modules, the matching C/C++ compiler (same ABI), CMake and Ninja.
This module isolates *how* candidates are discovered (filesystem, env vars,
``qtpaths6``, ``vswhere``, registry) behind :class:`KitProbe`, while the
*pure* selection rules (version match, priority order, ambiguity fail) live
in :func:`select_qt_kit` and are exhaustively unit tested with fixtures.

A "Kit" uniquely ties together:

    Qt version + Qt cmake package + compiler family/ABI + CMake + Ninja + arch

The selection must be repeatable, explainable and never silently mix a Qt
installation with an incompatible compiler's runtime libraries.
"""

from __future__ import annotations

import os
import re
import shutil
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from . import cmake_discovery
from . import compiler as compiler_mod
from .errors import BuildError, BuildErrorCode
from . import log as log_mod
from . import local_override as override_mod
from . import ninja as ninja_mod
from . import proc as proc_mod
from . import tool as tool_mod
from . import toolsearch
from . import versioning


@dataclass
class QtKitCandidate:
    """A partially discovered Qt installation (compiler not yet resolved)."""

    kit_id: str
    qt_version: str
    qt_prefix: str
    qt_cmake_package_dir: str
    qt_plugins_dir: Optional[str] = None
    qt_qml_dir: Optional[str] = None
    origin: str = "auto"

    @property
    def abi(self) -> str:
        if self.kit_id.startswith("msvc"):
            return f"msvc-{_arch_from_kit(self.kit_id)}"
        return f"libstdc++-{_arch_from_kit(self.kit_id)}"


@dataclass
class QtKit:
    """A fully resolved, build-ready Qt Kit."""

    kit_id: str
    qt_version: str
    qt_prefix: str
    qt_cmake_package_dir: str
    compiler: compiler_mod.Compiler
    cmake: tool_mod.Tool
    ninja: tool_mod.Tool
    qt_plugins_dir: Optional[str] = None
    qt_qml_dir: Optional[str] = None
    arch: str = "x86_64"
    abi: str = ""
    origin: str = "auto"

    def to_dict(self) -> dict:
        return {
            "kitId": self.kit_id,
            "qtVersion": self.qt_version,
            "qtPrefix": self.qt_prefix,
            "qtCMakePackageDir": self.qt_cmake_package_dir,
            "qtPluginsDir": self.qt_plugins_dir,
            "qtQmlDir": self.qt_qml_dir,
            "arch": self.arch,
            "abi": self.abi,
            "compiler": self.compiler.to_dict(),
            "cmake": self.cmake.to_dict(),
            "ninja": self.ninja.to_dict(),
            "origin": self.origin,
        }


def _arch_from_kit(kit_id: str) -> str:
    if "arm" in kit_id or "aarch" in kit_id:
        return "aarch64"
    return "x86_64"


def kit_id_from_prefix(prefix: str, host_os: str) -> str:
    """Derive the kit id from a Qt installation prefix path.

    The kit id must stay unique per *toolchain family + architecture*: an
    official Qt online-installer host commonly ships ``msvc2022_64`` next to
    ``msvc2022_arm64`` and ``mingw_64`` next to ``llvm-mingw_64``. Collapsing
    those onto a single id makes two physically different kits look identical
    and the ambiguity policy then fails a perfectly valid machine.
    """
    name = Path(prefix).name.lower()
    arch_suffix = "arm64" if ("arm64" in name or "aarch64" in name) else "64"
    if "llvm-mingw" in name or "llvm_mingw" in name:
        return f"llvm-mingw_{arch_suffix}"
    if "mingw" in name:
        return f"mingw_{arch_suffix}"
    if "msvc" in name:
        m = re.search(r"msvc(\d+)", name)
        year = m.group(1) if m else "2022"
        return f"msvc{year}_{arch_suffix}"
    if "clang" in name:
        return f"clang_{arch_suffix}"
    if "gcc" in name:
        return f"gcc_{arch_suffix}"
    # Default by platform: Linux system Qt is gcc; Windows fallback unknown.
    return "gcc_64" if host_os != "windows" else "mingw_64"


# --------------------------------------------------------------------------
# Pure selection logic (fully unit tested with fixtures).
# --------------------------------------------------------------------------

def select_qt_kit(
    candidates: list[QtKitCandidate],
    policy: object,
    required_qt_version: str,
    host_os: str,
    kit_selector: str,
) -> QtKitCandidate:
    """Choose one candidate using the frozen priority + ambiguity rules.

    Args:
        candidates: All discovered Qt candidates.
        policy: Object exposing ``windows_preferred_kits``,
            ``linux_preferred_kits`` and ``ambiguity_policy``.
        required_qt_version: Required Qt version prefix (e.g. ``6.8.3``).
        host_os: ``windows`` or ``linux``.
        kit_selector: Explicit kit id or ``host-auto``.

    Returns:
        The selected :class:`QtKitCandidate`.

    Raises:
        BuildError: ``QT_NOT_FOUND`` when no version match, ``QT_KIT_AMBIGUOUS``
            when multiple equally-preferred kits cannot be disambiguated.
    """
    matched = [c for c in candidates if versioning.version_match(c.qt_version, required_qt_version)]
    if not matched:
        raise BuildError(
            BuildErrorCode.QT_NOT_FOUND,
            f"未找到满足 Qt {required_qt_version} 的 Kit。",
            context={
                "required": required_qt_version,
                "found": [f"{c.kit_id}@{c.qt_version}" for c in candidates],
            },
        )

    if kit_selector and kit_selector != "host-auto":
        priority = [kit_selector]
    else:
        priority = (
            list(policy.windows_preferred_kits)
            if host_os == "windows"
            else list(policy.linux_preferred_kits)
        )

    def score(candidate: QtKitCandidate) -> int:
        try:
            return priority.index(candidate.kit_id)
        except ValueError:
            return len(priority)

    matched.sort(key=score)
    best_score = score(matched[0])
    tied = [c for c in matched if score(c) == best_score]

    if len(tied) > 1:
        if getattr(policy, "ambiguity_policy", "fail") == "fail":
            raise BuildError(
                BuildErrorCode.QT_KIT_AMBIGUOUS,
                f"发现 {len(tied)} 个同优先级 Qt Kit 且无法消歧。",
                context={"candidates": [c.kit_id for c in tied], "selector": kit_selector},
            )
    return matched[0]


def find_compiler_for_kit(
    kit_id: str,
    host_os: str,
    runner: proc_mod.Runner,
    override: Optional[override_mod.LocalOverride] = None,
) -> compiler_mod.Compiler:
    """Locate the C/C++ compiler that belongs to a chosen Kit id."""
    if override and override.compiler_cxx:
        return compiler_mod.discover_compiler(
            override.compiler_cxx,
            c_path=override.compiler_c,
            runner=runner,
            runtime_lib_dir=override.compiler_runtime_lib_dir,
            origin="local-override",
        )

    if kit_id.startswith("msvc"):
        return _find_msvc_compiler(runner)
    if kit_id.startswith("llvm-mingw"):
        # llvm-mingw kits are clang based; routing them to the GCC finder would
        # silently pair a Qt build with a foreign toolchain.
        return _find_clang_compiler(runner)
    if kit_id.startswith("mingw"):
        return _find_mingw_compiler(runner)
    if kit_id.startswith("clang"):
        return _find_clang_compiler(runner)
    return _find_gcc_compiler(runner)


def _locate_program(runner: proc_mod.Runner, names: tuple[str, ...]) -> Optional[str]:
    """Resolve a program path via the injected runner first (so tests can fake
    discovery without a real toolchain), falling back to ``shutil.which`` on the
    real host. This decouples ``find_compiler_for_kit`` from the host PATH.
    """
    for name in names:
        if runner is not None:
            found = runner.find_program(name)
            if found:
                return found
        found = shutil.which(name)
        if found:
            return found
    return None


def _find_gcc_compiler(runner: proc_mod.Runner) -> compiler_mod.Compiler:
    path = _locate_program(runner, ("g++", "gcc"))
    if not path:
        raise BuildError(BuildErrorCode.COMPILER_NOT_FOUND, "未找到 GCC (g++)。")
    return compiler_mod.discover_compiler(path, runner=runner, origin="system")


def _find_clang_compiler(runner: proc_mod.Runner) -> compiler_mod.Compiler:
    path = _locate_program(runner, ("clang++", "clang"))
    if not path:
        raise BuildError(BuildErrorCode.COMPILER_NOT_FOUND, "未找到 Clang (clang++)。")
    return compiler_mod.discover_compiler(path, runner=runner, origin="system")


def _find_mingw_compiler(runner: proc_mod.Runner) -> compiler_mod.Compiler:
    # Prefer a MinGW g++ on PATH (x86_64-w64-mingw32-g++ or g++.exe in a mingw tree).
    for name in ("x86_64-w64-mingw32-g++.exe", "x86_64-w64-mingw32-g++", "g++.exe", "g++"):
        path = _locate_program(runner, (name,))
        if path and compiler_mod.detect_family_from_path(path) is compiler_mod.CompilerFamily.MINGW:
            return compiler_mod.discover_compiler(path, runner=runner, origin="system")
    raise BuildError(BuildErrorCode.COMPILER_NOT_FOUND, "未找到 MinGW 编译器。")


def _find_msvc_compiler(runner: proc_mod.Runner) -> compiler_mod.Compiler:
    # vswhere is the canonical locator for Visual Studio / Build Tools.
    vswhere = shutil.which("vswhere") or (
        r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    )
    if vswhere and Path(vswhere).exists():
        result = runner.run(
            [
                vswhere,
                "-latest",
                "-products",
                "*",
                "-requires",
                "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                "-property",
                "installationPath",
            ],
            timeout=60,
        )
        if result.ok and result.stdout.strip():
            vs_root = result.stdout.strip().splitlines()[0].strip()
            cl = Path(vs_root) / "VC" / "Tools" / "MSVC"
            if cl.exists():
                versions = sorted(cl.iterdir(), reverse=True)
                if versions:
                    cl_exe = versions[0] / "bin" / "Hostx64" / "x64" / "cl.exe"
                    if cl_exe.exists():
                        return compiler_mod.discover_compiler(
                            str(cl_exe), runner=runner, origin="vswhere"
                        )
    # Fallback: trusting a cl.exe already on PATH (e.g. in a VS developer shell).
    cl_path = shutil.which("cl.exe")
    if cl_path:
        return compiler_mod.discover_compiler(cl_path, runner=runner, origin="path")
    raise BuildError(
        BuildErrorCode.COMPILER_NOT_FOUND,
        "未找到 MSVC 2022 编译器（vswhere 或 Developer Command Prompt）。",
    )


# --------------------------------------------------------------------------
# Probe abstraction: produces QtKitCandidate lists from the real host.
# --------------------------------------------------------------------------

class KitProbe:
    """Discovers Qt Kit candidates from the host machine."""

    def discover(self, host_os: str, override: override_mod.LocalOverride) -> list[QtKitCandidate]:
        raise NotImplementedError


class RealKitProbe(KitProbe):
    """Filesystem / environment / command based Qt discovery."""

    def discover(self, host_os: str, override: override_mod.LocalOverride) -> list[QtKitCandidate]:
        candidates: list[QtKitCandidate] = []

        # 1) Explicit override wins.
        if override.qt_prefix or override.qt_cmake_package_dir:
            candidates.append(self._from_override(override, host_os))
            return candidates

        # 2) Environment variables.
        # install-qt-action (and friends) expose the Qt location via several
        # variables. Qt6_DIR points at the cmake package dir (.../lib/cmake/Qt6);
        # QT_ROOT_DIR / QT_DIR / QTDIR point at the installation prefix. On CI,
        # Qt6_DIR is reliably set but QT_ROOT_DIR (the prefix) is the most
        # robust single signal. _from_prefix tolerates both shapes.
        for env_name in ("QT_ROOT_DIR", "QTDIR", "QT_DIR", "Qt6_DIR"):
            value = os.environ.get(env_name)
            if value:
                cand = self._from_prefix(value, host_os, origin=f"env:{env_name}")
                if cand:
                    candidates.append(cand)

        # 3) Platform specific scanners.
        if host_os == "windows":
            candidates.extend(self._windows_common_dirs())
            candidates.extend(self._windows_qtpaths())
        else:
            candidates.extend(self._linux_qtpaths())
            candidates.extend(self._linux_common_dirs())

        # Deduplicate by cmake package dir.
        seen: set[str] = set()
        unique: list[QtKitCandidate] = []
        for cand in candidates:
            if cand.qt_cmake_package_dir in seen:
                continue
            seen.add(cand.qt_cmake_package_dir)
            unique.append(cand)
        logger = log_mod.get_logger()
        for cand in unique:
            logger.debug(
                "[kit-probe] candidate %s @ %s origin=%s cmake=%s",
                cand.kit_id, cand.qt_version, cand.origin, cand.qt_cmake_package_dir,
            )
        if not unique:
            logger.debug(
                "[kit-probe] no Qt candidate found. GITHUB_WORKSPACE=%s RUNNER_WORKSPACE=%s",
                os.environ.get("GITHUB_WORKSPACE"), os.environ.get("RUNNER_WORKSPACE"),
            )
        return unique

    def _from_override(self, override: override_mod.LocalOverride, host_os: str):
        prefix = override.qt_prefix or ""
        cmake_dir = override.qt_cmake_package_dir or os.path.join(prefix, "lib", "cmake", "Qt6")
        if not Path(cmake_dir).exists() and not override.qt_cmake_package_dir:
            # Allow override by prefix only; trust it.
            pass
        kit_id = (
            override.compiler_id
            or (kit_id_from_prefix(prefix, host_os) if prefix else "gcc_64")
        )
        return QtKitCandidate(
            kit_id=kit_id,
            qt_version=override.qt_version or "6.8.3",
            qt_prefix=prefix,
            qt_cmake_package_dir=cmake_dir,
            qt_plugins_dir=override.qt_plugins_dir,
            qt_qml_dir=override.qt_qml_dir,
            origin="local-override",
        )

    def _from_prefix(
        self, prefix: str, host_os: str, origin: str, allow_recursive: bool = True
    ) -> Optional[QtKitCandidate]:
        prefix_path = Path(prefix)
        logger = log_mod.get_logger()
        # Locate the Qt6 cmake package dir. Qt6Config.cmake lives in
        # <prefix>/lib/cmake/Qt6 (or lib64/cmake/Qt6) for a normal prefix;
        # install-qt-action may point Qt6_DIR directly at that dir, or at the
        # install prefix. Fall back to a bounded filesystem search -- but only
        # for explicit, specific prefixes (an env var or a concrete kit dir),
        # never for broad system roots like /usr which would recurse into
        # protected subtrees and raise PermissionError.
        cmake_dir = self._locate_qt6_cmake_dir(prefix_path, allow_recursive=allow_recursive)
        if cmake_dir is None:
            logger.debug("[kit-probe] %s: no Qt6Config.cmake under %s", origin, prefix)
            return None
        version = _read_qt_version(cmake_dir)
        if not version:
            logger.debug("[kit-probe] %s: unreadable Qt version at %s", origin, cmake_dir)
            return None
        # Resolve the installation prefix that owns the plugins/ and qml/ trees.
        norm = str(cmake_dir).replace("\\", "/").rstrip("/")
        if norm.endswith("/lib/cmake/Qt6") or norm.endswith("/lib64/cmake/Qt6"):
            qt_prefix = cmake_dir.parent.parent.parent
        elif norm.endswith("/CMake"):
            qt_prefix = cmake_dir.parent
        else:
            qt_prefix = prefix_path
        kit_id = kit_id_from_prefix(str(qt_prefix), host_os)
        plugins = qt_prefix / "plugins"
        qml = qt_prefix / "qml"
        return QtKitCandidate(
            kit_id=kit_id,
            qt_version=version,
            qt_prefix=str(qt_prefix),
            qt_cmake_package_dir=str(cmake_dir),
            qt_plugins_dir=str(plugins) if plugins.exists() else None,
            qt_qml_dir=str(qml) if qml.exists() else None,
            origin=origin,
        )

    def _locate_qt6_cmake_dir(self, prefix_path: Path, allow_recursive: bool = True) -> Optional[Path]:
        """Find the directory containing Qt6Config.cmake for a prefix or dir."""
        direct = (
            prefix_path / "lib" / "cmake" / "Qt6",
            prefix_path / "lib64" / "cmake" / "Qt6",
            prefix_path / "CMake",
            prefix_path,  # value already points at the cmake package dir
        )
        for cand in direct:
            if _safe_exists(cand / "Qt6Config.cmake") or \
               _safe_exists(cand / "Qt6ConfigVersion.cmake") or \
               _safe_exists(cand / "Qt6ConfigVersionImpl.cmake"):
                return cand
        # Last resort: bounded recursive search (depth <= 4) -- only for
        # explicit, specific prefixes, never broad system roots.
        if allow_recursive:
            return self._find_qt6_config(prefix_path, max_depth=4)
        return None

    def _find_qt6_config(self, root: Path, max_depth: int = 4) -> Optional[Path]:
        stack = [(root, 0)]
        while stack:
            d, depth = stack.pop()
            if depth > max_depth:
                continue
            if _safe_exists(d / "Qt6Config.cmake"):
                return d
            try:
                for child in d.iterdir():
                    if child.is_dir():
                        stack.append((child, depth + 1))
            except OSError:
                continue
        return None


    def _windows_common_dirs(self) -> list[QtKitCandidate]:
        out: list[QtKitCandidate] = []
        roots = [
            Path("C:/Qt"),
            Path(os.environ.get("Qt6_DIR", "C:/Qt/6.8.3")),
        ]
        for root in roots:
            if not root.exists():
                continue
            # Scan C:/Qt/<version>/<kit>
            for version_dir in root.iterdir():
                if not version_dir.is_dir():
                    continue
                for kit_dir in version_dir.iterdir():
                    if kit_dir.is_dir():
                        cand = self._from_prefix(str(kit_dir), "windows", origin="filesystem")
                        if cand:
                            out.append(cand)
        # install-qt-action default install roots (GITHUB_WORKSPACE/Qt, RUNNER_WORKSPACE/Qt)
        # plus the parent of GITHUB_WORKSPACE (which equals RUNNER_WORKSPACE when set,
        # guarding against RUNNER_WORKSPACE being unset on some runner images).
        ws_roots = []
        for ws_env in ("GITHUB_WORKSPACE", "RUNNER_WORKSPACE"):
            ws = os.environ.get(ws_env)
            if ws:
                ws_roots.append(Path(ws))
        gh_ws = os.environ.get("GITHUB_WORKSPACE")
        if gh_ws:
            ws_roots.append(Path(gh_ws).parent)
        seen_ws: set[str] = set()
        for ws in ws_roots:
            key = str(ws).replace("\\", "/").rstrip("/")
            if key in seen_ws:
                continue
            seen_ws.add(key)
            qt_root = ws / "Qt"
            if qt_root.exists():
                out.extend(self._scan_qt_root(qt_root, "windows", "install-qt-action"))
        return out

    def _windows_qtpaths(self) -> list[QtKitCandidate]:
        return self._qtpaths("windows")

    def _linux_qtpaths(self) -> list[QtKitCandidate]:
        return self._qtpaths("linux")

    def _qtpaths(self, host_os: str) -> list[QtKitCandidate]:
        out: list[QtKitCandidate] = []
        binary = "qtpaths6" if host_os != "windows" else "qtpaths6.exe"
        path = shutil.which(binary)
        if not path:
            return out
        prefix = _qtpaths_query(path, "QT_INSTALL_PREFIX")
        if prefix:
            cand = self._from_prefix(prefix, host_os, origin="qtpaths6")
            if cand:
                out.append(cand)
        return out

    def _linux_common_dirs(self) -> list[QtKitCandidate]:
        out: list[QtKitCandidate] = []
        # Broad system roots: only the well-known fixed cmake locations, never
        # a recursive walk (would descend into protected dirs -> PermissionError).
        for prefix in ("/usr", "/usr/local"):
            cand = self._from_prefix(prefix, "linux", origin="filesystem", allow_recursive=False)
            if cand:
                out.append(cand)
        # Custom Qt installs under /opt/Qt/<version>/<kit>
        opt_qt = Path("/opt/Qt")
        if opt_qt.exists():
            for version_dir in opt_qt.iterdir():
                if not version_dir.is_dir():
                    continue
                for kit_dir in version_dir.iterdir():
                    if kit_dir.is_dir():
                        cand = self._from_prefix(str(kit_dir), "linux", origin="filesystem")
                        if cand:
                            out.append(cand)
        # install-qt-action default install roots (GITHUB_WORKSPACE/Qt, RUNNER_WORKSPACE/Qt)
        # plus the parent of GITHUB_WORKSPACE (which equals RUNNER_WORKSPACE when set,
        # guarding against RUNNER_WORKSPACE being unset on some runner images).
        ws_roots = []
        for ws_env in ("GITHUB_WORKSPACE", "RUNNER_WORKSPACE"):
            ws = os.environ.get(ws_env)
            if ws:
                ws_roots.append(Path(ws))
        gh_ws = os.environ.get("GITHUB_WORKSPACE")
        if gh_ws:
            ws_roots.append(Path(gh_ws).parent)
        seen_ws: set[str] = set()
        for ws in ws_roots:
            key = str(ws).replace("\\", "/").rstrip("/")
            if key in seen_ws:
                continue
            seen_ws.add(key)
            qt_root = ws / "Qt"
            if qt_root.exists():
                out.extend(self._scan_qt_root(qt_root, "linux", "install-qt-action"))
        return out

    def _scan_qt_root(self, qt_root: Path, host_os: str, origin: str) -> list[QtKitCandidate]:
        """Scan <qt_root>/<version>/<kit> for Qt installations."""
        out: list[QtKitCandidate] = []
        if not qt_root.exists():
            return out
        for version_dir in qt_root.iterdir():
            if not version_dir.is_dir():
                continue
            for kit_dir in version_dir.iterdir():
                if kit_dir.is_dir():
                    cand = self._from_prefix(str(kit_dir), host_os, origin=origin)
                    if cand:
                        out.append(cand)
        return out


def _safe_exists(path: Path) -> bool:
    """``Path.exists()`` that swallows permission/OS errors (e.g. descending
    into protected dirs such as /usr/lib/ssl/private during a broad scan)."""
    try:
        return path.exists()
    except OSError:
        return False


def _qtpaths_query(binary: str, key: str) -> Optional[str]:
    try:
        import subprocess

        result = subprocess.run(
            [binary, f"--query", key],
            capture_output=True,
            text=True,
            timeout=30,
            encoding="utf-8",
            errors="replace",
        )
        if result.returncode == 0:
            return result.stdout.strip().splitlines()[0].strip() or None
    except Exception:
        return None
    return None


def _read_qt_version(cmake_dir: Path) -> Optional[str]:
    """Read the Qt version from a cmake package dir.

    In Qt6 the version is published in one of:
      * ``Qt6ConfigVersion.cmake``     -- older / some bundle layouts.
      * ``Qt6ConfigVersionImpl.cmake`` -- the common Qt6.x convention where the
        main file only ``include()`` s the *Impl file that actually sets
        ``PACKAGE_VERSION``. Reading only the main file yields no version on
        official Qt6 installs, which is exactly why discovery failed on CI.

    The value may be quoted (``"6.8.3"``) or unquoted.
    """
    for name in ("Qt6ConfigVersion.cmake", "Qt6ConfigVersionImpl.cmake"):
        version_file = cmake_dir / name
        if not version_file.exists():
            continue
        try:
            text = version_file.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        m = re.search(r'PACKAGE_VERSION\s+"([\d.]+)"', text) or \
            re.search(r'PACKAGE_VERSION\s+([\d.]+)', text)
        if m:
            return m.group(1)
    return None


# --------------------------------------------------------------------------
# Assembly: turn a selected candidate into a ready QtKit.
# --------------------------------------------------------------------------

def assemble_kit(
    candidate: QtKitCandidate,
    repo: object,
    override: override_mod.LocalOverride,
    policy_min_cmake: str,
    policy_min_ninja: str,
    runner: proc_mod.Runner,
    host_os: str,
) -> QtKit:
    """Resolve compiler, CMake and Ninja for a selected candidate."""
    compiler = find_compiler_for_kit(candidate.kit_id, host_os, runner, override)
    if not compiler_mod.abi_matches(compiler, candidate.abi):
        raise BuildError(
            BuildErrorCode.COMPILER_ABI_MISMATCH,
            f"编译器 ABI ({compiler.abi}) 与 Qt Kit ABI ({candidate.abi}) 不匹配。",
            context={"compiler": compiler.id, "kit": candidate.kit_id},
        )
    tool_dirs = toolsearch.qt_bundled_tool_dirs(candidate.qt_prefix)
    cmake = cmake_discovery.find_cmake(
        policy_min_cmake, runner=runner, override_path=override.cmake, search_dirs=tool_dirs
    )
    ninja = ninja_mod.find_ninja(
        policy_min_ninja, runner=runner, override_path=override.ninja, search_dirs=tool_dirs
    )
    return QtKit(
        kit_id=candidate.kit_id,
        qt_version=candidate.qt_version,
        qt_prefix=candidate.qt_prefix,
        qt_cmake_package_dir=candidate.qt_cmake_package_dir,
        compiler=compiler,
        cmake=cmake,
        ninja=ninja,
        qt_plugins_dir=candidate.qt_plugins_dir,
        qt_qml_dir=candidate.qt_qml_dir,
        arch=_arch_from_kit(candidate.kit_id),
        abi=candidate.abi,
        origin=candidate.origin,
    )


# Minimum Ninja version mandated by the build system design (generator: Ninja).
MINIMUM_NINJA_VERSION = "1.10"


def discover_kit(
    repo: object,
    override: override_mod.LocalOverride,
    config: object,
    runner: proc_mod.Runner,
    host_os: str,
    kit_selector: str,
    probe: Optional[KitProbe] = None,
) -> QtKit:
    """End-to-end: probe candidates, select one, assemble the full kit."""
    probe = probe or RealKitProbe()
    candidates = probe.discover(host_os, override)
    selected = select_qt_kit(
        candidates,
        config.kit_policy,
        config.required_qt_version,
        host_os,
        kit_selector,
    )
    return assemble_kit(
        selected,
        repo,
        override,
        config.minimum_cmake_version,
        MINIMUM_NINJA_VERSION,
        runner,
        host_os,
    )
