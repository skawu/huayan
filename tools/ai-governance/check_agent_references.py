#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from pathlib import Path
from urllib.parse import unquote

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import headings, strip_fenced_code
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import iter_files, normalize_path, path_matches, read_text

MARKDOWN_LINK_RE = re.compile(r"(?<!!)\[[^\]]*\]\(([^)]+)\)")
BACKTICK_PATH_RE = re.compile(
    r"`((?:AGENTS\.md|\.agents/|tools/ai-governance/|"
    r"\.github/(?:ISSUE_TEMPLATE|workflows)/)[^`]+)`"
)
ALLOW_MARKERS = ("allow-missing-reference", "example-path", "placeholder-path")
URL_PREFIXES = ("http://", "https://", "mailto:", "tel:")
REPO_ROOT_PREFIXES = ("AGENTS.md", ".agents/", "tools/ai-governance/", ".github/")
SKILL_SCAN_STATUSES = {"active", "restricted"}
RULE_SCAN_STATUSES = {"active"}


def _slug(value: str) -> str:
    value = value.strip().casefold()
    value = re.sub(r"[^\w\u4e00-\u9fff -]", "", value)
    return re.sub(r"-+", "-", value.replace(" ", "-")).strip("-")


def _exact_case(path: Path) -> bool:
    if not path.exists():
        return False
    current = Path(path.anchor) if path.anchor else Path()
    parts = path.parts[1:] if path.anchor else path.parts
    for part in parts:
        parent = current if str(current) else Path(".")
        try:
            names = {item.name for item in parent.iterdir()}
        except OSError:
            return False
        if part not in names:
            return False
        current = parent / part
    return True


def _target_path(root: Path, source: Path, target: str) -> tuple[Path, str | None]:
    raw = unquote(target.strip().strip("<>"))
    raw = raw.split(None, 1)[0]
    path_part, separator, anchor = raw.partition("#")
    if not path_part:
        return source, anchor or None
    if path_part.startswith("/"):
        candidate = root / path_part.lstrip("/")
    elif path_part.startswith(REPO_ROOT_PREFIXES):
        candidate = root / path_part
    else:
        candidate = source.parent / path_part
    return candidate.resolve(strict=False), anchor if separator else None


def _scan_files(root: Path, registry: Registry) -> list[Path]:
    values = [
        "AGENTS.md",
        ".agents/README.md",
        ".agents/commands",
        ".agents/templates",
        ".github/ISSUE_TEMPLATE",
        ".github/workflows",
    ]
    for entry in registry.entries("rules"):
        if entry.get("status") in RULE_SCAN_STATUSES and isinstance(entry.get("path"), str):
            values.append(entry["path"])
    for entry in registry.entries("skills"):
        if entry.get("status") in SKILL_SCAN_STATUSES and isinstance(entry.get("path"), str):
            values.append(entry["path"])
    return list(iter_files(root, values))


def _check_reference(
    reporter: Reporter,
    root: Path,
    source: Path,
    target: str,
    rel: str,
    line_no: int,
) -> None:
    if not target or target.startswith(URL_PREFIXES) or target.startswith("#"):
        return
    candidate, anchor = _target_path(root, source, target)
    try:
        candidate.relative_to(root)
    except ValueError:
        reporter.error("F002", f"reference escapes repository root: {target}", rel, line_no)
        return
    if not candidate.exists():
        reporter.error("F003", f"referenced path does not exist: {target}", rel, line_no)
        return
    if not _exact_case(candidate):
        reporter.error("F004", f"reference path has incorrect case: {target}", rel, line_no)
    if anchor and candidate.is_file() and candidate.suffix.casefold() == ".md":
        slugs = {_slug(item) for item in headings(read_text(candidate))}
        if _slug(anchor) not in slugs:
            reporter.error("F005", f"referenced Markdown anchor does not exist: {target}", rel, line_no)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    for file in _scan_files(root, registry):
        rel = normalize_path(file.relative_to(root))
        text = strip_fenced_code(read_text(file))
        for line_no, line in enumerate(text.splitlines(), start=1):
            if any(marker in line for marker in ALLOW_MARKERS):
                continue
            for item in registry.deprecated_references():
                pattern = item.get("pattern")
                if not isinstance(pattern, str) or not pattern:
                    continue
                allowed_paths = item.get("allowed_paths", [])
                if isinstance(allowed_paths, list) and path_matches(rel, allowed_paths):
                    continue
                if pattern.casefold() in line.casefold():
                    reporter.error(
                        "F001",
                        f"deprecated governance reference '{item.get('id', pattern)}': {pattern}",
                        rel,
                        line_no,
                    )
            for match in MARKDOWN_LINK_RE.finditer(line):
                _check_reference(reporter, root, file, match.group(1), rel, line_no)
            for match in BACKTICK_PATH_RE.finditer(line):
                target = match.group(1)
                if any(token in target for token in ("<", ">", "*", "|", "{", "}")):
                    continue
                _check_reference(reporter, root, file, target, rel, line_no)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check active Huayan governance references and retired paths"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
