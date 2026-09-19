#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
from collections import Counter
from datetime import date
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import parse_metadata, valid_iso_date
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import normalize_path, read_text

MEMORY_ID_RE = re.compile(r"`?([a-z][a-z0-9_.-]+)`?")
SENSITIVE_PATTERNS = [
    ("M004", re.compile(r"[A-Za-z]:\\(?:[^\s`]+\\)+[^\s`]+"), "personal absolute Windows path"),
    ("M004", re.compile(r"(?<![A-Za-z0-9_])/(?:home|Users)/[^\s`]+"), "personal absolute Unix path"),
    ("M005", re.compile(r"(?:github_pat_|ghp_|sk-[A-Za-z0-9_-]{8,}|BEGIN [A-Z ]*PRIVATE KEY)"), "credential-like material"),
    ("M006", re.compile(r"(?:127\.0\.0\.1|localhost):\d{2,5}"), "personal proxy/service endpoint"),
]
DYNAMIC_KEYS = {"current_branch", "head_sha", "ci_status", "current_pr", "current_issue"}
REQUIRED_TOPIC_METADATA = {"lifecycle", "source_type", "source_ref", "reviewed_on"}
DYNAMIC_STATE_RE = re.compile(
    r"(?:current|当前|进行中|待合并|latest|最新)\s*"
    r"(?:branch|分支|PR|pull request|Issue|CI|workflow|任务)"
    r"(?:\s*#?\d+|\s*(?:is|为|=|:)|.{0,20}(?:open|closed|green|red|pending|queued|通过|失败|待合并|进行中))",
    re.I,
)
POINT_IN_TIME_TEST_RE = re.compile(
    r"\b\d+\s*/\s*\d+\b.{0,24}(?:pass|passed|green|通过|全绿)",
    re.I,
)
NEGATED_DYNAMIC_RE = re.compile(
    r"(?:不保存|不得保存|不维护|禁止写入|不得写入|不进入|不提供|not save|must not|do not|does not)",
    re.I,
)
RETIRED_HEADING_RE = re.compile(r"^##\s+(?:已退役内容|Retired content)\s*$", re.I)
SECOND_LEVEL_HEADING_RE = re.compile(r"^##\s+")


def _scan_content(rel: str, text: str, reporter: Reporter) -> None:
    retired_context = False
    for line_no, line in enumerate(text.splitlines(), start=1):
        if SECOND_LEVEL_HEADING_RE.match(line):
            retired_context = bool(RETIRED_HEADING_RE.match(line))
        for code, pattern, label in SENSITIVE_PATTERNS:
            if retired_context and code in {"M004", "M006"}:
                continue
            if pattern.search(line):
                reporter.error(code, f"memory contains {label}", rel, line_no)
        if retired_context or NEGATED_DYNAMIC_RE.search(line):
            continue
        if DYNAMIC_STATE_RE.search(line):
            reporter.error("M016", "memory contains dynamic task or CI state", rel, line_no)
        if POINT_IN_TIME_TEST_RE.search(line):
            reporter.error("M016", "memory contains a point-in-time test count", rel, line_no)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    memory_entries = registry.entries("memory_layers")
    if not memory_entries:
        reporter.error("M001", "Registry has no memory layer", ".agents/registry.json")
        return reporter
    for entry in memory_entries:
        if entry.get("canonical") is not False:
            reporter.error("M002", "memory layer must declare canonical=false", ".agents/registry.json")
        if entry.get("status") not in {"active", "manual-only"}:
            reporter.error("M003", f"memory layer lifecycle is not executable: {entry.get('status')}", ".agents/registry.json")
    summary_path = root / ".agents/memory/MEMORY.md"
    if summary_path.is_file():
        max_lines = registry.policies.get("memory", {}).get("max_summary_lines", 150)
        if not isinstance(max_lines, int) or max_lines <= 0:
            max_lines = 150
        summary_text = read_text(summary_path)
        count = len(summary_text.splitlines())
        if count > max_lines:
            reporter.error("M007", f"MEMORY.md exceeds {max_lines} lines: {count}", ".agents/memory/MEMORY.md")
        _scan_content(".agents/memory/MEMORY.md", summary_text, reporter)
    topics_root = root / ".agents/memory/topics"
    topic_files = sorted(path for path in topics_root.glob("*.md") if path.is_file())
    for path in topic_files:
        rel = normalize_path(path.relative_to(root))
        text = read_text(path)
        metadata = parse_metadata(text)
        missing = REQUIRED_TOPIC_METADATA - set(metadata.values)
        if missing:
            reporter.error("M008", f"memory topic missing metadata: {', '.join(sorted(missing))}", rel)
        elif not valid_iso_date(metadata.values["reviewed_on"]):
            reporter.error("M009", f"memory topic reviewed_on is not ISO date: {metadata.values['reviewed_on']}", rel)
        if not metadata.values.get("source_ref", "").strip():
            reporter.error("M010", "memory topic source_ref is empty", rel)
        for key in DYNAMIC_KEYS & set(metadata.values):
            reporter.error("M011", f"dynamic metadata key is forbidden in memory: {key}", rel)
        review_due = metadata.values.get("review_due")
        if review_due:
            if not valid_iso_date(review_due):
                reporter.error("M014", f"memory topic review_due is not ISO date: {review_due}", rel)
            elif date.fromisoformat(review_due) < date.today():
                reporter.error("M015", f"memory topic review_due has expired: {review_due}", rel)
        _scan_content(rel, text, reporter)
    if (topics_root / "ai-collaboration.md").exists():
        reporter.error("M012", "memory duplicates active ai-collaboration Rule", ".agents/memory/topics/ai-collaboration.md")
    index_path = root / ".agents/memory/index.md"
    if index_path.is_file():
        ids: list[str] = []
        index_text = read_text(index_path)
        _scan_content(".agents/memory/index.md", index_text, reporter)
        for line in index_text.splitlines():
            if "memory_id" in line.casefold() or not line.lstrip().startswith("|"):
                continue
            cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
            if cells and cells[0] and not set(cells[0]) <= {"-", ":"}:
                match = MEMORY_ID_RE.fullmatch(cells[0])
                if match:
                    ids.append(match.group(1))
        for memory_id, count in Counter(ids).items():
            if count > 1:
                reporter.error("M013", f"duplicate memory_id in index: {memory_id}", ".agents/memory/index.md")
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan shared memory boundaries")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
