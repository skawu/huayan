#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

REGISTRY = ".agents/registry.json"
REQUIRED = [
    "AGENTS.md", ".agents/README.md", REGISTRY, ".agents/memory/README.md",
    ".agents/templates/PR_TEMPLATE.md", ".agents/templates/issue-intake.md",
    ".agents/templates/atomic-task-plan.md", ".agents/templates/openspec-change.md",
    ".agents/templates/pr-writeback.md", ".agents/templates/review-evidence.md",
    ".agents/skills/atomic-task-gate/SKILL.md",
    ".agents/external/external-skill-references.md",
    "tools/ai-governance/check_text_encoding.py",
    "tools/ai-governance/check_agent_assets.py",
    "tools/ai-governance/check_pr_writeback.py",
    "tools/ai-governance/check_atomic_issue.py",
]
TOP_KEYS = {
    "schema_version", "authority", "status_values", "rules",
    "cross_cutting_rules", "skills", "memory_layers",
    "validation_profiles", "task_routes", "adapters",
}
ROUTES = {
    "governance.agent-assets", "code.cpp", "ui.qml", "build.cmake",
    "docs.formal", "architecture.design", "review.pr", "release.delivery",
}
PROFILES = {
    "governance", "formal-docs", "cpp-code", "qml-ui",
    "cmake-build", "review", "release",
}
SKILL_OK = {"active", "restricted"}
RULE_OK = {"active"}


def root() -> Path:
    return Path(__file__).resolve().parents[2]


def nonempty_file(path: Path) -> bool:
    try:
        return path.is_file() and bool(path.read_text(encoding="utf-8-sig").strip())
    except (OSError, UnicodeError):
        return False


def relpath(value: Any) -> bool:
    if not isinstance(value, str) or not value.strip():
        return False
    path = Path(value)
    return not path.is_absolute() and ".." not in path.parts


def strings(value: Any) -> bool:
    return isinstance(value, list) and bool(value) and all(
        isinstance(item, str) and item.strip() for item in value
    )


def load(path: Path) -> dict[str, Any]:
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise ValueError(f"registry missing: {path}") from exc
    except json.JSONDecodeError as exc:
        raise ValueError(
            f"registry JSON invalid: {path}:{exc.lineno}:{exc.colno}: {exc.msg}"
        ) from exc
    if not isinstance(data, dict):
        raise ValueError("registry root must be a JSON object")
    return data


def build_map(
    repo: Path, data: dict[str, Any], group: str, statuses: set[str], errors: list[str]
) -> dict[str, dict[str, Any]]:
    entries = data.get(group)
    if not isinstance(entries, list):
        errors.append(f"registry {group} must be a list")
        return {}
    result: dict[str, dict[str, Any]] = {}
    paths: set[str] = set()
    for index, entry in enumerate(entries):
        where = f"{group}[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{where} must be an object")
            continue
        asset_id, path, status = entry.get("id"), entry.get("path"), entry.get("status")
        if not isinstance(asset_id, str) or not asset_id.strip():
            errors.append(f"{where} has invalid id")
            continue
        if asset_id in result:
            errors.append(f"duplicate {group} id: {asset_id}")
        result[asset_id] = entry
        if not relpath(path):
            errors.append(f"{where} has invalid path")
        else:
            if path in paths:
                errors.append(f"duplicate {group} path: {path}")
            paths.add(path)
            if not nonempty_file(repo / path):
                errors.append(f"registered {group} path missing or empty: {path}")
        if status not in statuses:
            errors.append(f"{where} has unknown status: {status}")
    return result


def route_assets(
    route_id: str,
    field: str,
    value: Any,
    assets: dict[str, dict[str, Any]],
    allowed: set[str],
    errors: list[str],
    conditional: bool = False,
) -> set[str]:
    if value is None and conditional:
        return set()
    if not isinstance(value, list):
        errors.append(f"{route_id}.{field} must be a list")
        return set()
    found: set[str] = set()
    for index, item in enumerate(value):
        if conditional:
            if not isinstance(item, dict):
                errors.append(f"{route_id}.{field}[{index}] must be an object")
                continue
            asset_id, when = item.get("id"), item.get("when")
            if not isinstance(when, str) or not when.strip():
                errors.append(f"empty when condition for {route_id}: {asset_id}")
        else:
            asset_id = item
        if not isinstance(asset_id, str) or not asset_id.strip():
            errors.append(f"{route_id}.{field}[{index}] has invalid id")
            continue
        if asset_id in found:
            errors.append(f"duplicate asset in {route_id}.{field}: {asset_id}")
        found.add(asset_id)
        asset = assets.get(asset_id)
        prefix = "conditional " if conditional else ""
        if asset is None:
            errors.append(f"unknown {prefix}asset for {route_id}: {asset_id}")
        elif asset.get("status") not in allowed:
            errors.append(f"non-executable {prefix}asset for {route_id}: {asset_id}")
    return found


