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

DEFAULT_SKILLS = (
    "task-intake",
    "owner-gate",
    "planning",
    "git-flow",
    "coding",
    "validation",
    "github-pr-flow",
    "code-review",
    "qt-cmake-qml-debug",
    "context-pruning",
)

OPTIONAL_SKILLS = (
    "audit",
    "issue-gardener",
    "light-omo-workflow",
    "omo-review",
    "release-executor",
    "repo-cartographer",
    "spec-aligner",
    "docs-migration",
    "ui-ux-pro-max",
    "evidence-capture",
)

README_SECTIONS = (
    "默认执行链",
    "按需辅助 Skills",
    "通用边界",
    "使用顺序",
)

SKILL_SECTIONS = (
    "Purpose",
    "When to use",
    "Inputs",
    "Outputs",
    "Steps",
    "Validation",
    "GitHub write-back",
    "Forbidden",
    "Stop conditions",
    "3O alignment",
    "Examples / QA scenarios",
)


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def normalize_heading(heading: str) -> str:
    return re.sub(r"\s+", " ", heading.strip()).casefold()


def section_lines(text: str, heading: str) -> list[str] | None:
    expected = normalize_heading(heading)
    lines = text.splitlines()
    start: int | None = None

    for index, line in enumerate(lines):
        match = re.match(r"^##\s+(?:\d+\.\s+)?(.+?)\s*$", line)
        if not match:
            continue
        if start is None and normalize_heading(match.group(1)) == expected:
            start = index + 1
            continue
        if start is not None:
            return lines[start:index]

    return None if start is None else lines[start:]


def table_skill_names(text: str, heading: str) -> list[str] | None:
    lines = section_lines(text, heading)
    if lines is None:
        return None

    header: list[str] | None = None
    skill_column: int | None = None
    skills: list[str] = []

    for line in lines:
        if not line.strip().startswith("|"):
            continue
        cells = [cell.strip() for cell in line.strip().strip("|").split("|")]
        if header is None:
            header = cells
            for index, cell in enumerate(header):
                if normalize_heading(cell) == "skill":
                    skill_column = index
                    break
            continue
        if skill_column is None or skill_column >= len(cells):
            continue
        if all(set(cell) <= {"-", ":"} for cell in cells):
            continue
        skill = cells[skill_column].strip("` ")
        if skill:
            skills.append(skill)

    return skills


def compare_expected(
    label: str,
    actual: list[str] | None,
    expected: tuple[str, ...],
    errors: list[str],
) -> None:
    if actual is None:
        errors.append(f"{label}: required section is missing")
        return

    actual_set = set(actual)
    expected_set = set(expected)
    missing = sorted(expected_set - actual_set)
    extra = sorted(actual_set - expected_set)

    if missing:
        errors.append(f"{label}: missing skills: {', '.join(missing)}")
    if extra:
        errors.append(f"{label}: unexpected skills: {', '.join(extra)}")
    if not missing and not extra and actual != list(expected):
        errors.append(f"{label}: skill order does not match the 3O registry baseline")


def parse_front_matter(text: str) -> dict[str, str] | None:
    match = re.match(r"\A---\s*\n(.*?)\n---\s*(?:\n|\Z)", text, re.DOTALL)
    if not match:
        return None

    fields: dict[str, str] = {}
    for line in match.group(1).splitlines():
        key, separator, value = line.partition(":")
        if separator:
            fields[key.strip()] = value.strip().strip("\"'")
    return fields


def second_level_headings(text: str) -> set[str]:
    return {
        normalize_heading(match.group(1))
        for match in re.finditer(r"^##\s+(.+?)\s*$", text, re.MULTILINE)
    }


def validate_skill_file(skill: str, path: Path) -> list[str]:
    errors: list[str] = []
    text = path.read_text(encoding="utf-8")
    front_matter = parse_front_matter(text)

    if front_matter is None:
        errors.append(f"{skill}: SKILL.md is missing YAML front matter")
    else:
        if not front_matter.get("name"):
            errors.append(f"{skill}: front matter is missing name")
        elif front_matter["name"] != skill:
            errors.append(
                f"{skill}: front matter name is {front_matter['name']!r}, expected {skill!r}"
            )
        if not front_matter.get("description"):
            errors.append(f"{skill}: front matter is missing description")

    headings = second_level_headings(text)
    missing_sections = [
        section
        for section in SKILL_SECTIONS
        if normalize_heading(section) not in headings
    ]
    if missing_sections:
        errors.append(
            f"{skill}: SKILL.md is missing sections: {', '.join(missing_sections)}"
        )

    return errors


