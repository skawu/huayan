#!/usr/bin/env python3
"""Check repository text files for garbled or mojibake content.

For pull requests, pass changed files explicitly to avoid blocking unrelated
PRs on historic repository text. For push/main, running without arguments keeps
the full baseline scan.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

TEXT_EXTENSIONS = {
    ".md",
    ".txt",
    ".yml",
    ".yaml",
    ".json",
    ".py",
    ".ps1",
    ".cmake",
}

GARBLED_CONTENT_EXTENSIONS = {
    ".md",
    ".txt",
    ".yml",
    ".yaml",
    ".json",
}

DEFAULT_ROOTS = [
    "README.md",
    "docs",
    "tools",
    ".github/workflows",
    "schemas",
]

QUESTION_MARK_RUN = re.compile(r"\?{4,}")
MOJIBAKE_MARKERS = ["\ufffd", "Ã", "Â", "â€", "ä¸", "æ", "å", "ç"]


def should_check_garbled_content(path: Path) -> bool:
    return path.name == "README.md" or path.suffix.lower() in GARBLED_CONTENT_EXTENSIONS


def iter_files(root: Path, targets: list[str]) -> list[Path]:
    files: list[Path] = []
    for target in targets:
        if not target:
            continue
        path = root / target
        if not path.exists():
            continue
        if path.is_file():
            if path.suffix.lower() in TEXT_EXTENSIONS or path.name == "README.md":
                files.append(path)
            continue
        for child in path.rglob("*"):
            if child.is_file() and child.suffix.lower() in TEXT_EXTENSIONS:
                files.append(child)
    return sorted(set(files))


def check_file(path: Path) -> list[str]:
    errors: list[str] = []
    try:
        text = path.read_text(encoding="utf-8")
    except UnicodeDecodeError as exc:
        return [f"{path}: UTF-8 decode failed: {exc}"]

    if not should_check_garbled_content(path):
        return errors

    for line_no, line in enumerate(text.splitlines(), start=1):
        if QUESTION_MARK_RUN.search(line):
            errors.append(f"{path}:{line_no}: high-density question marks: {line.strip()[:160]}")
        for marker in MOJIBAKE_MARKERS:
            if marker in line:
                errors.append(f"{path}:{line_no}: mojibake marker {marker!r}: {line.strip()[:160]}")
    return errors


def expand_changed_files_arg(value: str) -> list[str]:
    return [item.strip() for item in value.split(",") if item.strip()]


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan text files for garbled content.")
    parser.add_argument("paths", nargs="*", default=None, help="Files or directories to check")
    parser.add_argument("--changed-files", default="", help="Comma-separated changed files from CI path classification")
    args = parser.parse_args()

    targets = expand_changed_files_arg(args.changed_files)
    if not targets:
        targets = args.paths if args.paths else DEFAULT_ROOTS

    root = Path.cwd()
    files = iter_files(root, targets)
    errors: list[str] = []
    for path in files:
        errors.extend(check_file(path))

    if errors:
        print("Text encoding check failed:", file=sys.stderr)
        for error in errors:
            print(f"- {error}", file=sys.stderr)
        return 1

    print(f"Text encoding check passed. Checked {len(files)} files.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
