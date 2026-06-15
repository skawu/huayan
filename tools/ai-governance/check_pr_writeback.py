#!/usr/bin/env python3
from __future__ import annotations

import argparse
import sys
from pathlib import Path

REQUIRED_HEADINGS = [
    "## 范围",
    "## 不做范围",
    "## 变更文件",
    "## 验证证据",
]

REQUIRED_TEMPLATE_COMMANDS = [
    "python tools/ai-governance/check_text_encoding.py",
    "python tools/ai-governance/check_agent_assets.py",
    "python tools/ai-governance/check_pr_writeback.py",
]

VALID_EVIDENCE_MARKERS = [
    "PASS",
    "FAIL",
    "NOT-RUN",
    "BLOCKED",
]


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def section_text(text: str, heading: str) -> str:
    lines = text.splitlines()
    in_section = False
    collected: list[str] = []
    for line in lines:
        if line.strip() == heading:
            in_section = True
            continue
        if in_section and line.startswith("## "):
            break
        if in_section:
            collected.append(line)
    return "\n".join(collected).strip()


def check_required_headings(text: str) -> list[str]:
    return [f"missing heading: {heading}" for heading in REQUIRED_HEADINGS if heading not in text]


def check_template_commands(text: str) -> list[str]:
    return [f"missing template command: {command}" for command in REQUIRED_TEMPLATE_COMMANDS if command not in text]


def check_actual_body(text: str) -> list[str]:
    errors: list[str] = []
    for heading in REQUIRED_HEADINGS:
        body = section_text(text, heading)
        if not body:
            errors.append(f"empty section: {heading}")

    validation = section_text(text, "## 验证证据")
    if "待补" in validation or "TBD" in validation.upper():
        errors.append("validation evidence still contains placeholder")
    if not any(marker in validation for marker in VALID_EVIDENCE_MARKERS):
        errors.append("validation evidence must include PASS, FAIL, NOT-RUN, or BLOCKED")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan PR write-back template or actual PR body")
    parser.add_argument(
        "--file",
        help="Markdown file containing an actual PR body. If omitted, checks .agents/templates/PR_TEMPLATE.md.",
    )
    parser.add_argument(
        "--template",
        action="store_true",
        help="Treat --file as a PR template and require baseline governance commands.",
    )
    args = parser.parse_args()

    root = repo_root()
    target = Path(args.file) if args.file else root / ".agents/templates/PR_TEMPLATE.md"
    if not target.is_absolute():
        target = root / target

    if not target.exists():
        print(f"PR write-back file missing: {target}")
        return 1

    text = read_text(target)
    errors: list[str] = []
    errors.extend(check_required_headings(text))

    template_mode = args.template or args.file is None
    if template_mode:
        errors.extend(check_template_commands(text))
    else:
        errors.extend(check_actual_body(text))

    if errors:
        print("PR write-back check failed")
        for error in errors:
            print(f"- {error}")
        return 1

    print("PR write-back check passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
