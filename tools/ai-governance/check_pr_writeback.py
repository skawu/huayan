#!/usr/bin/env python3
from __future__ import annotations

import sys
from pathlib import Path

REQUIRED_HEADINGS = [
    "## 范围",
    "## 不做范围",
    "## 变更文件",
    "## 验证证据",
]

REQUIRED_COMMANDS = [
    "python tools/ai-governance/check_text_encoding.py",
    "python tools/ai-governance/check_agent_assets.py",
    "python tools/ai-governance/check_pr_writeback.py",
]


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def main() -> int:
    root = repo_root()
    template_path = root / ".agents/templates/PR_TEMPLATE.md"
    if not template_path.exists():
        print("PR template missing")
        return 1

    text = template_path.read_text(encoding="utf-8")
    errors = []

    for heading in REQUIRED_HEADINGS:
        if heading not in text:
            errors.append(f"missing heading: {heading}")

    for command in REQUIRED_COMMANDS:
        if command not in text:
            errors.append(f"missing command: {command}")

    if errors:
        print("PR write-back check failed")
        for error in errors:
            print(f"- {error}")
        return 1

    print("PR write-back check passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
