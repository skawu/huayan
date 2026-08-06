"""Tool-neutral, read-only, deterministic Agent Context resolution.

AT-04A (Issue #1288) establishes an observability layer over existing canonical
facts. It resolves the assembly metadata the current task is tied to (Root
contract, Route, Phase, changed paths, Rules, Skills, sources, Profile, stop
conditions and asset sizing) WITHOUT inventing new product facts, copying Rule
or Skill bodies, or generating tool-private targets.

The resolver reuses ``resolve_instruction_scopes()`` from
``agent_governance.registry``; it never re-implements scope/path/conflict logic.
"""
from __future__ import annotations

import hashlib
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from .registry import Registry, is_valid_changed_path, resolve_instruction_scopes
from .repository import resolve_repo_path


CONTEXT_SCHEMA_VERSION = 1

#: Canonical asset category labels used in the emitted metadata.
CATEGORY_ROOT = "root"
CATEGORY_ROUTE_RULE = "route"
CATEGORY_CONDITIONAL_RULE = "conditional"
CATEGORY_CROSS_CUTTING = "cross-cutting"
CATEGORY_ACTIVE_SCOPE = "active-scope"
CATEGORY_SHADOW_SCOPE = "shadow-scope"
CATEGORY_SKILL = "skill"


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


@dataclass(frozen=True)
class AssetMetadata:
    """Canonical asset metadata: identity, path, status and byte size/hash."""

    id: str
    path: str
    status: str
    bytes: int
    sha256: str
    category: str
    origin: str = ""  # scope id / route id / "root"

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "category": self.category,
            "origin": self.origin,
        }


@dataclass(frozen=True)
class AgentContext:
    """Deterministic Agent Context view over canonical facts.

    ``blocked`` is fail-closed: any invalid input, missing canonical asset,
    resolver block or serialization failure yields an empty but explicitly
    blocked context with stable diagnostics. A blocked context must never be
    presented as a normal empty assembly.
    """

    route_id: str
    phase: str
    changed_paths: tuple[str, ...]
    include_shadow: bool
    blocked: bool
    diagnostics: tuple[str, ...]
    context_schema_version: int = CONTEXT_SCHEMA_VERSION
    root_contract: str = ""
    route_required_rules: tuple[str, ...] = ()
    conditional_rules: tuple[dict[str, str], ...] = ()
    cross_cutting_rules: tuple[dict[str, str], ...] = ()
    active_scoped_rules: tuple[str, ...] = ()
    shadow_scoped_rules: tuple[str, ...] = ()
    route_required_skills: tuple[str, ...] = ()
    conditional_skills: tuple[dict[str, str], ...] = ()
    semantic_sources: tuple[str, ...] = ()
    machine_sources: tuple[str, ...] = ()
    validation_profile: str = ""
    stop_conditions: tuple[str, ...] = ()
    assets: tuple[AssetMetadata, ...] = ()
    matched_scope_ids: tuple[str, ...] = ()
    assembled_scope_rule_ids: tuple[str, ...] = ()

    def declared_effective_rule_ids(self) -> tuple[str, ...]:
        """Route required Rules + active scoped Rules.

        Conditional Rules, conditional cross-cutting Rules and shadow Rules are
        intentionally excluded; they are never marked effective.
        """
        return tuple(sorted(set(self.route_required_rules) | set(self.active_scoped_rules)))

    def size_summary(self) -> dict[str, int]:
        total = 0
        by_category: dict[str, int] = {}
        for asset in self.assets:
            total += asset.bytes
            by_category[asset.category] = by_category.get(asset.category, 0) + asset.bytes
        return {
            "total_bytes": total,
            "asset_count": len(self.assets),
            "by_category_bytes": dict(sorted(by_category.items())),
        }

    def as_dict(self) -> dict[str, Any]:
        data: dict[str, Any] = {
            "context_schema_version": self.context_schema_version,
            "route_id": self.route_id,
            "phase": self.phase,
            "changed_paths": list(self.changed_paths),
            "include_shadow": self.include_shadow,
            "blocked": self.blocked,
            "diagnostics": list(self.diagnostics),
            "root_contract": self.root_contract,
            "route_required_rules": list(self.route_required_rules),
            "conditional_rules": list(self.conditional_rules),
            "cross_cutting_rules": list(self.cross_cutting_rules),
            "active_scoped_rules": list(self.active_scoped_rules),
            "shadow_scoped_rules": list(self.shadow_scoped_rules),
            "route_required_skills": list(self.route_required_skills),
            "conditional_skills": list(self.conditional_skills),
            "semantic_sources": list(self.semantic_sources),
            "machine_sources": list(self.machine_sources),
            "validation_profile": self.validation_profile,
            "stop_conditions": list(self.stop_conditions),
            "declared_effective_rule_ids": list(self.declared_effective_rule_ids()),
            "matched_scope_ids": list(self.matched_scope_ids),
            "assembled_scope_rule_ids": list(self.assembled_scope_rule_ids),
            "assets": [asset.as_dict() for asset in self.assets],
            "size_summary": self.size_summary(),
        }
        # deterministic key order is guaranteed by insertion order.
        return data


