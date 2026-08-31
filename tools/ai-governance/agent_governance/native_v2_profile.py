"""Fail-closed Native-v2 adapter profile from the canonical Registry.

This module is repository-specific adapter configuration, never Work Control
Authority. Ordinary Native-v2 execution fails closed when the current-main
Registry does not expose one coherent control-plane profile.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from pathlib import Path
from typing import Any


class NativeV2ProfileError(ValueError):
    pass


@dataclass(frozen=True)
class NativeV2Profile:
    repository: str
    owner: str
    project_number: int
    default_branch: str
    project_fields: dict[str, str]
    branch_prefix_by_route: dict[str, str]
    validation_profile_by_route: dict[str, str]
    branch_pattern: str
    fresh_branch_template: str

    def canonical_branch(self, route: str, issue: int) -> str:
        if issue <= 0:
            raise NativeV2ProfileError("issue must be positive")
        prefix = self.branch_prefix_by_route.get(route)
        if prefix is None:
            raise NativeV2ProfileError(f"route missing Native-v2 branch mapping: {route!r}")
        try:
            branch = self.fresh_branch_template.format(prefix=prefix, issue=issue)
        except (KeyError, ValueError) as exc:
            raise NativeV2ProfileError(f"invalid fresh branch template: {exc}") from exc
        if re.fullmatch(self.branch_pattern, branch) is None:
            raise NativeV2ProfileError(
                f"generated Native-v2 branch violates Registry git policy: {branch!r}")
        return branch


def _repo_root() -> Path:
    return Path(__file__).resolve().parents[3]


def _nonempty(value: Any, name: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise NativeV2ProfileError(f"{name} must be non-empty text")
    return value.strip()


def load_profile(root: Path | None = None) -> NativeV2Profile:
    repo_root = (root or _repo_root()).resolve()
    path = repo_root / ".agents" / "registry.json"
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise NativeV2ProfileError(f"Native-v2 Registry profile unreadable: {exc}") from exc
    if not isinstance(data, dict):
        raise NativeV2ProfileError("Registry root must be an object")

    policies = data.get("governance_policies")
    if not isinstance(policies, dict):
        raise NativeV2ProfileError("Registry governance_policies missing")
    raw = policies.get("native_v2_control_plane")
    if not isinstance(raw, dict):
        raise NativeV2ProfileError("Registry native_v2_control_plane profile missing")

    repository = _nonempty(raw.get("repository"), "native_v2_control_plane.repository")
    if repository.count("/") != 1 or any(not part for part in repository.split("/")):
        raise NativeV2ProfileError("native_v2_control_plane.repository must be owner/name")
    owner = _nonempty(raw.get("project_owner"), "native_v2_control_plane.project_owner")
    if repository.split("/", 1)[0] != owner:
        raise NativeV2ProfileError("native_v2 repository owner and project_owner drift")

    project_number = raw.get("project_number")
    if isinstance(project_number, bool) or not isinstance(project_number, int) or project_number <= 0:
        raise NativeV2ProfileError("native_v2 project_number must be positive integer")

    fields = raw.get("project_field_titles")
    field_keys = {"work_type", "product_stage", "product_version"}
    if not isinstance(fields, dict) or set(fields) != field_keys:
        raise NativeV2ProfileError(
            "project_field_titles must contain exactly work_type/product_stage/product_version")
    project_fields = {key: _nonempty(fields[key], f"project_field_titles.{key}") for key in sorted(field_keys)}

    default_branch = _nonempty(raw.get("default_branch"), "native_v2 default_branch")
    fresh_branch_template = _nonempty(raw.get("fresh_branch_template"), "fresh_branch_template")

    git_policy = policies.get("git_policy")
    if not isinstance(git_policy, dict):
        raise NativeV2ProfileError("Registry git_policy missing")
    git_default = _nonempty(git_policy.get("default_base"), "git_policy.default_base")
    if default_branch != git_default:
        raise NativeV2ProfileError("Native-v2 default_branch drifts from git_policy.default_base")
    branch_pattern = _nonempty(git_policy.get("branch_pattern"), "git_policy.branch_pattern")
    try:
        branch_re = re.compile(branch_pattern)
    except re.error as exc:
        raise NativeV2ProfileError(f"git_policy.branch_pattern invalid: {exc}") from exc
    branch_types = git_policy.get("branch_types")
    if not isinstance(branch_types, list) or not branch_types or any(
        not isinstance(item, str) or not item for item in branch_types
    ):
        raise NativeV2ProfileError("git_policy.branch_types must be non-empty text list")
    allowed_prefixes = set(branch_types)

    routes = data.get("task_routes")
    if not isinstance(routes, list) or not routes:
        raise NativeV2ProfileError("Registry task_routes missing")
    validation_profiles = data.get("validation_profiles")
    if not isinstance(validation_profiles, list):
        raise NativeV2ProfileError("Registry validation_profiles missing")
    known_validation = {
        item.get("id") for item in validation_profiles
        if isinstance(item, dict) and isinstance(item.get("id"), str) and item.get("id")
    }
    route_ids: set[str] = set()
    validation_by_route: dict[str, str] = {}
    for item in routes:
        if not isinstance(item, dict):
            raise NativeV2ProfileError("Registry task_routes contains non-object entry")
        route_id = _nonempty(item.get("id"), "task_routes.id")
        if route_id in route_ids:
            raise NativeV2ProfileError(f"duplicate task route: {route_id}")
        route_ids.add(route_id)
        validation = _nonempty(item.get("validation_profile"), f"task_routes.{route_id}.validation_profile")
        if validation not in known_validation:
            raise NativeV2ProfileError(
                f"task route {route_id!r} references unknown validation profile {validation!r}")
        validation_by_route[route_id] = validation

    mapping = raw.get("branch_prefix_by_route")
    if not isinstance(mapping, dict) or set(mapping) != route_ids:
        raise NativeV2ProfileError(
            "branch_prefix_by_route keys must exactly equal Registry task route ids")
    branch_by_route: dict[str, str] = {}
    for route_id in sorted(route_ids):
        prefix = _nonempty(mapping.get(route_id), f"branch_prefix_by_route.{route_id}")
        if prefix not in allowed_prefixes:
            raise NativeV2ProfileError(
                f"branch prefix {prefix!r} for {route_id!r} is not allowed by git_policy.branch_types")
        try:
            sample = fresh_branch_template.format(prefix=prefix, issue=123)
        except (KeyError, ValueError) as exc:
            raise NativeV2ProfileError(f"invalid fresh_branch_template: {exc}") from exc
        if branch_re.fullmatch(sample) is None:
            raise NativeV2ProfileError(
                f"branch mapping for {route_id!r} violates git_policy.branch_pattern")
        branch_by_route[route_id] = prefix

    return NativeV2Profile(
        repository=repository,
        owner=owner,
        project_number=project_number,
        default_branch=default_branch,
        project_fields=project_fields,
        branch_prefix_by_route=branch_by_route,
        validation_profile_by_route=validation_by_route,
        branch_pattern=branch_pattern,
        fresh_branch_template=fresh_branch_template,
    )


PROFILE = load_profile()
