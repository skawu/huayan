from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path
from typing import Any

from .diagnostics import Diagnostic, Reporter
from .repository import normalize_path, resolve_repo_path, read_text


REGISTRY_PATH = ".agents/registry.json"
REQUIRED_TOP_LEVEL = {
    "schema_version", "name", "authority", "status_values", "rules",
    "cross_cutting_rules", "skills", "memory_layers", "validation_profiles",
    "task_routes", "adapters", "external_assets", "governance_policies",
}
ENTRY_GROUPS = (
    "rules", "skills", "memory_layers", "validation_profiles", "task_routes",
    "adapters", "external_assets",
)
EXECUTABLE_SKILL_STATUSES = {"active", "restricted"}
EXECUTABLE_RULE_STATUSES = {"active"}


class RegistryError(ValueError):
    pass


@dataclass(frozen=True)
class Registry:
    root: Path
    data: dict[str, Any]

    @classmethod
    def load(cls, root: Path, path: str = REGISTRY_PATH) -> "Registry":
        registry_path = resolve_repo_path(root, path)
        try:
            data = json.loads(read_text(registry_path))
        except FileNotFoundError as exc:
            raise RegistryError(f"registry missing: {path}") from exc
        except json.JSONDecodeError as exc:
            raise RegistryError(f"registry JSON invalid: {path}:{exc.lineno}:{exc.colno}: {exc.msg}") from exc
        if not isinstance(data, dict):
            raise RegistryError("registry root must be a JSON object")
        return cls(root=root, data=data)

    def entries(self, group: str) -> list[dict[str, Any]]:
        value = self.data.get(group, [])
        return [entry for entry in value if isinstance(entry, dict)] if isinstance(value, list) else []

    def by_id(self, group: str) -> dict[str, dict[str, Any]]:
        return {
            entry["id"]: entry for entry in self.entries(group)
            if isinstance(entry.get("id"), str) and entry.get("id")
        }

    @property
    def policies(self) -> dict[str, Any]:
        value = self.data.get("governance_policies")
        return value if isinstance(value, dict) else {}

    def deprecated_references(self) -> list[dict[str, Any]]:
        value = self.policies.get("deprecated_references", [])
        return [item for item in value if isinstance(item, dict)] if isinstance(value, list) else []


def _string_list(value: Any) -> bool:
    return isinstance(value, list) and all(isinstance(item, str) and item.strip() for item in value)


def _check_entries(reporter: Reporter, registry: Registry, group: str, status_set: set[str]) -> dict[str, dict[str, Any]]:
    raw = registry.data.get(group)
    if not isinstance(raw, list):
        reporter.error("R011", f"{group} must be a list", REGISTRY_PATH)
        return {}
    result: dict[str, dict[str, Any]] = {}
    paths: set[str] = set()
    for index, entry in enumerate(raw):
        location = f"{REGISTRY_PATH}#{group}[{index}]"
        if not isinstance(entry, dict):
            reporter.error("R012", f"{group} entry must be an object", location)
            continue
        asset_id = entry.get("id")
        if not isinstance(asset_id, str) or not asset_id.strip():
            reporter.error("R005", "entry id must be non-empty text", location)
            continue
        if asset_id in result:
            reporter.error("R006", f"duplicate {group} id: {asset_id}", location)
        result[asset_id] = entry
        if group not in {"validation_profiles", "task_routes"}:
            path_value = entry.get("path")
            if not isinstance(path_value, str) or not path_value.strip():
                reporter.error("R007", "entry path must be non-empty text", location)
            else:
                normalized = normalize_path(path_value)
                if normalized in paths:
                    reporter.error("R008", f"duplicate {group} path: {normalized}", location)
                paths.add(normalized)
                try:
                    resolved = resolve_repo_path(registry.root, path_value)
                except ValueError as exc:
                    reporter.error("R014", str(exc), path_value)
                else:
                    optional_adapter = group == "adapters" and entry.get("required") is False
                    if not resolved.exists() and not optional_adapter:
                        reporter.error("R015", "registered path does not exist", path_value)
                    elif resolved.is_file():
                        try:
                            if not read_text(resolved).strip():
                                reporter.error("R016", "registered file is empty", path_value)
                        except (OSError, UnicodeError) as exc:
                            reporter.error("R017", f"registered file unreadable: {exc}", path_value)
            if entry.get("status") not in status_set:
                reporter.error("R013", f"unknown lifecycle status: {entry.get('status')}", location)
    return result