def _asset(
    registry: Registry,
    *,
    asset_id: str,
    path_value: str | None,
    status: str,
    category: str,
    origin: str = "",
    diagnostics: list[str],
) -> AssetMetadata | None:
    """Build AssetMetadata for a canonical asset path.

    Fails closed (returns None + a stable diagnostic) when the path is missing,
    escapes the repo, or is unreadable. No silent skipping.
    """
    if not path_value:
        diagnostics.append(f"canonical asset missing path: {asset_id}")
        return None
    try:
        resolved = resolve_repo_path(registry.root, path_value)
    except ValueError as exc:
        diagnostics.append(f"canonical asset path escapes repository: {asset_id}: {exc}")
        return None
    if not resolved.is_file():
        diagnostics.append(f"canonical asset path is missing or not a file: {asset_id}: {path_value}")
        return None
    try:
        raw = resolved.read_bytes()
    except OSError as exc:
        diagnostics.append(f"canonical asset unreadable: {asset_id}: {exc}")
        return None
    return AssetMetadata(
        id=asset_id,
        path=path_value,
        status=status,
        bytes=len(raw),
        sha256=_sha256(raw),
        category=category,
        origin=origin,
    )


def _dedupe_assets(assets: list[AssetMetadata]) -> tuple[AssetMetadata, ...]:
    seen: dict[tuple[str, str], AssetMetadata] = {}
    for asset in assets:
        key = (asset.id, asset.origin)
        if key not in seen:
            seen[key] = asset
    return tuple(seen[key] for key in sorted(seen.keys()))


