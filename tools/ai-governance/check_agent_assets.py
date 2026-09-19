#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry, RegistryError, validate_registry
from agent_governance.repository import normalize_path


def _actual_files(root: Path, pattern: str) -> set[str]:
    return {
        normalize_path(path.relative_to(root))
        for path in root.glob(pattern)
        if path.is_file()
    }


def _registered_files(registry: Registry, group: str, prefix: str) -> set[str]:
    result: set[str] = set()
    for entry in registry.entries(group):
        value = entry.get("path")
        if isinstance(value, str) and value.startswith(prefix):
            path = registry.root / value
            if path.suffix or path.is_file():
                result.add(normalize_path(value))
    return result


def _check_bidirectional_closure(reporter: Reporter, registry: Registry) -> None:
    groups = (
        ("rules", ".agents/rules/*.md", ".agents/rules/"),
        ("skills", ".agents/skills/*/SKILL.md", ".agents/skills/"),
        ("adapters", ".agents/adapters/**/*", ".agents/adapters/"),
        ("external_assets", ".agents/external/*.md", ".agents/external/"),
    )
    for group, pattern, prefix in groups:
        actual = _actual_files(registry.root, pattern)
        registered = _registered_files(registry, group, prefix)
        for path in sorted(actual - registered):
            reporter.error("A001", f"unregistered {group} asset", path)
        for path in sorted(registered - actual):
            reporter.error("A002", f"registered {group} asset is absent", path)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    try:
        reporter.extend(validate_registry(registry))
        _check_bidirectional_closure(reporter, registry)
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
