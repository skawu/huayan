#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.repository import iter_files, normalize_path, resolve_repo_path

DEFAULT_ROOTS = [
    "AGENTS.md",
    ".agents",
    "docs",
    "tools",
    ".github/ISSUE_TEMPLATE",
    ".github/workflows",
    "schemas",
]
GARBLED_EXTENSIONS = {".md", ".txt", ".json", ".yaml", ".yml"}
QUESTION_RUN = re.compile(r"\?{4,}")
HIRAGANA = re.compile(r"[\u3040-\u309f]")
MOJIBAKE = ("\ufffd", "Ã", "Â", "â€", "ä¸", "æ", "å", "ç")
STANDALONE_QMARK = re.compile(r"[\u4e00-\u9fff]\?|\?[\u4e00-\u9fff]")
QMARK_WHITELIST = re.compile(r"https?://\S+\?\S*|sourceMappingURL|charset=|\?\?=")


def check_file(root: Path, path: Path) -> Reporter:
    reporter = Reporter()
    rel = normalize_path(path.relative_to(root))
    try:
        text = path.read_text(encoding="utf-8")
    except UnicodeDecodeError as exc:
        reporter.error("E001", f"UTF-8 decode failed: {exc}", rel)
        return reporter
    except OSError as exc:
        reporter.error("E002", f"file unreadable: {exc}", rel)
        return reporter
    if path.name not in {"README.md", "AGENTS.md"} and path.suffix.lower() not in GARBLED_EXTENSIONS:
        return reporter
    for line_no, line in enumerate(text.splitlines(), start=1):
        if QUESTION_RUN.search(line):
            reporter.error("E003", "high-density question marks", rel, line_no)
        if HIRAGANA.search(line):
            reporter.error("E004", "hiragana residue found in governed Chinese text", rel, line_no)
        for marker in MOJIBAKE:
            if marker in line:
                reporter.error("E005", f"mojibake marker found: {marker!r}", rel, line_no)
        if not QMARK_WHITELIST.search(line) and STANDALONE_QMARK.search(line):
            reporter.error("E006", "standalone question mark in CJK context", rel, line_no)
    return reporter


def check(
    root: Path,
    targets: list[str],
    *,
    include_archive: bool = False,
    strict: bool = False,
) -> Reporter:
    reporter = Reporter()
    valid_targets: list[str] = []
    for target in targets:
        try:
            path = resolve_repo_path(root, target)
        except ValueError as exc:
            reporter.error("E007", str(exc), target)
            continue
        if not path.exists():
            if strict:
                reporter.error("E008", "explicit encoding target does not exist", target)
            continue
        valid_targets.append(target)
    for path in iter_files(root, valid_targets, include_archives=include_archive):
        reporter.extend(check_file(root, path).items)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan governed text encoding")
    parser.add_argument("paths", nargs="*", default=DEFAULT_ROOTS)
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    parser.add_argument("--include-archive", action="store_true")
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Fail when an explicitly requested path is absent.",
    )
    args = parser.parse_args()
    reporter = check(
        args.repo_root.resolve(),
        args.paths,
        include_archive=args.include_archive,
        strict=args.strict,
    )
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
