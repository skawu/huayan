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
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import iter_files, normalize_path, path_matches, read_text

BASE_SCAN_ROOTS = [
    ".agents/commands",
    ".agents/templates",
    ".github/ISSUE_TEMPLATE",
    ".github/workflows",
]
CURRENT_SKILL_STATUSES = {"active", "restricted"}


def _scan_roots(registry: Registry) -> list[str]:
    roots = list(BASE_SCAN_ROOTS)
    for entry in registry.entries("skills"):
        if (
            entry.get("status") in CURRENT_SKILL_STATUSES
            and isinstance(entry.get("path"), str)
        ):
            roots.append(entry["path"])
    return roots


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    redirects = {
        entry["id"]: entry.get("replaced_by")
        for entry in registry.entries("skills")
        if entry.get("status") == "redirected" and isinstance(entry.get("id"), str)
    }
    for file in iter_files(root, _scan_roots(registry)):
        rel = normalize_path(file.relative_to(root))
        text = read_text(file)
        is_skill = rel.startswith(".agents/skills/")
        if not is_skill:
            for legacy_id, target in redirects.items():
                pattern = re.compile(
                    rf"(?<![A-Za-z0-9_-]){re.escape(legacy_id)}(?![A-Za-z0-9_-])"
                )
                for line_no, line in enumerate(text.splitlines(), start=1):
                    if pattern.search(line):
                        reporter.error(
                            "C001",
                            f"command/template/workflow references redirected Skill '{legacy_id}', use '{target}'",
                            rel,
                            line_no,
                        )
        for item in registry.deprecated_references():
            pattern = item.get("pattern")
            if not isinstance(pattern, str) or not pattern:
                continue
            allowed_paths = item.get("allowed_paths", [])
            if isinstance(allowed_paths, list) and path_matches(rel, allowed_paths):
                continue
            for line_no, line in enumerate(text.splitlines(), start=1):
                if pattern.casefold() in line.casefold():
                    reporter.error("C002", f"stale command reference: {pattern}", rel, line_no)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan command and template freshness")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
