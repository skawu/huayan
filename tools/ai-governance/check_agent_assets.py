#!/usr/bin/env python3
from __future__ import annotations

import argparse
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
    ".agents/skills/atomic-task-gate/SKILL.md",
    ".agents/external/external-skill-references.md",
    "tools/ai-governance/check_text_encoding.py",
    "tools/ai-governance/check_agent_assets.py",
    "tools/ai-governance/check_pr_writeback.py",
    "tools/ai-governance/check_atomic_issue.py",
]

RETIRED_PATHS = ["docs/05-ai-project-os"]
SKILLS_DIR = ".agents/skills"


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def discover_skill_files(root: Path) -> list[Path]:
    skills_root = root / SKILLS_DIR
    if not skills_root.exists():
        return []
    return sorted(skills_root.glob("*/SKILL.md"))


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check Huayan's single-root AI Agent assets"
    )
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Reserved compatibility flag; retired roots and required assets always fail closed",
    )
    parser.parse_args()

    root = repo_root()
    errors: list[str] = []

    print("# Huayan Agent Assets Check")
    for path_text in REQUIRED_PATHS:
        path = root / path_text
        if path.is_file():
            print(f"[OK] {path_text}")
        else:
            print(f"[MISSING] {path_text}")
            errors.append(path_text)

    for path_text in RETIRED_PATHS:
        path = root / path_text
        if path.exists():
            print(f"[RETIRED-ROOT-RESTORED] {path_text}")
            errors.append(path_text)
        else:
            print(f"[RETIRED] {path_text}")

    skills = discover_skill_files(root)
    if not skills:
        print(f"[MISSING] {SKILLS_DIR}/*/SKILL.md")
        errors.append(f"{SKILLS_DIR}/*/SKILL.md")
    for skill in skills:
        relative = skill.relative_to(root).as_posix()
        if not skill.read_text(encoding="utf-8").strip():
            print(f"[EMPTY] {relative}")
            errors.append(relative)
        else:
            print(f"[OK] {relative}")

    if errors:
        print("status: blocked")
        return 1

    print("status: ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
