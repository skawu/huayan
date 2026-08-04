#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Any

REGISTRY_PATH = ".agents/registry.json"
REQUIRED_PATHS = [
    "AGENTS.md",
    ".agents/README.md",
    REGISTRY_PATH,
    ".agents/memory/README.md",
    ".agents/templates/PR_TEMPLATE.md",
    ".agents/templates/issue-intake.md",
    ".agents/templates/atomic-task-plan.md",
    ".agents/templates/openspec-change.md",
    ".agents/templates/pr-writeback.md",
    ".agents/templates/review-evidence.md",
    ".agents/skills/atomic-task-gate/SKILL.md",
    ".agents/external/external-skill-references.md",
    "tools/ai-governance/check_text_encoding.py",
    "tools/ai-governance/check_agent_assets.py",
    "tools/ai-governance/check_pr_writeback.py",
    "tools/ai-governance/check_atomic_issue.py",
]
RETIRED_PATHS = ["docs/05-ai-project-os"]
SKILLS_DIR = ".agents/skills"
RULES_DIR = ".agents/rules"
REQUIRED_REGISTRY_KEYS = {
    "schema_version",
    "authority",
    "status_values",
    "rules",
    "cross_cutting_rules",
    "skills",
    "memory_layers",
    "validation_profiles",
    "task_routes",
    "adapters",
}


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def load_registry(path: Path) -> dict[str, Any]:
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


def discover_asset_files(root: Path, directory: str, filename: str) -> set[str]:
    asset_root = root / directory
    if not asset_root.exists():
        return set()
    return {
        path.relative_to(root).as_posix()
        for path in sorted(asset_root.glob(f"*/{filename}"))
        if path.is_file()
    }


def file_is_nonempty(path: Path) -> bool:
    try:
        return bool(path.read_text(encoding="utf-8-sig").strip())
    except (OSError, UnicodeError):
        return False


