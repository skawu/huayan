#!/usr/bin/env python3
"""Check repository text files for garbled or mojibake content.

This guard is intentionally conservative for Huayan docs. It fails on:
- Unicode replacement character.
- High-density question marks in Markdown/docs text.
- Common UTF-8 mojibake fragments.
- Hiragana residues that often indicate GBK to UTF-8 conversion damage in Chinese docs.

The check is designed for CI and local dry-run usage.

Archive note:
- Historical archive material is excluded from the default gate because it is
  traceability-only content and may preserve old conversion damage.
- Use ``--include-archive`` when intentionally auditing archive material.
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

DEFAULT_EXCLUDED_PARTS = {
    "archive",
}

QUESTION_MARK_RUN = re.compile(r"\?{4,}")
HIRAGANA_PATTERN = re.compile(r"[\u3040-\u309f]")

MOJIBAKE_MARKERS = [
    "\ufffd",
    "Ã",
    "Â",
    "â€",
    "ä¸",
    "æ",
    "å",
    "ç",
]

# CJK character class for standalone question mark detection.
CJK_CHAR_PATTERN = (
    "[\u4e00-\u9fff\u3000-\u303f\uff00-\uffef"
    "\u2103\u2109\u00b7"
    "·℃℉—…–"
    r"\[\]"
    "（）【】、，。：；！？"
    "\"\"''"
    "％±×]"
)

STANDALONE_QMARK = re.compile(
    rf"(?:{CJK_CHAR_PATTERN})\?|\?(?:{CJK_CHAR_PATTERN})"
)

WHITELIST_QMARK_RE = re.compile(
    r"(?:"
    r"https?://\S+\?\S*"
    r"|sourceMappingURL"
    r"|charset="
    r"|\?\?="
    r")"
)

FFFD_STR = "\ufffd"


def should_check_garbled_content(path: Path) -> bool:
    return path.name == "README.md" or path.suffix.lower() in GARBLED_CONTENT_EXTENSIONS


def should_skip_path(root: Path, path: Path, include_archive: bool) -> bool:
    if include_archive:
        return False
    try:
        relative_parts = path.relative_to(root).parts
    except ValueError:
        relative_parts = path.parts
    return any(part in DEFAULT_EXCLUDED_PARTS for part in relative_parts)


def iter_files(root: Path, targets: list[str], include_archive: bool = False) -> list[Path]:
    files: list[Path] = []
    for target in targets:
        path = root / target
        if not path.exists():
            continue
        if should_skip_path(root, path, include_archive):
            continue
        if path.is_file():
            if path.suffix.lower() in TEXT_EXTENSIONS or path.name == "README.md":
                files.append(path)
            continue
        for child in path.rglob("*"):
            if should_skip_path(root, child, include_archive):
                continue
            if child.is_file() and child.suffix.lower() in TEXT_EXTENSIONS:
                files.append(child)
    return sorted(set(files))


def check_file(path: Path, verbose: bool = False) -> list[str]:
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
        if HIRAGANA_PATTERN.search(line):
            errors.append(f"{path}:{line_no}: hiragana residue found: {line.strip()[:160]}")
        for marker in MOJIBAKE_MARKERS:
            if marker in line:
                errors.append(f"{path}:{line_no}: mojibake marker {marker!r}: {line.strip()[:160]}")
        if FFFD_STR in line:
            errors.append(f"{path}:{line_no}: replacement character U+FFFD found: {line.strip()[:160]}")
        if not WHITELIST_QMARK_RE.search(line) and STANDALONE_QMARK.search(line):
            errors.append(f"{path}:{line_no}: standalone question mark with CJK context: {line.strip()[:160]}")
    if verbose and errors:
        for e in errors:
            print(f"[verbose] {e}", file=sys.stderr)
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan text files for garbled content.")
    parser.add_argument("paths", nargs="*", default=DEFAULT_ROOTS, help="Files or directories to check")
    parser.add_argument("--verbose", "-v", action="store_true", help="Print verbose error details")
    parser.add_argument("--path", type=str, help="Check only this specific path")
    parser.add_argument(
        "--include-archive",
        action="store_true",
        help="Also check archive directories. Default gate excludes traceability-only archive material.",
    )
    args = parser.parse_args()

    root = Path.cwd()
    check_targets = [args.path] if args.path else args.paths
    files = iter_files(root, check_targets, include_archive=args.include_archive)
    errors: list[str] = []
    for path in files:
        errors.extend(check_file(path, verbose=args.verbose))

    if errors:
        print("Text encoding check failed:", file=sys.stderr)
        for error in errors:
            print(f"- {error}", file=sys.stderr)
        return 1

    archive_note = " including archive" if args.include_archive else " excluding archive"
    print(f"Text encoding check passed. Checked {len(files)} files,{archive_note}.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