def validate_registry(registry: Registry) -> tuple[Diagnostic, ...]:
    reporter = Reporter()
    data = registry.data
    for key in sorted(REQUIRED_TOP_LEVEL - set(data)):
        reporter.error("R003", f"missing top-level key: {key}", REGISTRY_PATH)
    if data.get("schema_version") != 2:
        reporter.error("R004", "schema_version must be 2", REGISTRY_PATH)
    statuses = data.get("status_values")
    if not _string_list(statuses) or not statuses:
        reporter.error("R009", "status_values must be a non-empty string list", REGISTRY_PATH)
        status_set: set[str] = set()
    else:
        status_set = set(statuses)
        if len(status_set) != len(statuses):
            reporter.error("R010", "status_values contains duplicates", REGISTRY_PATH)

    maps = {group: _check_entries(reporter, registry, group, status_set) for group in ENTRY_GROUPS}
    skills = maps.get("skills", {})
    rules = maps.get("rules", {})
    profiles = maps.get("validation_profiles", {})
    routes = maps.get("task_routes", {})

    for skill_id, entry in skills.items():
        target = entry.get("replaced_by")
        if entry.get("status") == "redirected":
            if not isinstance(target, str) or not target:
                reporter.error("R018", f"redirected Skill missing replaced_by: {skill_id}", REGISTRY_PATH)
            elif target not in skills:
                reporter.error("R019", f"redirect target missing: {skill_id} -> {target}", REGISTRY_PATH)
            elif skills[target].get("status") not in EXECUTABLE_SKILL_STATUSES:
                reporter.error("R020", f"redirect target not executable: {skill_id} -> {target}", REGISTRY_PATH)
        elif target is not None:
            reporter.error("R021", f"non-redirected Skill declares replaced_by: {skill_id}", REGISTRY_PATH)
    for skill_id in skills:
        seen: set[str] = set()
        cursor = skill_id
        while cursor in skills and skills[cursor].get("status") == "redirected":
            if cursor in seen:
                reporter.error("R022", f"redirect cycle detected at: {skill_id}", REGISTRY_PATH)
                break
            seen.add(cursor)
            target = skills[cursor].get("replaced_by")
            if not isinstance(target, str):
                break
            cursor = target

    cross_ids: set[str] = set()
    cross = data.get("cross_cutting_rules")
    if not isinstance(cross, list):
        reporter.error("R023", "cross_cutting_rules must be a list", REGISTRY_PATH)
        cross = []
    for index, item in enumerate(cross):
        if not isinstance(item, dict):
            reporter.error("R023", "cross-cutting entry must be an object", REGISTRY_PATH)
            continue
        rule_id = item.get("id")
        if not isinstance(rule_id, str) or not rule_id:
            reporter.error("R023", "cross-cutting rule id must be non-empty", REGISTRY_PATH)
        elif rule_id in cross_ids:
            reporter.error("R024", f"duplicate cross-cutting rule: {rule_id}", REGISTRY_PATH)
        elif rule_id not in rules or rules[rule_id].get("status") not in EXECUTABLE_RULE_STATUSES:
            reporter.error("R025", f"cross-cutting rule unknown or inactive: {rule_id}", REGISTRY_PATH)
        else:
            cross_ids.add(rule_id)
        if not isinstance(item.get("applies_when"), str) or not item["applies_when"].strip():
            reporter.error("R026", f"cross-cutting rule has empty applies_when: {rule_id}", REGISTRY_PATH)

    for route_id, route in routes.items():
        for field, assets, allowed, conditional in (
            ("rules", rules, EXECUTABLE_RULE_STATUSES, False),
            ("conditional_rules", rules, EXECUTABLE_RULE_STATUSES, True),
            ("skills", skills, EXECUTABLE_SKILL_STATUSES, False),
            ("conditional_skills", skills, EXECUTABLE_SKILL_STATUSES, True),
        ):
            value = route.get(field, [] if conditional else None)
            if conditional and value is None:
                continue
            if not isinstance(value, list):
                reporter.error("R027", f"{route_id}.{field} must be a list", REGISTRY_PATH)
                continue
            found: set[str] = set()
            for index, item in enumerate(value):
                asset_id = item
                if conditional:
                    if not isinstance(item, dict):
                        reporter.error("R028", f"{route_id}.{field}[{index}] must be an object", REGISTRY_PATH)
                        continue
                    asset_id = item.get("id")
                    if not isinstance(item.get("when"), str) or not item["when"].strip():
                        reporter.error("R029", f"conditional asset has empty when: {route_id}.{asset_id}", REGISTRY_PATH)
                if not isinstance(asset_id, str) or not asset_id:
                    reporter.error("R030", f"{route_id}.{field}[{index}] has invalid id", REGISTRY_PATH)
                    continue
                if asset_id in found:
                    reporter.error("R031", f"duplicate route asset: {route_id}.{field}.{asset_id}", REGISTRY_PATH)
                found.add(asset_id)
                entry = assets.get(asset_id)
                if entry is None:
                    reporter.error("R032", f"unknown route asset: {route_id}.{asset_id}", REGISTRY_PATH)
                elif entry.get("status") not in allowed:
                    reporter.error("R033", f"route references non-executable asset: {route_id}.{asset_id}", REGISTRY_PATH)
            for duplicated in sorted(found & cross_ids if field in {"rules", "conditional_rules"} else set()):
                reporter.error("R034", f"route duplicates cross-cutting rule: {route_id}.{duplicated}", REGISTRY_PATH)
        required_rules = {item for item in route.get("rules", []) if isinstance(item, str)}
        conditional_rules = {item.get("id") for item in route.get("conditional_rules", []) if isinstance(item, dict)}
        required_skills = {item for item in route.get("skills", []) if isinstance(item, str)}
        conditional_skills = {item.get("id") for item in route.get("conditional_skills", []) if isinstance(item, dict)}
        for item in sorted(required_rules & conditional_rules):
            reporter.error("R035", f"rule is required and conditional: {route_id}.{item}", REGISTRY_PATH)
        for item in sorted(required_skills & conditional_skills):
            reporter.error("R036", f"Skill is required and conditional: {route_id}.{item}", REGISTRY_PATH)
        profile_id = route.get("validation_profile")
        if profile_id not in profiles:
            reporter.error("R037", f"route references unknown validation profile: {route_id}.{profile_id}", REGISTRY_PATH)
        for field in ("semantic_sources", "machine_sources", "stop_conditions"):
            if not _string_list(route.get(field)) or not route.get(field):
                reporter.error("R038", f"{route_id}.{field} must be a non-empty string list", REGISTRY_PATH)

    for profile_id, profile in profiles.items():
        if not isinstance(profile.get("canonical_source"), str) or not profile["canonical_source"].strip():
            reporter.error("R039", f"validation profile canonical_source is empty: {profile_id}", REGISTRY_PATH)
        if not _string_list(profile.get("required_checks")) or not profile.get("required_checks"):
            reporter.error("R040", f"validation profile required_checks is empty: {profile_id}", REGISTRY_PATH)

    for group in ("memory_layers", "adapters", "external_assets"):
        for entry_id, entry in maps.get(group, {}).items():
            if entry.get("canonical") is not False:
                reporter.error("R041", f"{group} entry must declare canonical=false: {entry_id}", REGISTRY_PATH)
    for entry_id, entry in maps.get("memory_layers", {}).items():
        if not _string_list(entry.get("subordinate_to")) or not entry.get("subordinate_to"):
            reporter.error("R042", f"memory layer subordinate_to is empty: {entry_id}", REGISTRY_PATH)

    policies = data.get("governance_policies")
    if not isinstance(policies, dict):
        reporter.error("R043", "governance_policies must be an object", REGISTRY_PATH)
    else:
        required_routes = policies.get("required_routes")
        if not _string_list(required_routes) or set(required_routes) != set(routes):
            reporter.error("R044", "required_routes must exactly match task_routes ids", REGISTRY_PATH)
        deprecated = policies.get("deprecated_references")
        if not isinstance(deprecated, list):
            reporter.error("R045", "deprecated_references must be a list", REGISTRY_PATH)
        else:
            ids: set[str] = set()
            for index, item in enumerate(deprecated):
                if not isinstance(item, dict):
                    reporter.error("R046", f"deprecated_references[{index}] must be an object", REGISTRY_PATH)
                    continue
                ref_id = item.get("id")
                if not isinstance(ref_id, str) or not ref_id:
                    reporter.error("R047", "deprecated reference id must be non-empty", REGISTRY_PATH)
                elif ref_id in ids:
                    reporter.error("R048", f"duplicate deprecated reference id: {ref_id}", REGISTRY_PATH)
                else:
                    ids.add(ref_id)
                if not isinstance(item.get("pattern"), str) or not item["pattern"]:
                    reporter.error("R049", f"deprecated reference pattern is empty: {ref_id}", REGISTRY_PATH)
                if not _string_list(item.get("allowed_paths", [])):
                    reporter.error("R050", f"deprecated reference allowed_paths invalid: {ref_id}", REGISTRY_PATH)
    return reporter.items