def resolve_agent_context(
    registry: Registry,
    *,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool = False,
) -> AgentContext:
    """Resolve a deterministic, fail-closed Agent Context over canonical facts."""
    diagnostics: list[str] = []

    # changed path validation + dedupe preserving first-seen order.
    valid_paths: list[str] = []
    seen: set[str] = set()
    for path in changed_paths or []:
        if not is_valid_changed_path(path):
            diagnostics.append(
                "invalid changed path (must be repo-relative POSIX, no backslash/absolute/./..): "
                + repr(path)
            )
            continue
        if path not in seen:
            seen.add(path)
            valid_paths.append(path)
    if diagnostics:
        # invalid input always fails closed with empty assembly.
        return AgentContext(
            route_id=route_id,
            phase=phase,
            changed_paths=tuple(valid_paths),
            include_shadow=include_shadow,
            blocked=True,
            diagnostics=tuple(diagnostics),
        )

    routes = registry.by_id("task_routes")
    rules = registry.by_id("rules")
    skills = registry.by_id("skills")
    profiles = registry.by_id("validation_profiles")

    route = routes.get(route_id)
    if route is None:
        diagnostics.append(f"unknown route_id: {route_id}")
    if phase not in registry.phase_enum:
        diagnostics.append(f"unknown phase: {phase}")

    scope_resolution = resolve_instruction_scopes(
        registry,
        route_id=route_id,
        phase=phase,
        changed_paths=valid_paths,
        include_shadow=include_shadow,
    )
    if scope_resolution.blocked:
        diagnostics.extend(scope_resolution.diagnostics)

    root_contract_path = ""
    root_contract = registry.data.get("authority", {})
    if isinstance(root_contract, dict):
        value = root_contract.get("root_contract")
        if isinstance(value, str) and value:
            root_contract_path = value

    assets: list[AssetMetadata] = []
    route_required_rules: list[str] = []
    conditional_rules: list[dict[str, str]] = []
    cross_cutting_rules: list[dict[str, str]] = []
    active_scoped_rules: list[str] = []
    shadow_scoped_rules: list[str] = []
    route_required_skills: list[str] = []
    conditional_skills: list[dict[str, str]] = []
    semantic_sources: list[str] = []
    machine_sources: list[str] = []
    stop_conditions: list[str] = []
    validation_profile = ""

    # Root contract asset.
    if root_contract_path:
        asset = _asset(
            registry,
            asset_id="root_contract",
            path_value=root_contract_path,
            status="n/a",
            category=CATEGORY_ROOT,
            origin="root",
            diagnostics=diagnostics,
        )
        if asset is not None:
            assets.append(asset)
    else:
        diagnostics.append("authority.root_contract is missing or empty")

    if route is not None:
        validation_profile = route.get("validation_profile", "")
        semantic_sources = [s for s in route.get("semantic_sources", []) if isinstance(s, str)]
        machine_sources = [s for s in route.get("machine_sources", []) if isinstance(s, str)]
        stop_conditions = [s for s in route.get("stop_conditions", []) if isinstance(s, str)]
        for rule_id in route.get("rules", []) if isinstance(route.get("rules"), list) else []:
            if not isinstance(rule_id, str) or not rule_id:
                continue
            route_required_rules.append(rule_id)
            entry = rules.get(rule_id)
            if entry is None:
                diagnostics.append(f"route references unknown Rule: {route_id}.{rule_id}")
                continue
            asset = _asset(
                registry,
                asset_id=rule_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_ROUTE_RULE,
                origin=route_id,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)
        for item in route.get("conditional_rules", []) if isinstance(route.get("conditional_rules"), list) else []:
            if not isinstance(item, dict):
                continue
            rule_id = item.get("id")
            when = item.get("when", "")
            if not isinstance(rule_id, str) or not rule_id:
                continue
            conditional_rules.append({"id": rule_id, "when": str(when)})
            entry = rules.get(rule_id)
            if entry is None:
                diagnostics.append(f"route references unknown conditional Rule: {route_id}.{rule_id}")
                continue
            asset = _asset(
                registry,
                asset_id=rule_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_CONDITIONAL_RULE,
                origin=route_id,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)
        for skill_id in route.get("skills", []) if isinstance(route.get("skills"), list) else []:
            if not isinstance(skill_id, str) or not skill_id:
                continue
            route_required_skills.append(skill_id)
            entry = skills.get(skill_id)
            if entry is None:
                diagnostics.append(f"route references unknown Skill: {route_id}.{skill_id}")
                continue
            asset = _asset(
                registry,
                asset_id=skill_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_SKILL,
                origin=route_id,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)
        for item in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            if not isinstance(item, dict):
                continue
            skill_id = item.get("id")
            when = item.get("when", "")
            if not isinstance(skill_id, str) or not skill_id:
                continue
            conditional_skills.append({"id": skill_id, "when": str(when)})

    for item in registry.data.get("cross_cutting_rules", []) if isinstance(registry.data.get("cross_cutting_rules"), list) else []:
        if not isinstance(item, dict):
            continue
        rule_id = item.get("id")
        applies_when = item.get("applies_when", "")
        if not isinstance(rule_id, str) or not rule_id:
            continue
        cross_cutting_rules.append({"id": rule_id, "applies_when": str(applies_when)})
        entry = rules.get(rule_id)
        if entry is None:
            diagnostics.append(f"cross-cutting references unknown Rule: {rule_id}")
            continue
        asset = _asset(
            registry,
            asset_id=rule_id,
            path_value=entry.get("path"),
            status=entry.get("status", ""),
            category=CATEGORY_CROSS_CUTTING,
            origin="cross-cutting",
            diagnostics=diagnostics,
        )
        if asset is not None:
            assets.append(asset)

    # Scoped Rules split by enforcement (active vs shadow preview).
    for scope in registry.scopes():
        scope_id = scope.get("id")
        if not isinstance(scope_id, str) or not scope_id:
            continue
        if scope_id not in scope_resolution.matched_scope_ids:
            continue
        enforcement = scope.get("enforcement", "shadow")
        for rule_id in scope.get("rules", []) if isinstance(scope.get("rules"), list) else []:
            if not isinstance(rule_id, str) or not rule_id:
                continue
            if enforcement == "active":
                if rule_id not in active_scoped_rules:
                    active_scoped_rules.append(rule_id)
            else:
                if rule_id not in shadow_scoped_rules:
                    shadow_scoped_rules.append(rule_id)
            entry = rules.get(rule_id)
            if entry is None:
                diagnostics.append(f"scope references unknown Rule: {scope_id}.{rule_id}")
                continue
            asset = _asset(
                registry,
                asset_id=rule_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_ACTIVE_SCOPE if enforcement == "active" else CATEGORY_SHADOW_SCOPE,
                origin=scope_id,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)

    if validation_profile and validation_profile not in profiles:
        diagnostics.append(f"route references unknown validation profile: {route_id}.{validation_profile}")

    blocked = bool(diagnostics)
    return AgentContext(
        route_id=route_id,
        phase=phase,
        changed_paths=tuple(valid_paths),
        include_shadow=include_shadow,
        blocked=blocked,
        diagnostics=tuple(sorted(set(diagnostics))),
        root_contract=root_contract_path,
        route_required_rules=tuple(sorted(set(route_required_rules))),
        conditional_rules=tuple(sorted(conditional_rules, key=lambda item: (item["id"], item["when"]))),
        cross_cutting_rules=tuple(sorted(cross_cutting_rules, key=lambda item: (item["id"], item["applies_when"]))),
        active_scoped_rules=tuple(sorted(set(active_scoped_rules))),
        shadow_scoped_rules=tuple(sorted(set(shadow_scoped_rules))),
        route_required_skills=tuple(sorted(set(route_required_skills))),
        conditional_skills=tuple(sorted(conditional_skills, key=lambda item: (item["id"], item["when"]))),
        semantic_sources=tuple(semantic_sources),
        machine_sources=tuple(machine_sources),
        validation_profile=validation_profile,
        stop_conditions=tuple(stop_conditions),
        assets=_dedupe_assets(assets),
        matched_scope_ids=scope_resolution.matched_scope_ids,
        assembled_scope_rule_ids=scope_resolution.assembled_rule_ids,
    )
