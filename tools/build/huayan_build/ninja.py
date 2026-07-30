"""Ninja discovery and minimum-version enforcement."""

from __future__ import annotations

import shutil
from typing import Optional, Sequence

from . import proc as proc_mod
from . import tool as tool_mod
from .errors import BuildError, BuildErrorCode
from . import versioning
from .toolsearch import find_in_dirs


def find_ninja(
    minimum_version: str,
    runner: Optional[proc_mod.Runner] = None,
    override_path: Optional[str] = None,
    search_dirs: Optional[Sequence[str]] = None,
) -> tool_mod.Tool:
    """Locate a Ninja satisfying ``minimum_version``.

    Search order: explicit override, ``PATH``, then Kit adjacent directories
    (``search_dirs``). The official Qt online installer ships Ninja under
    ``<QtRoot>/Tools/Ninja`` and does *not* add it to ``PATH``; refusing to
    look there would fail a perfectly provisioned host.

    The build system design mandates Ninja as the generator, so a missing or
    too-old Ninja is a hard failure (no Makefile fallback).
    """
    candidate: Optional[str] = None
    if override_path:
        candidate = override_path
    else:
        candidate = None
        for name in ("ninja", "ninja-build"):
            found = runner.find_program(name) if runner is not None else None
            if not found:
                found = shutil.which(name)
            if found:
                candidate = found
                break
        if not candidate:
            candidate = find_in_dirs(("ninja", "ninja-build"), search_dirs)

    if not candidate:
        raise BuildError(
            BuildErrorCode.NINJA_NOT_FOUND,
            "未在 PATH、Kit 附带目录或本机覆盖中找到 Ninja。",
            context={
                "minimumVersion": minimum_version,
                "searchDirs": list(search_dirs or []),
            },
        )

    version: Optional[str] = None
    if runner is not None:
        result = runner.run([candidate, "--version"], timeout=30)
        if result.ok:
            # Ninja prints "1.11.1" (or "1.11.1.git") on the first line.
            version = tool_mod.parse_version(result.stdout or result.stderr)

    if version is None:
        return tool_mod.Tool(path=candidate, version=None)

    if not versioning.version_at_least(version, minimum_version):
        raise BuildError(
            BuildErrorCode.NINJA_NOT_FOUND,
            f"Ninja 版本 {version} 低于最低要求 {minimum_version}。",
            context={"found": version, "minimum": minimum_version},
        )
    return tool_mod.Tool(path=candidate, version=version)
