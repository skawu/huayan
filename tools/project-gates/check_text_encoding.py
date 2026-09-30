#!/usr/bin/env python3
"""Huayan project gate: governed-text encoding / garbled-text check.

Ownership: Huayan project gate (tools/project-gates/). It is deliberately **fully self-contained**:
the generic ADS library (`agent_governance`, owned by skawu/HyAgent and removed from this repository
by the ADS extraction), the same applies to anything else under a retired ADS path, must not be
imported here — neither from this workspace nor from a HyAgent checkout. The small amount of shared
behaviour this gate needs (diagnostic reporting, repository-relative path resolution and text-file
iteration) is implemented locally below, preserving the original diagnostic codes (E001–E008), the
rendered output format and the exit-code contract.

CLI contract (unchanged):
    check_text_encoding.py [paths ...] [--repo-root DIR] [--include-archive] [--strict]
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, Iterator, TextIO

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

# ---- local, self-contained support (no external governance library) -----------------------------

TEXT_EXTENSIONS = {
    ".md", ".txt", ".json", ".yaml", ".yml", ".py", ".ps1", ".sh", ".cmd",
    ".bat", ".cmake", ".toml",
}
DEFAULT_SKIP_PARTS = {
    ".git", "build", "dist", "__pycache__", ".pytest_cache", "node_modules",
}
VALID_SEVERITIES = {"ERROR", "WARNING", "INFO"}


@dataclass(frozen=True)
class Diagnostic:
    code: str
    severity: str
    message: str
    path: str = ""
    line: int | None = None

    def __post_init__(self) -> None:
        if self.severity not in VALID_SEVERITIES:
            raise ValueError(f"invalid diagnostic severity: {self.severity}")
        if not self.code or not self.code[0].isalpha():
            raise ValueError(f"invalid diagnostic code: {self.code!r}")

    def render(self) -> str:
        location = self.path
        if self.line is not None:
            location = f"{location}:{self.line}" if location else f"line {self.line}"
        prefix = f"[{self.severity}] {self.code}"
        return f"{prefix} {location}: {self.message}" if location else f"{prefix}: {self.message}"


class Reporter:
    """Diagnostic collector with the same emit/exit-code contract the gate always had."""

    def __init__(self) -> None:
        self._items: list[Diagnostic] = []

    @property
    def items(self) -> tuple[Diagnostic, ...]:
        return tuple(self._items)

    @property
    def error_count(self) -> int:
        return sum(item.severity == "ERROR" for item in self._items)

    @property
    def warning_count(self) -> int:
        return sum(item.severity == "WARNING" for item in self._items)

    def add(self, code: str, severity: str, message: str,
            path: str | Path = "", line: int | None = None) -> None:
        self._items.append(Diagnostic(
            code, severity, message,
            str(path).replace("\\", "/") if path else "", line))

    def error(self, code: str, message: str, path: str | Path = "",
              line: int | None = None) -> None:
        self.add(code, "ERROR", message, path, line)

    def extend(self, diagnostics: Iterable[Diagnostic]) -> None:
        self._items.extend(diagnostics)

    def emit(self, stream: TextIO | None = None) -> None:
        output = stream or sys.stdout
        for item in sorted(self._items, key=lambda i: (
                i.code, i.severity, i.path, -1 if i.line is None else i.line, i.message)):
            print(item.render(), file=output)
        print(f"summary: errors={self.error_count} warnings={self.warning_count} "
              f"diagnostics={len(self._items)}", file=output)

    def exit_code(self, *, warnings_as_errors: bool = False) -> int:
        return 1 if self.error_count or (warnings_as_errors and self.warning_count) else 0


def normalize_path(path: str | Path) -> str:
    return str(path).replace("\\", "/").lstrip("./")


def resolve_repo_path(root: Path, value: str | Path) -> Path:
    candidate = Path(value)
    if candidate.is_absolute() or ".." in candidate.parts:
        raise ValueError(f"path must be repository-relative without '..': {value}")
    resolved = (root / candidate).resolve(strict=False)
    try:
        resolved.relative_to(root.resolve(strict=False))
    except ValueError as exc:
        raise ValueError(f"path escapes repository root: {value}") from exc
    return resolved


def is_text_path(path: Path) -> bool:
    return path.name in {"AGENTS.md", "README.md"} or path.suffix.lower() in TEXT_EXTENSIONS


def iter_files(root: Path, roots: Iterable[str | Path], *,
               include_archives: bool = False) -> Iterator[Path]:
    seen: set[Path] = set()
    for value in roots:
        path = resolve_repo_path(root, value)
        if not path.exists():
            continue
        candidates = [path] if path.is_file() else path.rglob("*")
        for candidate in candidates:
            if not candidate.is_file() or not is_text_path(candidate):
                continue
            relative = candidate.relative_to(root)
            if any(part in DEFAULT_SKIP_PARTS for part in relative.parts):
                continue
            if not include_archives and "archive" in relative.parts:
                continue
            resolved = candidate.resolve(strict=False)
            if resolved not in seen:
                seen.add(resolved)
                yield candidate


# ---- gate logic --------------------------------------------------------------------------------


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
