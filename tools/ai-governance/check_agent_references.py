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
from agent_governance.markdown import strip_fenced_code
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import iter_files, normalize_path, path_matches, read_text

SCAN_ROOTS = ["AGENTS.md", ".agents/README.md", ".agents/rules", ".agents/skills", ".agents/commands", ".agents/templates", ".github/workflows"]


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    for file in iter_files(root, SCAN_ROOTS):
        rel = normalize_path(file.relative_to(root))
        text = strip_fenced_code(read_text(file))
        for item in registry.deprecated_references():
            pattern = item.get("pattern")
            if not isinstance(pattern, str) or not pattern:
                continue
            allowed_paths = item.get("allowed_paths", [])
            if isinstance(allowed_paths, list) and path_matches(rel, allowed_paths):
                continue
            regex = re.compile(re.escape(pattern), re.IGNORECASE)
            for line_no, line in enumerate(text.splitlines(), start=1):
                if regex.search(line):
                    reporter.error("F001", f"deprecated governance reference '{item.get('id', pattern)}': {pattern}", rel, line_no)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check deprecated Huayan governance references")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
