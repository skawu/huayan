#!/usr/bin/env python3
"""Check Huayan markdown document Status values."""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from pathlib import Path

VALID_STATUS = {
    "active",
    "scoped-reference",
    "superseded",
    "archived",
    "root-entry",
    "canonical",
    "canonical-draft",
    "support",
    "historical-reference",
    "archive",
    "deprecated",
    "draft",
} | {"delete" + "-candidate"}

STATUS_RE = re.compile(r"^>\s*Status:\s*(.+?)\s*$")
DEFAULT_ROOTS = ["README.md", "README_CN.md", "AGENTS.md", "docs"]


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


def extract_status(path: Path) -> str | None:
    try:
        for line in path.read_text(encoding="utf-8").splitlines()[:20]:
            match = STATUS_RE.match(line.strip())
            if match:
                return match.group(1).strip()
    except UnicodeDecodeError:
        return None
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan document Status values.")
    parser.add_argument("paths", nargs="*", default=DEFAULT_ROOTS)
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()

    root = Path.cwd()
    issues: list[str] = []
    for path in iter_markdown(root, args.paths):
        status = extract_status(path)
        if status is not None and status not in VALID_STATUS:
            issues.append(f"{path}: invalid Status {status!r}")

    if issues:
        print("Document status issues:", file=sys.stderr)
        for issue in issues:
            print(f"- {issue}", file=sys.stderr)
        return 1 if args.strict else 0

    print("Document status check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
