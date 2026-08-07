"""Tool-neutral, read-only, deterministic Agent Context resolution.

AT-04A (Issue #1288) establishes an observability layer over existing canonical
facts. It resolves the assembly metadata the current task is tied to (Root
contract, Registry, Route, Phase, changed paths, Rules, Skills, sources,
Profile, stop conditions and asset sizing) WITHOUT inventing new product facts,
copying Rule or Skill bodies, or generating tool-private targets.

The resolver reuses ``resolve_instruction_scopes()`` from
``agent_governance.registry``; it never re-implements scope/path/conflict logic.
Lifecycle status constants are reused from ``agent_governance.registry`` so the
resolver does not maintain a second, drift-prone status table.

Fail-closed guarantees:
- invalid input (unknown Route/Phase, illegal changed path) -> blocked
- missing / unreadable / non-UTF-8 canonical asset -> blocked + stable diagnostic
- asset lifecycle status not usable for its source category -> blocked
- unknown conditional Skill (not just required) -> blocked
"""
from __future__ import annotations

import hashlib
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .registry import (
    EXECUTABLE_RULE_STATUSES,
    EXECUTABLE_SKILL_STATUSES,
    SCOPE_EXECUTABLE_RULE_STATUSES,
    REGISTRY_PATH,
    Registry,
    is_valid_changed_path,
    resolve_instruction_scopes,
    resolve_phase_skill_plan,
)
from .repository import resolve_repo_path


# AT-06 (schema v3): Context becomes phase-aware. Only the current-phase required
# Skills plus the explicitly selected conditional Skills are read as Skill assets;
# deferred route Skills are metadata-only (never read). The legacy
# ``route_required_skills`` field is frozen to the full declared set for audit.
CONTEXT_SCHEMA_VERSION = 3

#: Canonical asset category labels used in the emitted metadata.
CATEGORY_ROOT = "root"
CATEGORY_REGISTRY = "registry"
CATEGORY_ROUTE_RULE = "route"
CATEGORY_CONDITIONAL_RULE = "conditional"
CATEGORY_CROSS_CUTTING = "cross-cutting"
CATEGORY_ACTIVE_SCOPE = "active-scope"
CATEGORY_SHADOW_SCOPE = "shadow-scope"
CATEGORY_SKILL = "skill"

#: Canonical statuses for the root contract and the Registry source itself.
ROOT_STATUSES = {"active", "n/a"}
#: Shadow preview: frozen non-effective statuses may be surfaced for review.
#: ``retired`` and out-of-registry statuses are never accepted as assets.
SHADOW_PREVIEW_STATUSES = {"active", "restricted", "manual-only", "redirected", "needs-review"}


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


@dataclass(frozen=True)
class Reference:
    """A single (category, origin) reference to a physical asset."""

    category: str
    origin: str

    def as_dict(self) -> dict[str, Any]:
        return {"category": self.category, "origin": self.origin}


@dataclass(frozen=True)
class AssetMetadata:
    """Physical canonical asset metadata: identity, path, status and UTF-8 byte size/hash.

    One entry per unique physical file. Multiple Route/Scope references to the
    same file are preserved in ``references``; ``bytes``/``sha256`` are counted
    exactly once.
    """

    id: str
    path: str
    status: str
    bytes: int
    sha256: str
    category: str
    origin: str
    references: tuple[Reference, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "category": self.category,
            "origin": self.origin,
            "references": [ref.as_dict() for ref in self.references],
        }


