#!/usr/bin/env python3
"""Check Huayan markdown document metadata headers.

Default mode is advisory so the existing historical documentation debt does not
break every local run immediately. Use --strict to return non-zero when problems
are found.
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path

REQUIRED_FIELDS = ["Status", "Language", "Maintainer", "Last updated"]
OPTIONAL_FIELDS = ["Pair", "Issue"]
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
        lines = path.read_text(encoding="utf-8").splitlines()
    except UnicodeDecodeError:
        return []
    return lines[:max_lines]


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


def check_file(path: Path) -> list[str]:
    if not should_require_metadata(path):
        return []
    lines = header_lines(path)
    errors: list[str] = []
    for field in REQUIRED_FIELDS:
        if not field_present(lines, field):
            errors.append(f"{path}: missing metadata field {field}")
    for field in OPTIONAL_FIELDS:
        if not field_present(lines, field):
            errors.append(f"{path}: missing recommended metadata field {field}")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan document metadata headers.")
    parser.add_argument("paths", nargs="*", default=CHECK_ROOTS)
    parser.add_argument("--strict", action="store_true", help="Return non-zero when issues are found")
    args = parser.parse_args()

    root = Path.cwd()
    issues: list[str] = []
    for path in iter_markdown(root, args.paths):
        issues.extend(check_file(path.relative_to(root)))

    if issues:
        print("Document metadata issues:", file=sys.stderr)
        for issue in issues:
            print(f"- {issue}", file=sys.stderr)
        return 1 if args.strict else 0

    print("Document metadata check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
