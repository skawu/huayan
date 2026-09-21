#!/usr/bin/env python3
"""Fail-closed validator for V2.1 Registry-driven Scoped Instruction assembly.

Checks the schema v3 instruction_scopes metadata, selectors, path-pattern safety,
Rule references, conflicts_with integrity, and additive-only resolution semantics.
Emits stable diagnostic codes in the shared Human/text and machine formats.
"""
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
from agent_governance.registry import (
    PHASE_ENUM,
    SCHEMA_VERSION,
    Registry,
    RegistryError,
    SCOPE_CATEGORY_SCODES,
    CONFLICT_CATEGORY_SCODES,
    collect_scope_validation,
    collect_conflict_validation,
    resolve_instruction_scopes,
)
from agent_governance.repository import normalize_path

# Initial shadow scopes mandated by Issue #1279 (design freeze).
REQUIRED_INITIAL_SHADOW_SCOPES = {
    "scope.governance-assets",
    "scope.qt-qml",
    "scope.formal-docs",
    "scope.review",
    "scope.cpp-core-shadow-gap",
}


def _check_scopes(reporter: Reporter, registry: Registry) -> None:
    # Consume the shared scope validation collector (single source of truth
    # shared with validate_registry) so the two entry points cannot drift.
    for category, message, location in collect_scope_validation(registry):
        reporter.error(SCOPE_CATEGORY_SCODES.get(category, "S099"), message, location)


def _check_retired_not_resolved(reporter: Reporter, registry: Registry) -> None:
    for scope in registry.scopes():
        if scope.get("enforcement") == "retired":
            result = resolve_instruction_scopes(
                registry,
                route_id="review.pr",
                phase="review",
                changed_paths=[],
                include_shadow=True,
            )
            if scope.get("id") in result.matched_scope_ids:
                reporter.error(
                    "S020",
                    f"retired scope matched resolution: {scope.get('id')}",
                    ".agents/registry.json",
                )
            break


def _check_conflicts(reporter: Reporter, registry: Registry) -> None:
    for category, message, location in collect_conflict_validation(registry):
        reporter.error(CONFLICT_CATEGORY_SCODES.get(category, "S099"), message, location)


def _check_resolution_conflict(reporter: Reporter, registry: Registry) -> None:
    # Probe a synthetic scope referencing a conflict pair to prove fail-closed
    # behavior is reachable; only report when a real conflict pair is declared.
    conflicts = registry.conflict_map()
    pair = None
    for left, targets in conflicts.items():
        for right in targets:
            if left < right:
                pair = (left, right)
                break
        if pair:
            break
    if pair is None:
        return
    left, right = pair
    # Build a temporary probe: resolve both rules in one route/phase/path combo.
    scopes = [s for s in registry.scopes() if left in (s.get("rules") or [])]
    if not scopes:
        return
    scope = scopes[0]
    selectors = scope.get("selectors") or {}
    routes = selectors.get("routes") or ["review.pr"]
    phases = selectors.get("phases") or ["review"]
    route_id = routes[0]
    phase = phases[0]
    result = resolve_instruction_scopes(registry, route_id=route_id, phase=phase, changed_paths=[])
    if left in result.assembled_rule_ids and right in result.assembled_rule_ids and not result.blocked:
        reporter.error(
            "S025",
            f"resolution did not fail closed on explicit conflict: {left} <-> {right}",
            ".agents/registry.json",
        )


def _check_initial_shadow_completeness(reporter: Reporter, registry: Registry) -> None:
    registered = {scope.get("id") for scope in registry.scopes() if isinstance(scope.get("id"), str)}
    missing = REQUIRED_INITIAL_SHADOW_SCOPES - registered
    for scope_id in sorted(missing):
        reporter.error("S026", f"required initial shadow scope missing: {scope_id}", ".agents/registry.json")
    for scope in registry.scopes():
        if scope.get("id") in REQUIRED_INITIAL_SHADOW_SCOPES and scope.get("enforcement") != "shadow":
            reporter.error(
                "S027",
                f"initial scope must be shadow: {scope.get('id')}",
                ".agents/registry.json",
            )


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("S001", str(exc), ".agents/registry.json")
        return reporter
    # Version gate: derive from the shared SCHEMA_VERSION (Owner 2026-08-06
    # expansion for Issue #1298). Older schema versions must still fail closed.
    if registry.data.get("schema_version") != SCHEMA_VERSION:
        reporter.error(
            "S028",
            f"instruction scopes require schema_version {SCHEMA_VERSION}",
            ".agents/registry.json",
        )
    phase_enum = registry.data.get("phase_enum")
    if not isinstance(phase_enum, list) or list(phase_enum) != list(PHASE_ENUM):
        reporter.error("S029", "phase_enum must exactly equal the frozen V2.1 phase enum", ".agents/registry.json")
    _check_scopes(reporter, registry)
    _check_conflicts(reporter, registry)
    _check_retired_not_resolved(reporter, registry)
    _check_resolution_conflict(reporter, registry)
    _check_initial_shadow_completeness(reporter, registry)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check Registry-driven Scoped Instruction assembly and conflicts"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
