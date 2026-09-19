#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import has_heading, parse_metadata
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text, resolve_repo_path

FULL_SECTIONS = [
    ("Purpose",),
    ("When to use",),
    ("Inputs",),
    ("Outputs",),
    ("Steps",),
    ("Validation",),
    ("GitHub write-back",),
    ("Forbidden",),
    ("Stop conditions", "Blocked conditions"),
]
MANUAL_SECTIONS = [
    ("Purpose",),
    ("When to use",),
    ("Inputs",),
    ("Outputs",),
]
REDIRECT_SECTIONS = [("Purpose",), ("Redirect",), ("Forbidden",)]
FULL_STATUSES = {"active", "restricted"}


def _has_any_heading(text: str, aliases: tuple[str, ...]) -> bool:
    return any(has_heading(text, alias) for alias in aliases)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    for entry in registry.entries("skills"):
        skill_id = entry.get("id")
        path_value = entry.get("path")
        status = entry.get("status")
        if not isinstance(skill_id, str) or not isinstance(path_value, str):
            continue
        path = resolve_repo_path(root, path_value)
        if not path.is_file():
            continue
        text = read_text(path)
        metadata = parse_metadata(text)
        if metadata.style != "yaml":
            reporter.error("S001", "Skill must have YAML front matter", path_value)
            continue
        if metadata.values.get("name") != skill_id:
            reporter.error("S002", f"front matter name must equal Registry id '{skill_id}'", path_value)
        if not metadata.values.get("description"):
            reporter.error("S003", "front matter description is required", path_value)
        if status == "redirected":
            required = REDIRECT_SECTIONS
        elif status in FULL_STATUSES:
            required = FULL_SECTIONS
        elif status == "manual-only":
            required = MANUAL_SECTIONS
        else:
            required = []
        for aliases in required:
            if not _has_any_heading(text, aliases):
                reporter.error(
                    "S004",
                    f"missing required section: {' or '.join(aliases)}",
                    path_value,
                )
        if status == "redirected":
            registry_target = entry.get("replaced_by")
            if metadata.values.get("replaced_by") != registry_target:
                reporter.error("S006", f"front matter replaced_by must equal Registry target '{registry_target}'", path_value)
            for forbidden in (
                "When to use",
                "Inputs",
                "Outputs",
                "Steps",
                "Validation",
                "QA Scenarios",
            ):
                if has_heading(text, forbidden):
                    reporter.error("S007", f"redirected Skill must not retain section: {forbidden}", path_value)
        elif metadata.values.get("replaced_by"):
            reporter.error("S008", "non-redirected Skill must not declare replaced_by", path_value)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan Skill lifecycle format")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