def validate_readme(path: Path, errors: list[str]) -> tuple[list[str] | None, list[str] | None]:
    text = path.read_text(encoding="utf-8")
    for heading in README_SECTIONS:
        if section_lines(text, heading) is None:
            errors.append(f".agents/README.md: required section is missing: {heading}")

    if REGISTRY_PATH not in text:
        errors.append(f".agents/README.md: missing Registry reference: {REGISTRY_PATH}")

    default_skills = table_skill_names(text, "默认执行链")
    optional_skills = table_skill_names(text, "按需辅助 Skills")
    compare_expected(".agents/README.md default skills", default_skills, DEFAULT_SKILLS, errors)
    compare_expected(".agents/README.md optional skills", optional_skills, OPTIONAL_SKILLS, errors)
    return default_skills, optional_skills


def validate_registry(path: Path, errors: list[str]) -> tuple[list[str] | None, list[str] | None]:
    text = path.read_text(encoding="utf-8")
    default_skills = table_skill_names(text, "默认执行链")
    optional_skills = table_skill_names(text, "按需辅助 Skills")
    compare_expected("skills-registry.md default skills", default_skills, DEFAULT_SKILLS, errors)
    compare_expected("skills-registry.md optional skills", optional_skills, OPTIONAL_SKILLS, errors)
    return default_skills, optional_skills


def validate_skill_dirs(root: Path, errors: list[str], warnings: list[str]) -> int:
    skills_root = root / SKILLS_DIR
    required_skills = set(DEFAULT_SKILLS) | set(OPTIONAL_SKILLS)
    actual_dirs = {
        item.name
        for item in skills_root.iterdir()
        if item.is_dir()
    }

    for skill in sorted(required_skills):
        skill_dir = skills_root / skill
        skill_file = skill_dir / "SKILL.md"
        if not skill_dir.is_dir():
            errors.append(f"{skill}: required skill directory is missing")
            continue
        if not skill_file.is_file():
            errors.append(f"{skill}: required SKILL.md is missing")
            continue
        errors.extend(validate_skill_file(skill, skill_file))

    extra_dirs = sorted(actual_dirs - required_skills)
    for skill in extra_dirs:
        warnings.append(f"{skill}: extra skill directory is not in the 3O Registry / README index")
    return len(extra_dirs)


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check Huayan AI Agent assets against the 3O Skills baseline"
    )
    parser.add_argument("--strict", action="store_true", help="Return non-zero when warnings exist")
    args = parser.parse_args()

    root = repo_root()
    errors: list[str] = []
    warnings: list[str] = []

    print("# Huayan Agent Assets Check")
    for path_text in REQUIRED_PATHS:
        path = root / path_text
        if path.exists():
            print(f"[OK] {path_text}")
        else:
            print(f"[MISSING] {path_text}")
            errors.append(f"required asset is missing: {path_text}")

    if (root / AGENTS_README_PATH).is_file():
        validate_readme(root / AGENTS_README_PATH, errors)
    if (root / REGISTRY_PATH).is_file():
        validate_registry(root / REGISTRY_PATH, errors)

    extra_skill_dirs = 0
    if (root / SKILLS_DIR).is_dir():
        extra_skill_dirs = validate_skill_dirs(root, errors, warnings)
    else:
        errors.append(f"required skills directory is missing: {SKILLS_DIR}")

    print("errors:")
    if errors:
        for error in errors:
            print(f"[ERROR] {error}")
    else:
        print("[NONE]")

    print("warnings:")
    if warnings:
        for warning in warnings:
            print(f"[WARN] {warning}")
    else:
        print("[NONE]")

    print("summary:")
    print(f"  default_skills: {len(DEFAULT_SKILLS)}")
    print(f"  optional_skills: {len(OPTIONAL_SKILLS)}")
    print(f"  extra_skill_dirs: {extra_skill_dirs}")

    if errors:
        print("status: fail")
        return 1
    if warnings:
        print("status: warning")
        return 1 if args.strict else 0

    print("status: pass")
    return 0


if __name__ == "__main__":
    sys.exit(main())
