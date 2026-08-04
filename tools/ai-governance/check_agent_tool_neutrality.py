#!/usr/bin/env python3
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import parse_metadata
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text, resolve_repo_path

TOOL_ROOT_RE = re.compile(r"(?:^|[`\s])\.(?:omo|opencode|claude)(?:/|\\)")
OBLIGATION_RE = re.compile(r"(必须|统一|默认|写入|输出到|依赖|调用|required|must|default|write to|output to|depends on)", re.I)
NEGATION_RE = re.compile(r"(不得|不能|不可|不应|非 canonical|不是|only as|must not|do not|cannot|forbidden)", re.I)
TOOL_FRONT_MATTER_KEYS = {"mode", "temperature", "permission", "tools", "agent"}


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    for group in ("rules", "skills"):
        for entry in registry.entries(group):
            if entry.get("status") not in {"active", "restricted", "manual-only"}:
                continue
            path_value = entry.get("path")
            if not isinstance(path_value, str):
                continue
            path = resolve_repo_path(root, path_value)
            if not path.is_file():
                continue
            text = read_text(path)
            metadata = parse_metadata(text)
            for key in sorted(TOOL_FRONT_MATTER_KEYS & set(metadata.values)):
                reporter.error("N001", f"canonical {group[:-1]} contains tool-specific front matter key: {key}", path_value)
            for line_no, line in enumerate(text.splitlines(), start=1):
                if TOOL_ROOT_RE.search(line) and OBLIGATION_RE.search(line) and not NEGATION_RE.search(line):
                    reporter.error("N002", "canonical Rule/Skill depends on a tool-private root", path_value, line_no)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check tool-neutral Huayan Rules and Skills")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
