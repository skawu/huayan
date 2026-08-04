#!/usr/bin/env python3
from __future__ import annotations

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry, RegistryError, validate_registry


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    try:
        reporter.extend(validate_registry(registry))
    except (OSError, UnicodeError, ValueError, TypeError) as exc:
        reporter.error(
            "R002",
            f"Registry validation input error: {exc}",
            ".agents/registry.json",
        )
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check Huayan Registry schema, lifecycle and asset closure"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Treat warnings as failures. Errors always fail closed.",
    )
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code(warnings_as_errors=args.strict)


if __name__ == "__main__":
    raise SystemExit(main())
