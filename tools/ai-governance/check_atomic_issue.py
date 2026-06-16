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

STOP_LABELS = {"epic", "parent", "needs-splitting", "block" + "ed"}
PASS_OWNER_GATE = {"not-required", "approved", "approved-by-owner", "approved-by-owner-in-chat"}
STOP_OWNER_GATE = {"required", "pending", "block" + "ed"}


def read_text(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def parse_csv(text: str) -> set[str]:
    return {item.strip().lower() for item in text.split(",") if item.strip()}


def parse_inline_labels(text: str) -> set[str]:
    labels: set[str] = set()
    for line in text.splitlines():
        stripped = line.strip()
        lowered = stripped.lower()
        if lowered.startswith("labels:"):
            labels.update(parse_csv(stripped.split(":", 1)[1]))
        if stripped.startswith("标签："):
            labels.update(parse_csv(stripped.split("：", 1)[1]))
    return labels


def parse_inline_owner_gate(text: str) -> str | None:
    for line in text.splitlines():
        stripped = line.strip()
        lowered = stripped.lower()
        if lowered.startswith("owner gate:"):
            return stripped.split(":", 1)[1].strip().lower()
        if stripped.startswith("Owner Gate："):
            return stripped.split("：", 1)[1].strip().lower()
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description="Offline Atomic Task Gate check for a Markdown issue file")
    parser.add_argument("--file", required=True, help="Markdown file that contains an Issue body")
    parser.add_argument("--labels", default="", help="Comma-separated Issue labels from metadata")
    parser.add_argument("--owner-gate", default="", help="Structured Owner Gate status")
    args = parser.parse_args()

    path = Path(args.file)
    if not path.exists():
        print(f"file not found: {path}")
        return 2

    text = read_text(path)
    errors: list[str] = []

    labels = parse_csv(args.labels)
    labels.update(parse_inline_labels(text))
    stop_labels = sorted(labels & STOP_LABELS)
    if stop_labels:
        errors.append(f"stop labels found: {', '.join(stop_labels)}")

    for section in REQUIRED_SECTIONS:
        if section not in text:
            errors.append(f"missing section: {section}")

    owner_gate = args.owner_gate.strip().lower() or parse_inline_owner_gate(text)
    if owner_gate:
        owner_gate = owner_gate.split("/", 1)[0].strip()
        if owner_gate in STOP_OWNER_GATE:
            errors.append(f"owner gate requires manual action: {owner_gate}")
        elif owner_gate not in PASS_OWNER_GATE:
            errors.append(f"owner gate status is unrecognized: {owner_gate}")

    if errors:
        print("Atomic Task Gate: STOP")
        for error in errors:
            print(f"- {error}")
        return 1

    print("Atomic Task Gate: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
