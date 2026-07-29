#!/usr/bin/env python3
"""Huayan unified build entry point.

This thin script is launched by the repository root ``build.cmd`` (Windows)
and ``build`` / direct invocation (Linux). It only locates the package and
forwards arguments to the CLI; it performs no toolchain discovery, no CMake
argument assembly and no DLL deployment.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path


def _resolve_package_root() -> Path:
    """Return the directory containing the ``huayan_build`` package."""
    here = Path(__file__).resolve().parent
    # tools/build/huayan_build.py -> tools/build
    return here


def main() -> int:
    package_root = _resolve_package_root()
    if str(package_root) not in sys.path:
        sys.path.insert(0, str(package_root))
    # Allow running from a sub directory: also ensure repo root on path.
    repo_root = _find_repo_root(package_root)
    if repo_root:
        sys.path.insert(0, str(repo_root / "tools" / "build"))

    from huayan_build import cli

    return cli.main()


def _find_repo_root(start: Path) -> Path:
    markers = ("CMakeLists.txt", ".git", "tools/build/config/build-system.json")
    for path in [start, *start.parents]:
        if any((path / m).exists() for m in markers):
            return path
    return Path.cwd()


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:  # pragma: no cover
        sys.exit(130)