def validate(repo: Path, data: dict[str, Any]) -> list[str]:
    errors: list[str] = []
    errors += [f"registry missing top-level key: {key}" for key in sorted(TOP_KEYS - set(data))]
    if data.get("schema_version") != 2:
        errors.append("registry schema_version must be 2")

    status = data.get("status_values")
    if (
        not isinstance(status, list)
        or not status
        or not all(isinstance(item, str) and item.strip() for item in status)
        or len(status) != len(set(status))
    ):
        errors.append("status_values must be a non-empty unique string list")
        status_set = {item for item in status or [] if isinstance(item, str)} if isinstance(status, list) else set()
    else:
        status_set = set(status)

    authority = data.get("authority")
    if not isinstance(authority, dict):
        errors.append("authority must be an object")
    else:
        for key in ("root_contract", "human_index", "product_entry"):
            value = authority.get(key)
            if not relpath(value) or not nonempty_file(repo / value):
                errors.append(f"authority.{key} path missing or invalid: {value}")
        if not isinstance(authority.get("task_source"), str) or not authority["task_source"].strip():
            errors.append("authority.task_source must be non-empty")
        if not strings(authority.get("machine_facts")):
            errors.append("authority.machine_facts must be a non-empty string list")

    rules = build_map(repo, data, "rules", status_set, errors)
    skills = build_map(repo, data, "skills", status_set, errors)

    actual_rules = {p.relative_to(repo).as_posix() for p in (repo / ".agents/rules").glob("*.md") if p.is_file()}
    actual_skills = {p.relative_to(repo).as_posix() for p in (repo / ".agents/skills").glob("*/SKILL.md") if p.is_file()}
    registered_rules = {entry.get("path") for entry in rules.values() if isinstance(entry.get("path"), str)}
    registered_skills = {entry.get("path") for entry in skills.values() if isinstance(entry.get("path"), str)}
    for path in sorted(actual_rules - registered_rules):
        errors.append(f"unregistered rule: {path}")
    for path in sorted(registered_rules - actual_rules):
        errors.append(f"registered rule not found: {path}")
    for path in sorted(actual_skills - registered_skills):
        errors.append(f"unregistered skill: {path}")
    for path in sorted(registered_skills - actual_skills):
        errors.append(f"registered skill not found: {path}")

    cross: set[str] = set()
    entries = data.get("cross_cutting_rules")
    if not isinstance(entries, list):
        errors.append("cross_cutting_rules must be a list")
    else:
        for index, entry in enumerate(entries):
            if not isinstance(entry, dict):
                errors.append(f"cross_cutting_rules[{index}] must be an object")
                continue
            rule_id, when = entry.get("id"), entry.get("applies_when")
            if not isinstance(rule_id, str) or rule_id in cross:
                errors.append(f"invalid or duplicate cross-cutting rule: {rule_id}")
            elif rule_id not in rules or rules[rule_id].get("status") not in RULE_OK:
                errors.append(f"cross-cutting rule is unknown or inactive: {rule_id}")
            else:
                cross.add(rule_id)
            if not isinstance(when, str) or not when.strip():
                errors.append(f"cross-cutting rule has empty applies_when: {rule_id}")

    for skill_id, entry in skills.items():
        if entry.get("status") == "redirected":
            target = entry.get("replaced_by")
            if target not in skills or skills[target].get("status") not in SKILL_OK:
                errors.append(f"invalid redirect: {skill_id} -> {target}")

    memories = data.get("memory_layers")
    if not isinstance(memories, list):
        errors.append("memory_layers must be a list")
    else:
        seen: set[str] = set()
        for index, entry in enumerate(memories):
            if not isinstance(entry, dict):
                errors.append(f"memory_layers[{index}] must be an object")
                continue
            memory_id, path = entry.get("id"), entry.get("path")
            if not isinstance(memory_id, str) or memory_id in seen:
                errors.append(f"invalid or duplicate memory id: {memory_id}")
            else:
                seen.add(memory_id)
            if not relpath(path) or not nonempty_file(repo / path):
                errors.append(f"memory path missing or invalid: {path}")
            if entry.get("canonical") is not False:
                errors.append(f"memory must declare canonical=false: {memory_id}")
            if not strings(entry.get("subordinate_to")):
                errors.append(f"memory subordinate_to must be non-empty: {memory_id}")

    profile_ids: set[str] = set()
    profiles = data.get("validation_profiles")
    if not isinstance(profiles, list):
        errors.append("validation_profiles must be a list")
    else:
        for index, entry in enumerate(profiles):
            if not isinstance(entry, dict):
                errors.append(f"validation_profiles[{index}] must be an object")
                continue
            profile_id = entry.get("id")
            if not isinstance(profile_id, str) or profile_id in profile_ids:
                errors.append(f"invalid or duplicate profile id: {profile_id}")
            else:
                profile_ids.add(profile_id)
            if not isinstance(entry.get("canonical_source"), str) or not entry["canonical_source"].strip():
                errors.append(f"profile canonical_source empty: {profile_id}")
            if not strings(entry.get("required_checks")):
                errors.append(f"profile required_checks empty: {profile_id}")
    if profile_ids != PROFILES:
        errors.append("validation profile ids do not match V2 baseline")

    route_ids: set[str] = set()
    routes = data.get("task_routes")
    if not isinstance(routes, list):
        errors.append("task_routes must be a list")
    else:
        for index, route in enumerate(routes):
            if not isinstance(route, dict):
                errors.append(f"task_routes[{index}] must be an object")
                continue
            route_id = route.get("id")
            if not isinstance(route_id, str) or route_id in route_ids:
                errors.append(f"invalid or duplicate route id: {route_id}")
                continue
            route_ids.add(route_id)
            req_rules = route_assets(route_id, "rules", route.get("rules"), rules, RULE_OK, errors)
            cond_rules = route_assets(route_id, "conditional_rules", route.get("conditional_rules"), rules, RULE_OK, errors, True)
            req_skills = route_assets(route_id, "skills", route.get("skills"), skills, SKILL_OK, errors)
            cond_skills = route_assets(route_id, "conditional_skills", route.get("conditional_skills"), skills, SKILL_OK, errors, True)
            for asset in sorted(req_rules & cond_rules):
                errors.append(f"rule is both required and conditional in {route_id}: {asset}")
            for asset in sorted(req_skills & cond_skills):
                errors.append(f"skill is both required and conditional in {route_id}: {asset}")
            for asset in sorted((req_rules | cond_rules) & cross):
                errors.append(f"route duplicates cross-cutting rule in {route_id}: {asset}")
            if route.get("validation_profile") not in profile_ids:
                errors.append(f"unknown validation profile for {route_id}")
            for field in ("semantic_sources", "machine_sources", "stop_conditions"):
                if not strings(route.get(field)):
                    errors.append(f"{route_id}.{field} must be non-empty")
            if route_id != "review.pr":
                baseline = {"atomic-task-gate", "branch-lifecycle", "validation", "git-commit", "pr"}
                for missing in sorted(baseline - req_skills):
                    errors.append(f"writable route {route_id} missing: {missing}")
            if route_id in {"code.cpp", "ui.qml", "build.cmake"} and "coding" not in req_skills:
                errors.append(f"implementation route {route_id} missing: coding")
            if route_id in {"docs.formal", "architecture.design"} and "docs-whisperer" not in req_skills:
                errors.append(f"document route {route_id} missing: docs-whisperer")
            if route_id == "architecture.design" and "planning" not in req_skills:
                errors.append("architecture.design missing: planning")
            if route_id == "review.pr" and req_skills != {"code-review"}:
                errors.append("review.pr required skills must be exactly code-review")
            if route_id == "release.delivery" and not {"owner-gate", "release-executor"} <= req_skills:
                errors.append("release.delivery missing owner-gate or release-executor")
    if route_ids != ROUTES:
        errors.append("task route ids do not match V2 baseline")

    adapters = data.get("adapters")
    if not isinstance(adapters, list):
        errors.append("adapters must be a list")
    else:
        seen: set[str] = set()
        valid_statuses = status_set
        for index, entry in enumerate(adapters):
            if not isinstance(entry, dict):
                errors.append(f"adapters[{index}] must be an object")
                continue
            adapter_id, path = entry.get("id"), entry.get("path")
            if not isinstance(adapter_id, str) or adapter_id in seen:
                errors.append(f"invalid or duplicate adapter id: {adapter_id}")
            else:
                seen.add(adapter_id)
            if not relpath(path):
                errors.append(f"adapter path invalid: {path}")
            if entry.get("status") not in valid_statuses:
                errors.append(f"adapter status invalid: {adapter_id}")
            if entry.get("canonical") is not False:
                errors.append(f"adapter must declare canonical=false: {adapter_id}")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan V2 Agent assets")
    parser.add_argument("--strict", action="store_true", help="Compatibility flag; checks always fail closed")
    parser.parse_args()
    repo = root()
    errors: list[str] = []
    print("# Huayan Agent Assets Check")
    for value in REQUIRED:
        if nonempty_file(repo / value):
            print(f"[OK] {value}")
        else:
            print(f"[MISSING/EMPTY] {value}")
            errors.append(f"required path missing or empty: {value}")
    for value in ("docs/05-ai-project-os",):
        if (repo / value).exists():
            errors.append(f"retired root restored: {value}")
        else:
            print(f"[RETIRED] {value}")
    if (repo / REGISTRY).is_file():
        try:
            errors.extend(validate(repo, load(repo / REGISTRY)))
        except ValueError as exc:
            errors.append(str(exc))
    if errors:
        print("\nstatus: blocked")
        for error in errors:
            print(f"- {error}")
        return 1
    print("\nstatus: ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
