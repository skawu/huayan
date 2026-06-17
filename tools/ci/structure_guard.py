#!/usr/bin/env python3
"""Huayan repository structure guard.

This script enforces root-level layout rules that should not regress after the
V0.3 apps migration.
"""

from __future__ import annotations

import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]

FORBIDDEN_ROOT_DIRS = {
    "designer": "Application entrypoints must live under apps/designer.",
    "runtime": "Application entrypoints must live under apps/runtime.",
}

REQUIRED_DIRS = [
    "apps/designer",
    "apps/runtime",
]


def main() -> int:
    errors: list[str] = []

    for dirname, reason in FORBIDDEN_ROOT_DIRS.items():
        path = ROOT / dirname
        if path.exists():
            errors.append(f"Forbidden root directory exists: {dirname}/. {reason}")

    for dirname in REQUIRED_DIRS:
        path = ROOT / dirname
        if not path.is_dir():
            errors.append(f"Required directory missing: {dirname}/")

    if errors:
        print("Huayan structure guard failed:")
        for error in errors:
            print(f"- {error}")
        return 1

    print("Huayan structure guard passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
