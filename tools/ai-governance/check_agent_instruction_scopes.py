#!/usr/bin/env python3
"""Fail-closed validator for V2.1 Registry-driven Scoped Instruction assembly.

Checks the schema v3 instruction_scopes metadata, selectors, path-pattern safety,
Rule references, conflicts_with integrity, and additive-only resolution semantics.
Emits stable diagnostic codes in the shared Human/text and machine formats.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.registry import (
    PHASE_ENUM,
    ENFORCEMENT_VALUES,
    FORBIDDEN_SCOPE_FIELDS,
    Registry,
    RegistryError,
    resolve_instruction_scopes,
    validate_path_pattern,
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
    rules = registry.by_id("rules")
    routes = registry.by_id("task_routes")
    raw = registry.data.get("instruction_scopes")
    if not isinstance(raw, list):
        reporter.error("S001", "instruction_scopes must be a list", ".agents/registry.json")
        return
    seen: set[str] = set()
    for index, scope in enumerate(raw):
        location = f".agents/registry.json#instruction_scopes[{index}]"
        if not isinstance(scope, dict):
            reporter.error("S002", "scope entry must be an object", location)
            continue
        scope_id = scope.get("id")
        if not isinstance(scope_id, str) or not scope_id.strip():
            reporter.error("S003", "scope id must be non-empty text", location)
            continue
        if scope_id in seen:
            reporter.error("S004", f"duplicate scope id: {scope_id}", location)
        seen.add(scope_id)
        if not scope_id.startswith("scope."):
            reporter.error("S005", f"scope id must start with 'scope.': {scope_id}", location)
        enforcement = scope.get("enforcement")
        if enforcement not in ENFORCEMENT_VALUES:
            reporter.error("S006", f"invalid enforcement value: {enforcement}", location)
        for forbidden in FORBIDDEN_SCOPE_FIELDS:
            if forbidden in scope:
                reporter.error("S007", f"forbidden field: {scope_id}.{forbidden}", location)
        selectors = scope.get("selectors")
        if not isinstance(selectors, dict) or not selectors:
            reporter.error("S008", f"scope selectors missing or empty: {scope_id}", location)
            continue
        provided = 0
        route_values = selectors.get("routes")
        if route_values is not None:
            if not isinstance(route_values, list) or not route_values:
                reporter.error("S009", f"scope routes must be a non-empty list: {scope_id}", location)
            else:
                provided += 1
                for value in route_values:
                    if not isinstance(value, str) or value not in routes:
                        reporter.error("S010", f"unknown route in scope: {scope_id}.{value}", location)
        phase_values = selectors.get("phases")
        if phase_values is not None:
            if not isinstance(phase_values, list) or not phase_values:
                reporter.error("S011", f"scope phases must be a non-empty list: {scope_id}", location)
            else:
                provided += 1
                for value in phase_values:
                    if not isinstance(value, str) or value not in PHASE_ENUM:
                        reporter.error("S012", f"unknown phase in scope: {scope_id}.{value}", location)
        path_values = selectors.get("paths")
        if path_values is not None:
            if not isinstance(path_values, list):
                reporter.error("S013", f"scope paths must be a list: {scope_id}", location)
            elif path_values:
                provided += 1
                for value in path_values:
                    validate_path_pattern(value, reporter, location)
        if provided == 0:
            reporter.error("S014", f"scope must provide at least one selector category: {scope_id}", location)
        referenced = scope.get("rules")
        if not isinstance(referenced, list) or not referenced:
            reporter.error("S015", f"scope rules must be a non-empty list: {scope_id}", location)
            continue
        referenced = [item for item in referenced if isinstance(item, str)]
        if not referenced:
            reporter.error("S015", f"scope rules must contain text ids: {scope_id}", location)
            continue
        if len(referenced) != len(set(referenced)):
            reporter.error("S016", f"scope has duplicate rule ids: {scope_id}", location)
        for rule_id in referenced:
            entry = rules.get(rule_id)
            if entry is None:
                reporter.error("S017", f"scope references unknown Rule: {scope_id}.{rule_id}", location)
            elif enforcement == "active" and entry.get("status") not in {"active"}:
                reporter.error("S018", f"active scope references non-active Rule: {scope_id}.{rule_id}", location)
            elif enforcement == "retired":
                reporter.error("S019", f"retired scope must not reference Rules: {scope_id}", location)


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
    rules = registry.by_id("rules")
    for rule_id, entry in rules.items():
        raw = entry.get("conflicts_with")
        if raw is None:
            continue
        if not isinstance(raw, list):
            reporter.error("S021", f"conflicts_with must be a list: {rule_id}", ".agents/registry.json")
            continue
        targets = [item for item in raw if isinstance(item, str)]
        if rule_id in targets:
            reporter.error("S022", f"Rule conflicts with itself: {rule_id}", ".agents/registry.json")
        for target in targets:
            if target not in rules:
                reporter.error("S023", f"conflicts_with target unknown: {rule_id} -> {target}", ".agents/registry.json")
        for target in targets:
            other = rules.get(target, {}).get("conflicts_with")
            if not isinstance(other, list) or rule_id not in other:
                reporter.error("S024", f"conflicts_with not symmetric: {rule_id} <-> {target}", ".agents/registry.json")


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
    if registry.data.get("schema_version") != 3:
        reporter.error("S028", "instruction scopes require schema_version 3", ".agents/registry.json")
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
