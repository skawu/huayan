#!/usr/bin/env python3
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

REQUIRED_PATHS = [
    "AGENTS.md",
    ".agents/README.md",
    ".agents/templates/PR_TEMPLATE.md",
    ".agents/templates/issue-intake.md",
    ".agents/templates/atomic-task-plan.md",
    ".agents/templates/openspec-change.md",
    ".agents/templates/pr-writeback.md",
    ".agents/templates/review-evidence.md",
    ".agents/skills/light-omo-workflow/SKILL.md",
    ".agents/skills/atomic-task-gate/SKILL.md",
    ".agents/skills/opencode-execution/SKILL.md",
    ".agents/skills/omo-review/SKILL.md",
    "docs/05-ai-project-os/huayan-light-omo-runbook.md",
    "docs/05-ai-project-os/tool-adapter-policy.md",
    "docs/05-ai-project-os/tool-adapter-registry.md",
    "docs/05-ai-project-os/skills/skill-governance-standard.md",
    "docs/05-ai-project-os/skills/skills-registry.md",
    "tools/ai-governance/check_text_encoding.py",
    "tools/ai-governance/check_agent_assets.py",
    "tools/ai-governance/check_pr_writeback.py",
    "tools/ai-governance/check_atomic_issue.py",
]

REGISTRY_PATH = "docs/05-ai-project-os/skills/skills-registry.md"
AGENTS_README_PATH = ".agents/README.md"
SKILLS_DIR = ".agents/skills"


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def table_rows_after_heading(text: str, heading: str) -> list[list[str]]:
    lines = text.splitlines()
    in_section = False
    rows: list[list[str]] = []
    for line in lines:
        if line.strip() == heading:
            in_section = True
            continue
        if in_section and line.startswith("## "):
            break
        if not in_section or not line.strip().startswith("|"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if not cells or cells[0] in {"Skill", "---"} or set(cells[0]) <= {"-"}:
            continue
        rows.append(cells)
    return rows


def parse_agents_readme_skills(path: Path) -> set[str]:
    text = path.read_text(encoding="utf-8")
    skills: set[str] = set()
    for row in table_rows_after_heading(text, "## Skills 索引（共 31 个）"):
        if row:
            skills.add(row[0])
    return skills


def parse_registry_skills(path: Path) -> set[str]:
    text = path.read_text(encoding="utf-8")
    return {row[0] for row in table_rows_after_heading(text, "## Registry") if row}


def discover_skill_dirs(root: Path) -> set[str]:
    skills_root = root / SKILLS_DIR
    if not skills_root.exists():
        return set()
    return {
        item.name
        for item in skills_root.iterdir()
        if item.is_dir() and (item / "SKILL.md").exists()
    }


def report_set_delta(title: str, left_name: str, left: set[str], right_name: str, right: set[str]) -> list[str]:
    errors: list[str] = []
    missing = sorted(left - right)
    extra = sorted(right - left)
    if missing:
        errors.append(f"{title}: present in {left_name} but missing from {right_name}: {', '.join(missing)}")
    if extra:
        errors.append(f"{title}: present in {right_name} but missing from {left_name}: {', '.join(extra)}")
    return errors


def parse_declared_count(path: Path) -> int | None:
    text = path.read_text(encoding="utf-8")
    match = re.search(r"Skills 索引（共\s*(\d+)\s*个）", text)
    if not match:
        return None
    return int(match.group(1))


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan AI Agent asset and Skills registry consistency")
    parser.add_argument("--strict", action="store_true", help="Return non-zero for registry drift warnings")
    args = parser.parse_args()

    root = repo_root()
    missing = []
    warnings: list[str] = []

    print("# Huayan Agent Assets Check")
    for path_text in REQUIRED_PATHS:
        path = root / path_text
        if path.exists():
            print(f"[OK] {path_text}")
        else:
            print(f"[MISSING] {path_text}")
            missing.append(path_text)

    if missing:
        print("status: blocked")
        return 1

    actual = discover_skill_dirs(root)
    indexed = parse_agents_readme_skills(root / AGENTS_README_PATH)
    registered = parse_registry_skills(root / REGISTRY_PATH)
    declared_count = parse_declared_count(root / AGENTS_README_PATH)

    warnings.extend(report_set_delta("actual-vs-readme", "actual skills", actual, ".agents/README.md", indexed))
    warnings.extend(report_set_delta("actual-vs-registry", "actual skills", actual, "skills-registry.md", registered))
    warnings.extend(report_set_delta("readme-vs-registry", ".agents/README.md", indexed, "skills-registry.md", registered))

    if declared_count is not None and declared_count != len(indexed):
        warnings.append(f"readme declared count {declared_count} but indexed table has {len(indexed)} rows")

    if warnings:
        print("status: warning")
        for warning in warnings:
            print(f"[WARN] {warning}")
        return 1 if args.strict else 0

    print("status: ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