@dataclass(frozen=True)
class SourceMetadata:
    """Read-only canonical source (Root contract / Registry) with stable hash."""

    kind: str
    path: str
    bytes: int
    sha256: str
    status: str

    def as_dict(self) -> dict[str, Any]:
        return {
            "kind": self.kind,
            "path": self.path,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "status": self.status,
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
    root_contract_metadata: SourceMetadata | None = None
    registry: SourceMetadata | None = None
    route_required_rules: tuple[str, ...] = ()
    conditional_rules: tuple[dict[str, str], ...] = ()
    cross_cutting_rules: tuple[dict[str, str], ...] = ()
    active_scoped_rules: tuple[str, ...] = ()
    shadow_scoped_rules: tuple[str, ...] = ()
    # Legacy audit field frozen to the full declared route Skill set (AT-06).
    route_required_skills: tuple[str, ...] = ()
    conditional_skills: tuple[dict[str, str], ...] = ()
    # AT-06 phase-aware Skill plan fields.
    route_declared_skills: tuple[str, ...] = ()
    phase_required_skills: tuple[str, ...] = ()
    deferred_route_skills: tuple[str, ...] = ()
    eligible_conditional_skills: tuple[dict[str, str], ...] = ()
    ineligible_conditional_skills: tuple[dict[str, str], ...] = ()
    selected_conditional_skill_ids: tuple[str, ...] = ()
    default_full_body_count: int = 0
    effective_full_body_count: int = 0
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

    def size_summary(self) -> dict[str, Any]:
        """Actual unique physical file volume, plus reference-based breakdown.

        ``total_bytes``/``unique_total_bytes`` reflect unique files (each
        physical asset counted once), which is the actual context size.
        ``by_category_bytes``/``by_origin_bytes`` accumulate over references and
        may double-count a shared file across sources; they are labeled as
        reference-based breakdowns.
        """
        unique_bytes = sum(asset.bytes for asset in self.assets)
        by_category: dict[str, int] = {}
        by_origin: dict[str, int] = {}
        for asset in self.assets:
            for ref in asset.references:
                by_category[ref.category] = by_category.get(ref.category, 0) + asset.bytes
                by_origin[ref.origin] = by_origin.get(ref.origin, 0) + asset.bytes
        return {
            "total_bytes": unique_bytes,
            "unique_total_bytes": unique_bytes,
            "asset_count": len(self.assets),
            "unique_file_count": len(self.assets),
            "by_category_bytes": dict(sorted(by_category.items())),
            "by_origin_bytes": dict(sorted(by_origin.items())),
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
            "root_contract_metadata": self.root_contract_metadata.as_dict()
            if self.root_contract_metadata is not None else None,
            "registry": self.registry.as_dict() if self.registry is not None else None,
            "route_required_rules": list(self.route_required_rules),
            "conditional_rules": list(self.conditional_rules),
            "cross_cutting_rules": list(self.cross_cutting_rules),
            "active_scoped_rules": list(self.active_scoped_rules),
            "shadow_scoped_rules": list(self.shadow_scoped_rules),
            "route_required_skills": list(self.route_required_skills),
            "conditional_skills": list(self.conditional_skills),
            "route_declared_skills": list(self.route_declared_skills),
            "phase_required_skills": list(self.phase_required_skills),
            "deferred_route_skills": list(self.deferred_route_skills),
            "eligible_conditional_skills": list(self.eligible_conditional_skills),
            "ineligible_conditional_skills": list(self.ineligible_conditional_skills),
            "selected_conditional_skill_ids": list(self.selected_conditional_skill_ids),
            "default_full_body_count": self.default_full_body_count,
            "effective_full_body_count": self.effective_full_body_count,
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


def _read_utf8_bytes(
    registry: Registry,
    *,
    asset_id: str,
    path_value: str | None,
    diagnostics: list[str],
) -> bytes | None:
    """Read a canonical asset, enforcing a strict UTF-8 decode.

    Fails closed (None + stable diagnostic) when the path is missing, escapes
    the repo, is unreadable, or decodes as non-UTF-8. ``bytes`` semantics stay
    on the original UTF-8 encoded bytes.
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
    try:
        raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        diagnostics.append(f"canonical asset is not valid UTF-8: {asset_id}: {exc}")
        return None
    return raw


def _asset(
    registry: Registry,
    *,
    asset_id: str,
    path_value: str | None,
    status: str,
    category: str,
    origin: str,
    allowed_statuses: set[str],
    diagnostics: list[str],
) -> AssetMetadata | None:
    """Build AssetMetadata for a canonical asset path with lifecycle gating.

    Fails closed when the asset cannot be read as strict UTF-8 or when its
    lifecycle ``status`` is not usable for the given source ``category``.
    """
    raw = _read_utf8_bytes(
        registry, asset_id=asset_id, path_value=path_value, diagnostics=diagnostics
    )
    if raw is None:
        return None
    if status not in allowed_statuses:
        diagnostics.append(
            f"canonical asset status not usable for {category}: {asset_id} status={status!r}"
        )
        return None
    reference = Reference(category=category, origin=origin)
    return AssetMetadata(
        id=asset_id,
        path=path_value or "",
        status=status,
        bytes=len(raw),
        sha256=_sha256(raw),
        category=category,
        origin=origin,
        references=(reference,),
    )


def _dedupe_assets(assets: list[AssetMetadata]) -> tuple[AssetMetadata, ...]:
    """Merge assets by physical path: one entry per unique file, preserving all
    (category, origin) references. First-seen entry is the primary reference."""
    by_path: dict[str, AssetMetadata] = {}
    for asset in assets:
        existing = by_path.get(asset.path)
        if existing is None:
            by_path[asset.path] = asset
            continue
        merged_refs: list[Reference] = []
        seen: set[tuple[str, str]] = set()
        for ref in list(existing.references) + list(asset.references):
            key = (ref.category, ref.origin)
            if key not in seen:
                seen.add(key)
                merged_refs.append(ref)
        by_path[asset.path] = AssetMetadata(
            id=existing.id,
            path=existing.path,
            status=existing.status,
            bytes=existing.bytes,
            sha256=existing.sha256,
            category=existing.category,
            origin=existing.origin,
            references=tuple(merged_refs),
        )
    return tuple(by_path[path] for path in sorted(by_path))


def resolve_agent_context(
    registry: Registry,
    *,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool = False,
    selected_conditional_skill_ids: list[str] | None = None,
) -> AgentContext:
    """Resolve a deterministic, fail-closed Agent Context over canonical facts.

    ``selected_conditional_skill_ids`` (AT-06) selects eligible conditional
    Skills whose full bodies become effective for the current phase; the frozen
    phase plan decides which route Skills are effective vs deferred.
    """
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

    # AT-06: phase-aware Skill plan. Deferred route Skills are metadata-only and
    # never read as assets; the plan fails closed on unknown/invalid selection.
    skill_plan = resolve_phase_skill_plan(
        registry,
        route_id=route_id,
        phase=phase,
        selected_conditional_skill_ids=selected_conditional_skill_ids,
    )
    if skill_plan.blocked:
        diagnostics.extend(skill_plan.diagnostics)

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
    else:
        diagnostics.append("authority.root_contract is missing or empty")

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

    root_contract_metadata: SourceMetadata | None = None
    registry_metadata: SourceMetadata | None = None

    # Registry source metadata (I1): always present, stable path/bytes/sha256.
    registry_asset = _asset(
        registry,
        asset_id="registry",
        path_value=REGISTRY_PATH,
        status="n/a",
        category=CATEGORY_REGISTRY,
        origin="registry",
        allowed_statuses=ROOT_STATUSES,
        diagnostics=diagnostics,
    )
    if registry_asset is not None:
        assets.append(registry_asset)
        registry_metadata = SourceMetadata(
            kind="registry",
            path=registry_asset.path,
            bytes=registry_asset.bytes,
            sha256=registry_asset.sha256,
            status=registry_asset.status,
        )
    else:
        diagnostics.append("registry source metadata could not be resolved")

    # Root contract asset (I1: explicit, stable hash position).
    if root_contract_path:
        root_asset = _asset(
            registry,
            asset_id="root_contract",
            path_value=root_contract_path,
            status="n/a",
            category=CATEGORY_ROOT,
            origin="root",
            allowed_statuses=ROOT_STATUSES,
            diagnostics=diagnostics,
        )
        if root_asset is not None:
            assets.append(root_asset)
            root_contract_metadata = SourceMetadata(
                kind="root",
                path=root_asset.path,
                bytes=root_asset.bytes,
                sha256=root_asset.sha256,
                status=root_asset.status,
            )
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
                allowed_statuses=EXECUTABLE_RULE_STATUSES,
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
                allowed_statuses=EXECUTABLE_RULE_STATUSES,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)
        for skill_id in skill_plan.route_declared_skill_ids:
            route_required_skills.append(skill_id)
            entry = skills.get(skill_id)
            if entry is None:
                diagnostics.append(f"route references unknown Skill: {route_id}.{skill_id}")
                continue
            # AT-06: only current-phase required Skills are read as assets;
            # deferred route Skills are validated for existence but not loaded.
            if skill_id not in skill_plan.phase_required_skill_ids:
                continue
            asset = _asset(
                registry,
                asset_id=skill_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_SKILL,
                origin=route_id,
                allowed_statuses=EXECUTABLE_SKILL_STATUSES,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)
        selected_set = set(skill_plan.selected_conditional_skill_ids)
        for item in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            # I2: conditional Skill enters the asset closure with full validation.
            if not isinstance(item, dict):
                continue
            skill_id = item.get("id")
            when = item.get("when", "")
            if not isinstance(skill_id, str) or not skill_id:
                continue
            conditional_skills.append({"id": skill_id, "when": str(when)})
            entry = skills.get(skill_id)
            if entry is None:
                diagnostics.append(f"route references unknown conditional Skill: {route_id}.{skill_id}")
                continue
            # AT-06: only explicitly selected conditional Skills are read as assets.
            if skill_id not in selected_set:
                continue
            asset = _asset(
                registry,
                asset_id=skill_id,
                path_value=entry.get("path"),
                status=entry.get("status", ""),
                category=CATEGORY_SKILL,
                origin=route_id,
                allowed_statuses=EXECUTABLE_SKILL_STATUSES,
                diagnostics=diagnostics,
            )
            if asset is not None:
                assets.append(asset)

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
            allowed_statuses=EXECUTABLE_RULE_STATUSES,
            diagnostics=diagnostics,
        )
        if asset is not None:
            assets.append(asset)

    # Scoped Rules split by enforcement (active vs shadow preview), with
    # lifecycle gating (I3): active scope Rules must be executable; shadow
    # scope Rules may preview frozen non-effective statuses but never retired.
    for scope in registry.scopes():
        scope_id = scope.get("id")
        if not isinstance(scope_id, str) or not scope_id:
            continue
        if scope_id not in scope_resolution.matched_scope_ids:
            continue
        enforcement = scope.get("enforcement", "shadow")
        allowed = SCOPE_EXECUTABLE_RULE_STATUSES if enforcement == "active" else SHADOW_PREVIEW_STATUSES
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
                allowed_statuses=allowed,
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
        root_contract_metadata=root_contract_metadata,
        registry=registry_metadata,
        route_required_rules=tuple(sorted(set(route_required_rules))),
        conditional_rules=tuple(sorted(conditional_rules, key=lambda item: (item["id"], item["when"]))),
        cross_cutting_rules=tuple(sorted(cross_cutting_rules, key=lambda item: (item["id"], item["applies_when"]))),
        active_scoped_rules=tuple(sorted(set(active_scoped_rules))),
        shadow_scoped_rules=tuple(sorted(set(shadow_scoped_rules))),
        # AT-06 (A1): legacy audit field MUST equal route_declared_skills exactly
        # (same value AND order). Bind directly to the shared plan; never sort or
        # dedupe, so the audit field cannot drift from route_declared_skills.
        route_required_skills=skill_plan.route_declared_skill_ids,
        conditional_skills=tuple(sorted(conditional_skills, key=lambda item: (item["id"], item["when"]))),
        route_declared_skills=skill_plan.route_declared_skill_ids,
        phase_required_skills=skill_plan.phase_required_skill_ids,
        deferred_route_skills=skill_plan.deferred_route_skill_ids,
        eligible_conditional_skills=tuple(
            {"id": skill_id, "when": when} for skill_id, when in skill_plan.eligible_conditional_skills
        ),
        ineligible_conditional_skills=tuple(
            {"id": skill_id, "when": when} for skill_id, when in skill_plan.ineligible_conditional_skills
        ),
        selected_conditional_skill_ids=skill_plan.selected_conditional_skill_ids,
        default_full_body_count=skill_plan.default_full_body_count,
        effective_full_body_count=skill_plan.effective_full_body_count,
        semantic_sources=tuple(semantic_sources),
        machine_sources=tuple(machine_sources),
        validation_profile=validation_profile,
        stop_conditions=tuple(stop_conditions),
        assets=_dedupe_assets(assets),
        matched_scope_ids=scope_resolution.matched_scope_ids,
        assembled_scope_rule_ids=scope_resolution.assembled_rule_ids,
    )
