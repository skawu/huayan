#!/usr/bin/env python3
"""Q16 — temp workspace hygiene guard (RB-03).

Fail-closed workspace hygiene scan: implementation mutation is only legal in a
clean, isolated workspace. Local state has authority=false; this guard only
classifies mechanical hygiene facts.

Frozen policy:
- the scratch directory is ``temp/`` (git-ignored) plus ``__pycache__``;
- any git-tracked file inside scratch => violation;
- any scratch-style artifact outside scratch (build caches, editor droppings)
  => violation;
- everything else is clean.
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

SCRATCH_DIRS = ("temp", "__pycache__")
SCRATCH_SUFFIXES = (".pyc", ".pyo", ".tmp", ".log", ".orig", ".rej")


def _git_tracked_files(workspace: Path) -> set[str]:
    proc = subprocess.run(
        ["git", "-C", str(workspace), "ls-files"],
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise RuntimeError(f"git ls-files failed: {proc.stderr[:200]}")
    return set(proc.stdout.splitlines())


def scan_violations(workspace: str | Path) -> list[tuple[str, str]]:
    """Return (path, reason) hygiene violations; [] means clean."""
    ws = Path(workspace)
    if not ws.is_dir():
        raise RuntimeError(f"workspace {ws} is not a directory")
    tracked = _git_tracked_files(ws)
    violations: list[tuple[str, str]] = []
    for rel in sorted(tracked):
        parts = Path(rel).parts
        if parts and parts[0] in SCRATCH_DIRS:
            violations.append((rel, "tracked scratch file"))
            continue
        if Path(rel).suffix in SCRATCH_SUFFIXES:
            violations.append((rel, "scratch artifact tracked"))
    # untracked scratch artifacts outside scratch dirs
    proc = subprocess.run(
        ["git", "-C", str(ws), "status", "--porcelain", "-uall"],
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise RuntimeError(f"git status failed: {proc.stderr[:200]}")
    for line in proc.stdout.splitlines():
        if not line.startswith("??"):
            continue
        rel = line[3:].strip()
        parts = Path(rel).parts
        if parts and parts[0] in SCRATCH_DIRS:
            continue  # allowed scratch location
        if Path(rel).suffix in SCRATCH_SUFFIXES or parts[0] in ("build", "dist"):
            violations.append((rel, "scratch artifact outside temp/"))
    return violations


def assert_clean(workspace: str | Path) -> list[tuple[str, str]]:
    """Raise SystemExit-style RuntimeError when the workspace is unclean."""
    violations = scan_violations(workspace)
    if violations:
        raise RuntimeError(
            "Q16 workspace hygiene BLOCK: "
            + "; ".join(f"{p} ({r})" for p, r in violations[:8]))
    return violations


def main(argv: list[str] | None = None) -> int:
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--workspace", required=True)
    args = p.parse_args(argv)
    try:
        violations = scan_violations(args.workspace)
    except RuntimeError as exc:
        print(f"Q16-UNREADABLE {exc}")
        return 2
    if violations:
        for path, reason in violations:
            print(f"VIOLATION {path} {reason}")
        return 1
    print("Q16-CLEAN")
    return 0


if __name__ == "__main__":
    sys.exit(main())
