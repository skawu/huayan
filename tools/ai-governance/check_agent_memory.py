#!/usr/bin/env python3
from __future__ import annotations

import argparse
from collections import Counter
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
        count = len(read_text(summary_path).splitlines())
        if count > max_lines:
            reporter.error("M007", f"MEMORY.md exceeds {max_lines} lines: {count}", ".agents/memory/MEMORY.md")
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
        for code, pattern, label in SENSITIVE_PATTERNS:
            for line_no, line in enumerate(text.splitlines(), start=1):
                if pattern.search(line):
                    reporter.error(code, f"memory contains {label}", rel, line_no)
    if (topics_root / "ai-collaboration.md").exists():
        reporter.error("M012", "memory duplicates active ai-collaboration Rule", ".agents/memory/topics/ai-collaboration.md")
    index_path = root / ".agents/memory/index.md"
    if index_path.is_file():
        ids: list[str] = []
        for line in read_text(index_path).splitlines():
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
