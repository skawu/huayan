#!/usr/bin/env python3
from __future__ import annotations

import argparse
import sys
from pathlib import Path

REQUIRED_SECTIONS = [
    "## 范围",
    "## 不做范围",
    "## 验收标准",
]

BLOCKING_LABELS = [
    "epic",
    "parent",
    "needs-splitting",
    "blocked",
]


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="Offline Atomic Task Gate check for a Markdown issue file")
    parser.add_argument("--file", required=True, help="Markdown file that contains an Issue body")
    args = parser.parse_args()

    path = Path(args.file)
    if not path.exists():
        print(f"file not found: {path}")
        return 2

    text = read_text(path)
    lowered = text.lower()
    errors = []

    for label in BLOCKING_LABELS:
        if label in lowered:
            errors.append(f"blocking label or marker found: {label}")

    for section in REQUIRED_SECTIONS:
        if section not in text:
            errors.append(f"missing section: {section}")

    if "Owner Gate" in text and "not-required" not in text and "approved" not in lowered:
        errors.append("owner gate mentioned without not-required or approved marker")

    if errors:
        print("Atomic Task Gate: BLOCKED")
        for error in errors:
            print(f"- {error}")
        return 1

    print("Atomic Task Gate: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
