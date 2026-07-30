"""Kit adjacent tool lookup.

``PATH`` is not the only legitimate place where a correctly provisioned host
keeps its build tools: the official Qt online installer ships CMake and Ninja
under ``<QtRoot>/Tools/CMake_64/bin`` and ``<QtRoot>/Tools/Ninja`` without
touching ``PATH``. Discovery therefore falls back to a small, explicit list of
Kit adjacent directories instead of failing such a machine.

The lookup stays deliberately dumb (no recursion, no globbing, no network) so
that it remains predictable and unit testable.
"""

from __future__ import annotations

import os
from pathlib import Path
from typing import Iterable, Optional, Sequence


# Executable suffixes probed on Windows; POSIX hosts use the bare name.
_WINDOWS_SUFFIXES = (".exe", ".cmd", ".bat", "")
_POSIX_SUFFIXES = ("",)


def _suffixes() -> tuple[str, ...]:
    return _WINDOWS_SUFFIXES if os.name == "nt" else _POSIX_SUFFIXES


def find_in_dirs(names: Iterable[str], dirs: Optional[Sequence[str]]) -> Optional[str]:
    """Return the first ``names`` entry found in ``dirs`` (or ``None``)."""
    if not dirs:
        return None
    for directory in dirs:
        if not directory:
            continue
        base = Path(directory)
        for name in names:
            for suffix in _suffixes():
                candidate = base / f"{name}{suffix}"
                try:
                    if candidate.is_file():
                        return str(candidate)
                except OSError:
                    continue
    return None


def qt_bundled_tool_dirs(qt_prefix: str) -> list[str]:
    """Directories where a Qt installation keeps its bundled build tools.

    ``qt_prefix`` is the Kit prefix (``<QtRoot>/<version>/<kit>``), so the
    installer root is two levels up. Both layouts are probed because a custom
    ``/opt/Qt/6.8.3/gcc_64`` install may also place Tools one level up.
    """
    if not qt_prefix:
        return []
    prefix = Path(qt_prefix)
    roots: list[Path] = []
    for ancestor in (prefix.parent.parent, prefix.parent, prefix):
        tools = ancestor / "Tools"
        roots.extend(
            (
                tools / "Ninja",
                tools / "CMake_64" / "bin",
                tools / "CMake" / "bin",
            )
        )
    roots.append(prefix / "bin")
    seen: set[str] = set()
    out: list[str] = []
    for root in roots:
        key = str(root)
        if key in seen:
            continue
        seen.add(key)
        out.append(key)
    return out
