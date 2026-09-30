#!/usr/bin/env python3
"""Check Huayan markdown document metadata headers.

Default mode is advisory. Use --strict to return non-zero only for missing
required metadata fields. Recommended fields are reported as warnings.
"""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import sys
from pathlib import Path

REQUIRED_FIELDS = ["Status", "Language", "Maintainer", "Last updated"]
RECOMMENDED_FIELDS = ["Pair", "Issue"]
CHECK_ROOTS = ["README.md", "README_CN.md", "AGENTS.md", "docs"]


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


def header_lines(path: Path, max_lines: int = 20) -> list[str]:
    try:
        return path.read_text(encoding="utf-8").splitlines()[:max_lines]
    except UnicodeDecodeError:
        return []


def field_present(lines: list[str], field: str) -> bool:
    prefix = f"> {field}:"
    return any(line.strip().startswith(prefix) for line in lines)


def should_require_metadata(path: Path) -> bool:
    text_path = path.as_posix()
    if "/archive/" in text_path or text_path.startswith("archive/"):
        return False
    if path.name in {"README.md", "README_CN.md", "AGENTS.md"}:
        return True
    return text_path.startswith("docs/")


def check_file(path: Path) -> tuple[list[str], list[str]]:
    if not should_require_metadata(path):
        return [], []
    lines = header_lines(path)
    errors: list[str] = []
    warnings: list[str] = []
    for field in REQUIRED_FIELDS:
        if not field_present(lines, field):
            errors.append(f"{path}: missing metadata field {field}")
    for field in RECOMMENDED_FIELDS:
        if not field_present(lines, field):
            warnings.append(f"{path}: missing recommended metadata field {field}")
    return errors, warnings


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan document metadata headers.")
    parser.add_argument("paths", nargs="*", default=CHECK_ROOTS)
    parser.add_argument("--strict", action="store_true")
    args = parser.parse_args()

    root = Path.cwd()
    errors: list[str] = []
    warnings: list[str] = []
    for path in iter_markdown(root, args.paths):
        file_errors, file_warnings = check_file(path.relative_to(root))
        errors.extend(file_errors)
        warnings.extend(file_warnings)

    if errors:
        print("Document metadata errors:", file=sys.stderr)
        for item in errors:
            print(f"- {item}", file=sys.stderr)
    if warnings:
        print("Document metadata warnings:", file=sys.stderr)
        for item in warnings:
            print(f"- {item}", file=sys.stderr)
    if errors:
        return 1 if args.strict else 0
    print("Document metadata check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
