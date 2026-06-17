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

FORBIDDEN_PATHS = {
    "src/iec61499": "IEC 61499 extension code must live under extensions/iec61499.",
    "src/rustfs": "RustFS integration code must live under integrations/rustfs.",
    "src/i18n": "Qt application i18n code must live under apps/common/i18n.",
}

REQUIRED_DIRS = [
    "apps/common/i18n",
    "apps/designer",
    "apps/runtime",
    "extensions/iec61499",
    "integrations/rustfs",
]


def main() -> int:
    errors: list[str] = []

    for dirname, reason in FORBIDDEN_ROOT_DIRS.items():
        path = ROOT / dirname
        if path.exists():
            errors.append(f"Forbidden root directory exists: {dirname}/. {reason}")

    for dirname, reason in FORBIDDEN_PATHS.items():
        path = ROOT / dirname
        if path.exists():
            errors.append(f"Forbidden path exists: {dirname}/. {reason}")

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
