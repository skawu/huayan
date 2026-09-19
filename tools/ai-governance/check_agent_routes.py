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
from agent_governance.registry import (
    Registry, RegistryError, EXECUTABLE_SKILL_STATUSES, PHASE_ENUM,
)
from agent_governance.repository import read_text


def _ids(value, conditional=False):
    result = set()
    if not isinstance(value, list):
        return result
    for item in value:
        if conditional and isinstance(item, dict) and isinstance(item.get("id"), str):
            result.add(item["id"])
        elif not conditional and isinstance(item, str):
            result.add(item)
    return result


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    policies = registry.policies
    route_map = registry.by_id("task_routes")
    skill_map = registry.by_id("skills")
    required_routes = policies.get("required_routes", [])
    if not isinstance(required_routes, list) or set(required_routes) != set(route_map):
        reporter.error("T001", "required_routes must exactly match Registry task routes", ".agents/registry.json")
        required_routes = []
    writable_routes = set(policies.get("writable_routes", []))
    writable_required = set(policies.get("writable_route_required_skills", []))
    implementation_routes = set(policies.get("implementation_routes", []))
    implementation_required = set(policies.get("implementation_required_skills", []))
    exact = policies.get("exact_route_skills", {})
    additionally_required = policies.get("required_route_skills", {})
    for route_id, route in route_map.items():
        required = _ids(route.get("skills"))
        conditional = _ids(route.get("conditional_skills"), True)
        if route_id in writable_routes:
            for skill_id in sorted(writable_required - required):
                reporter.error("T002", f"writable route missing required Skill: {route_id}.{skill_id}", ".agents/registry.json")
        if route_id in implementation_routes:
            for skill_id in sorted(implementation_required - required):
                reporter.error("T003", f"implementation route missing required Skill: {route_id}.{skill_id}", ".agents/registry.json")
        if isinstance(exact, dict) and route_id in exact:
            expected = set(exact[route_id]) if isinstance(exact[route_id], list) else set()
            if required != expected:
                reporter.error("T004", f"route required Skills must be exactly {sorted(expected)}: {route_id}", ".agents/registry.json")
        if isinstance(additionally_required, dict) and route_id in additionally_required:
            expected = set(additionally_required[route_id]) if isinstance(additionally_required[route_id], list) else set()
            for skill_id in sorted(expected - required):
                reporter.error("T005", f"route missing policy-required Skill: {route_id}.{skill_id}", ".agents/registry.json")
        for skill_id in sorted(required | conditional):
            entry = skill_map.get(skill_id)
            if entry is None:
                reporter.error("T006", f"route references unknown Skill: {route_id}.{skill_id}", ".agents/registry.json")
            elif entry.get("status") not in EXECUTABLE_SKILL_STATUSES:
                reporter.error("T007", f"route references non-executable Skill: {route_id}.{skill_id}", ".agents/registry.json")
        for item in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            if isinstance(item, dict) and not str(item.get("when", "")).strip():
                reporter.error("T008", f"conditional Skill has empty when: {route_id}.{item.get('id')}", ".agents/registry.json")
        stops = route.get("stop_conditions")
        if isinstance(stops, list) and len(stops) != len({str(item).strip().casefold() for item in stops}):
            reporter.error("T011", f"route has duplicate stop conditions: {route_id}", ".agents/registry.json")
        # AT-06 (schema v4): phase_skills must carry all seven frozen phases and
        # its union must exactly equal the route's required skills; conditional
        # Skills must declare their frozen phases.
        phase_skills = route.get("phase_skills")
        if not isinstance(phase_skills, dict):
            reporter.error("T012", f"route missing phase_skills: {route_id}", ".agents/registry.json")
        else:
            if list(phase_skills) != list(PHASE_ENUM):
                reporter.error("T012", f"route phase_skills keys not all frozen phases: {route_id}", ".agents/registry.json")
            union = set()
            for phase in PHASE_ENUM:
                window = phase_skills.get(phase)
                if not isinstance(window, list):
                    reporter.error("T012", f"route phase_skills[{phase}] not a list: {route_id}", ".agents/registry.json")
                    continue
                union.update(s for s in window if isinstance(s, str))
            if union != required:
                reporter.error(
                    "T012", f"route phase_skills union != required skills: {route_id}", ".agents/registry.json"
                )
        for item in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            if isinstance(item, dict) and "phases" not in item:
                reporter.error("T012", f"conditional Skill missing phases: {route_id}.{item.get('id')}", ".agents/registry.json")
    readme_path = root / ".agents/README.md"
    if not readme_path.is_file():
        reporter.error("T009", "Agent README is missing", ".agents/README.md")
    else:
        readme = read_text(readme_path)
        for route_id in required_routes:
            if route_id not in readme:
                reporter.error("T009", f"Agent README does not list route: {route_id}", ".agents/README.md")
    security = [
        item for item in registry.data.get("cross_cutting_rules", [])
        if isinstance(item, dict) and item.get("id") == "security"
    ]
    if len(security) != 1 or str(security[0].get("applies_when", "")).strip().casefold() != "all tasks":
        reporter.error("T010", "security cross-cutting Rule must apply to all tasks", ".agents/registry.json")
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan task route policies")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
