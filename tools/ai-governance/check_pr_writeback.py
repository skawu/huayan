#!/usr/bin/env python3
from __future__ import annotations

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import section_text
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text, resolve_repo_path

REQUIRED_SECTIONS = {
    "范围": ("范围", "Scope"), "不做范围": ("不做范围", "Non-scope"),
    "变更文件": ("变更文件", "Changed files"), "验证证据": ("验证证据", "Validation Evidence"),
    "Owner Gate": ("Owner Gate",),
}
RESULTS = {"PASS", "FAIL", "NOT-RUN", "BLOCKED"}
CLASSIFICATIONS = {"regression", "pre-existing-defect", "environment", "infrastructure", "n/a"}


def check_text(text: str, *, registry: Registry | None, profile_id: str | None, template_mode: bool, source: str) -> Reporter:
    reporter = Reporter()
    for label, aliases in REQUIRED_SECTIONS.items():
        if not section_text(text, aliases):
            reporter.error("P001", f"missing or empty PR section: {label}", source)
    first_line = text.splitlines()[0].strip() if text.splitlines() else ""
    if "#" not in first_line:
        reporter.error("P002", "PR body must link an Issue in the first line", source)
    owner_gate = section_text(text, ("Owner Gate",))
    if owner_gate and not any(status in owner_gate.casefold() for status in ("not-required", "approved", "pending", "blocked", "required")):
        reporter.error("P003", "Owner Gate section has no recognized status", source)
    evidence = section_text(text, ("验证证据", "Validation Evidence"))
    if template_mode:
        for field in ("Profile", "Base / Head", "Result", "Classification", "Evidence / Limitation"):
            if field.casefold() not in evidence.casefold():
                reporter.error("P004", f"PR template evidence is missing field: {field}", source)
        fixed = ("check_agent_assets.py", "check_text_encoding.py", "check_pr_writeback.py")
        if all(item in evidence for item in fixed):
            reporter.error("P005", "PR template must not hard-code the governance profile for every task", source)
    else:
        if not any(result in evidence.upper() for result in RESULTS):
            reporter.error("P006", "Validation Evidence has no Result marker", source)
        if not any(item in evidence.casefold() for item in CLASSIFICATIONS):
            reporter.error("P007", "Validation Evidence has no failure classification", source)
        if any(marker in evidence for marker in ("<", "TBD", "待补", "TODO")):
            reporter.error("P008", "actual PR evidence contains placeholders", source)
    if profile_id:
        if registry is None:
            reporter.error("P009", "profile validation requested without Registry", source)
        elif profile_id not in registry.by_id("validation_profiles"):
            reporter.error("P010", f"unknown validation profile: {profile_id}", source)
        elif profile_id.casefold() not in evidence.casefold():
            reporter.error("P011", f"Validation Evidence does not name profile '{profile_id}'", source)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan PR template or actual PR body")
    parser.add_argument("--file", default=".agents/templates/PR_TEMPLATE.md")
    parser.add_argument("--template", action="store_true")
    parser.add_argument("--profile")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    root = args.repo_root.resolve()
    try:
        path = resolve_repo_path(root, args.file)
    except ValueError as exc:
        reporter = Reporter(); reporter.error("P012", str(exc), args.file)
    else:
        if not path.is_file():
            reporter = Reporter(); reporter.error("P013", "PR body/template file is missing", args.file)
        else:
            registry = None
            if args.profile:
                try:
                    registry = Registry.load(root)
                except RegistryError as exc:
                    reporter = Reporter(); reporter.error("R001", str(exc), ".agents/registry.json"); reporter.emit(); return reporter.exit_code()
            reporter = check_text(read_text(path), registry=registry, profile_id=args.profile,
                                  template_mode=args.template or args.file == ".agents/templates/PR_TEMPLATE.md", source=args.file)
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
