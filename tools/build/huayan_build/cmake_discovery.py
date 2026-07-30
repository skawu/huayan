"""CMake discovery and minimum-version enforcement."""

from __future__ import annotations

import shutil
from typing import Optional, Sequence

from . import proc as proc_mod
from . import tool as tool_mod
from .errors import BuildError, BuildErrorCode
from . import versioning
from .toolsearch import find_in_dirs


def find_cmake(
    minimum_version: str,
    runner: Optional[proc_mod.Runner] = None,
    override_path: Optional[str] = None,
    search_dirs: Optional[Sequence[str]] = None,
) -> tool_mod.Tool:
    """Locate a CMake satisfying ``minimum_version``.

    Search order: explicit override, ``PATH`` (``cmake`` / ``cmake3``), then
    Kit adjacent directories such as ``<QtRoot>/Tools/CMake_64/bin``.
    """
    candidate: Optional[str] = None
    if override_path:
        candidate = override_path
    else:
        for name in ("cmake", "cmake3"):
            found = runner.find_program(name) if runner is not None else None
            if not found:
                found = shutil.which(name)
            if found:
                candidate = found
                break
        if not candidate:
            candidate = find_in_dirs(("cmake", "cmake3"), search_dirs)

    if not candidate:
        raise BuildError(
            BuildErrorCode.CMAKE_NOT_FOUND,
            "未在 PATH、Kit 附带目录或本机覆盖中找到 CMake。",
            context={
                "minimumVersion": minimum_version,
                "searchDirs": list(search_dirs or []),
            },
        )

    version: Optional[str] = None
    if runner is not None:
        result = runner.run([candidate, "--version"], timeout=30)
        if result.ok:
            version = tool_mod.parse_version(result.stdout or result.stderr)

    if version is None:
        # Cannot verify version without execution; trust the override/path.
        return tool_mod.Tool(path=candidate, version=None)

    if not versioning.version_at_least(version, minimum_version):
        raise BuildError(
            BuildErrorCode.CMAKE_NOT_FOUND,
            f"CMake 版本 {version} 低于最低要求 {minimum_version}。",
            context={"found": version, "minimum": minimum_version},
        )
    return tool_mod.Tool(path=candidate, version=version)
