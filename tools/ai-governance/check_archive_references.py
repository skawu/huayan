#!/usr/bin/env python3
"""Check active docs for archive references without traceability context."""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from pathlib import Path

DEFAULT_ROOTS = ["README.md", "README_CN.md", "AGENTS.md", "docs"]
ARCHIVE_RE = re.compile(r"(?:^|[\s`'\"(])(?:(?:\.\./)+)?(?:docs/)?archive/")
TRACE_CONTEXT_RE = re.compile(r"archive|Archive|Historical|historical|trace|migration|归档|历史|追溯|迁移|只读|不作为|参考")


def iter_markdown(root: Path, targets: list[str]) -> list[Path]:
    files: list[Path] = []
    for target in targets:
        path = root / target
        if not path.exists():
            continue
        if path.is_file() and path.suffix == ".md":
            files.append(path)
        elif path.is_dir():
            files.extend(p for p in path.rglob("*.md") if p.is_file())
    return sorted(set(files))


def is_archive_doc(path: Path) -> bool:
    """Return true only for the repository-level historical archive root."""
    return path.as_posix().startswith("archive/")


def check_file(path: Path) -> list[str]:
    if is_archive_doc(path):
        return []
    issues: list[str] = []
    text = path.read_text(encoding="utf-8")
    for line_no, line in enumerate(text.splitlines(), start=1):
        if ARCHIVE_RE.search(line) and not TRACE_CONTEXT_RE.search(line):
            issues.append(f"{path}:{line_no}: archive reference lacks traceability context: {line.strip()[:160]}")
    return issues


def main() -> int:
    parser = argparse.ArgumentParser(description="Check active docs for archive references.")
    parser.add_argument("paths", nargs="*", default=DEFAULT_ROOTS)
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()

    root = Path.cwd()
    issues: list[str] = []
    for path in iter_markdown(root, args.paths):
        issues.extend(check_file(path.relative_to(root)))

    if issues:
        print("Archive reference issues:", file=sys.stderr)
        for issue in issues:
            print(f"- {issue}", file=sys.stderr)
        return 1 if args.strict else 0

    print("Archive reference check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