def validate_registry(root: Path, registry: dict[str, Any]) -> list[str]:
    errors: list[str] = []

    missing_keys = sorted(REQUIRED_REGISTRY_KEYS - set(registry))
    for key in missing_keys:
        errors.append(f"registry missing top-level key: {key}")

    if registry.get("schema_version") != 2:
        errors.append("registry schema_version must be 2")

    status_values = registry.get("status_values", [])
    if not isinstance(status_values, list) or not status_values:
        errors.append("registry status_values must be a non-empty list")
        status_set: set[str] = set()
    else:
        status_set = {str(value) for value in status_values}
        if len(status_set) != len(status_values):
            errors.append("registry status_values contains duplicates")

    entry_maps: dict[str, dict[str, dict[str, Any]]] = {}
    for group in ("rules", "skills"):
        entries = registry.get(group, [])
        if not isinstance(entries, list):
            errors.append(f"registry {group} must be a list")
            entry_maps[group] = {}
            continue

        by_id: dict[str, dict[str, Any]] = {}
        seen_paths: set[str] = set()
        for index, entry in enumerate(entries):
            location = f"{group}[{index}]"
            if not isinstance(entry, dict):
                errors.append(f"{location} must be an object")
                continue

            asset_id = entry.get("id")
            path_text = entry.get("path")
            status = entry.get("status")
            if not isinstance(asset_id, str) or not asset_id.strip():
                errors.append(f"{location} has invalid id")
                continue
            if asset_id in by_id:
                errors.append(f"duplicate {group} id: {asset_id}")
            else:
                by_id[asset_id] = entry

            if not isinstance(path_text, str) or not path_text.strip():
                errors.append(f"{location} has invalid path")
            else:
                normalized = Path(path_text)
                if normalized.is_absolute() or ".." in normalized.parts:
                    errors.append(f"{location} path must be repository-relative: {path_text}")
                if path_text in seen_paths:
                    errors.append(f"duplicate {group} path: {path_text}")
                seen_paths.add(path_text)
                asset_path = root / path_text
                if not asset_path.is_file():
                    errors.append(f"registered {group} path missing: {path_text}")
                elif not file_is_nonempty(asset_path):
                    errors.append(f"registered {group} path empty or unreadable: {path_text}")

            if status not in status_set:
                errors.append(f"{location} has unknown status: {status}")

        entry_maps[group] = by_id

    actual_skills = discover_asset_files(root, SKILLS_DIR, "SKILL.md")
    registered_skills = {
        str(entry.get("path"))
        for entry in registry.get("skills", [])
        if isinstance(entry, dict) and isinstance(entry.get("path"), str)
    }
    for path_text in sorted(actual_skills - registered_skills):
        errors.append(f"unregistered skill: {path_text}")
    for path_text in sorted(registered_skills - actual_skills):
        errors.append(f"registry skill not found in actual directory: {path_text}")

    actual_rules = {
        path.relative_to(root).as_posix()
        for path in sorted((root / RULES_DIR).glob("*.md"))
        if path.is_file()
    }
    registered_rules = {
        str(entry.get("path"))
        for entry in registry.get("rules", [])
        if isinstance(entry, dict) and isinstance(entry.get("path"), str)
    }
    for path_text in sorted(actual_rules - registered_rules):
        errors.append(f"unregistered rule: {path_text}")
    for path_text in sorted(registered_rules - actual_rules):
        errors.append(f"registry rule not found in actual directory: {path_text}")

    rule_map = entry_maps.get("rules", {})
    cross_cutting_rules = registry.get("cross_cutting_rules", [])
    if not isinstance(cross_cutting_rules, list):
        errors.append("registry cross_cutting_rules must be a list")
    else:
        cross_ids: set[str] = set()
        for index, entry in enumerate(cross_cutting_rules):
            if not isinstance(entry, dict):
                errors.append(f"cross_cutting_rules[{index}] must be an object")
                continue
            rule_id = entry.get("id")
            if not isinstance(rule_id, str) or not rule_id:
                errors.append(f"cross_cutting_rules[{index}] has invalid id")
            elif rule_id in cross_ids:
                errors.append(f"duplicate cross-cutting rule id: {rule_id}")
            elif rule_id not in rule_map:
                errors.append(f"cross-cutting rule references unknown rule: {rule_id}")
            else:
                cross_ids.add(rule_id)

    skill_map = entry_maps.get("skills", {})
    for asset_id, entry in skill_map.items():
        if entry.get("status") != "redirected":
            continue
        replacement = entry.get("replaced_by")
        if not isinstance(replacement, str) or not replacement:
            errors.append(f"redirected skill missing replaced_by: {asset_id}")
        elif replacement not in skill_map:
            errors.append(f"redirected skill target missing: {asset_id} -> {replacement}")
        elif skill_map[replacement].get("status") in {"redirected", "retired"}:
            errors.append(
                f"redirected skill target is not executable: {asset_id} -> {replacement}"
            )

    memory_layers = registry.get("memory_layers", [])
    if not isinstance(memory_layers, list):
        errors.append("registry memory_layers must be a list")
    else:
        memory_ids: set[str] = set()
        for index, entry in enumerate(memory_layers):
            location = f"memory_layers[{index}]"
            if not isinstance(entry, dict):
                errors.append(f"{location} must be an object")
                continue
            memory_id = entry.get("id")
            path_text = entry.get("path")
            status = entry.get("status")
            if not isinstance(memory_id, str) or not memory_id:
                errors.append(f"{location} has invalid id")
            elif memory_id in memory_ids:
                errors.append(f"duplicate memory layer id: {memory_id}")
            else:
                memory_ids.add(memory_id)
            if not isinstance(path_text, str) or not (root / path_text).is_file():
                errors.append(f"registered memory layer path missing: {path_text}")
            if status not in status_set:
                errors.append(f"{location} has unknown status: {status}")
            if entry.get("canonical") is not False:
                errors.append(f"memory layer must declare canonical=false: {memory_id}")

    profiles = registry.get("validation_profiles", [])
    profile_ids: set[str] = set()
    if not isinstance(profiles, list):
        errors.append("registry validation_profiles must be a list")
    else:
        for index, profile in enumerate(profiles):
            if not isinstance(profile, dict):
                errors.append(f"validation_profiles[{index}] must be an object")
                continue
            profile_id = profile.get("id")
            if not isinstance(profile_id, str) or not profile_id:
                errors.append(f"validation_profiles[{index}] has invalid id")
            elif profile_id in profile_ids:
                errors.append(f"duplicate validation profile id: {profile_id}")
            else:
                profile_ids.add(profile_id)

    routes = registry.get("task_routes", [])
    route_ids: set[str] = set()
    if not isinstance(routes, list) or not routes:
        errors.append("registry task_routes must be a non-empty list")
    else:
        for index, route in enumerate(routes):
            location = f"task_routes[{index}]"
            if not isinstance(route, dict):
                errors.append(f"{location} must be an object")
                continue
            route_id = route.get("id")
            if not isinstance(route_id, str) or not route_id:
                errors.append(f"{location} has invalid id")
                continue
            if route_id in route_ids:
                errors.append(f"duplicate task route id: {route_id}")
            route_ids.add(route_id)

            for rule_id in route.get("rules", []):
                if rule_id not in rule_map:
                    errors.append(f"{route_id} references unknown rule: {rule_id}")
            for skill_id in route.get("skills", []):
                skill = skill_map.get(skill_id)
                if skill is None:
                    errors.append(f"{route_id} references unknown skill: {skill_id}")
                elif skill.get("status") in {"redirected", "retired"}:
                    errors.append(
                        f"{route_id} references non-executable skill: {skill_id}"
                    )
            profile_id = route.get("validation_profile")
            if profile_id not in profile_ids:
                errors.append(
                    f"{route_id} references unknown validation profile: {profile_id}"
                )

    adapters = registry.get("adapters", [])
    if not isinstance(adapters, list):
        errors.append("registry adapters must be a list")
    else:
        adapter_ids: set[str] = set()
        for index, adapter in enumerate(adapters):
            if not isinstance(adapter, dict):
                errors.append(f"adapters[{index}] must be an object")
                continue
            adapter_id = adapter.get("id")
            if not isinstance(adapter_id, str) or not adapter_id:
                errors.append(f"adapters[{index}] has invalid id")
            elif adapter_id in adapter_ids:
                errors.append(f"duplicate adapter id: {adapter_id}")
            else:
                adapter_ids.add(adapter_id)
            if adapter.get("canonical") is not False:
                errors.append(
                    f"adapter must declare canonical=false: {adapter_id or index}"
                )

    return errors


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check Huayan's single-root AI Agent assets and V2 Registry"
    )
    parser.add_argument(
        "--strict",
        action="store_true",
        help="Compatibility flag. Core Registry and retired-root checks always fail closed.",
    )
    parser.parse_args()

    root = repo_root()
    errors: list[str] = []

    print("# Huayan Agent Assets Check")
    for path_text in REQUIRED_PATHS:
        path = root / path_text
        if path.is_file() and file_is_nonempty(path):
            print(f"[OK] {path_text}")
        elif path.is_file():
            print(f"[EMPTY] {path_text}")
            errors.append(f"required path empty or unreadable: {path_text}")
        else:
            print(f"[MISSING] {path_text}")
            errors.append(f"required path missing: {path_text}")

    for path_text in RETIRED_PATHS:
        path = root / path_text
        if path.exists():
            print(f"[RETIRED-ROOT-RESTORED] {path_text}")
            errors.append(f"retired root restored: {path_text}")
        else:
            print(f"[RETIRED] {path_text}")

    registry_path = root / REGISTRY_PATH
    if registry_path.is_file():
        try:
            registry = load_registry(registry_path)
            registry_errors = validate_registry(root, registry)
        except ValueError as exc:
            registry_errors = [str(exc)]
        if registry_errors:
            print("[REGISTRY] invalid")
            errors.extend(registry_errors)
        else:
            print("[REGISTRY] valid")

    if errors:
        print("\nstatus: blocked")
        for error in errors:
            print(f"- {error}")
        return 1

    print("\nstatus: ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
