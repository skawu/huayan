"""Tool-neutral, read-only, deterministic Context -> Adapter Projection (AT-04B1).

Builds a stable Projection Packet on top of the Agent Context (AT-04A): it turns
"which assets are required, which are conditional candidates, which are only
shadow previews" into a dry-run-only payload with unique byte/char/hash metrics.

This layer:
- MUST call ``resolve_agent_context()`` and never re-implement Route, Scope,
  path, status, Hash or asset-closure resolution;
- never emits tool-private syntax, never writes tool-private directories,
  never enables any Adapter (that is AT-04B2);
- fails closed on unknown/non-applicable conditional selection, shadow bypass
  via the conditional selector, stale Hash (Context Hash != re-read Hash),
  blocked Context, missing/non-UTF-8/non-executable assets.

Projection semantics (frozen contract, Issue #1292):
- default payload = root contract + route required Rules + active scoped Rules
  + always (``applies_when == "all tasks"``) cross-cutting Rules + route
  required Skills + explicitly selected conditional Rule/Skill/cross-cutting;
- unselected conditional Rules/Skills and non-always cross-cutting Rules are
  conditional candidates (metadata only, no content);
- shadow Rules are preview metadata only; their bytes never enter default
  payload; a shadow ID cannot be selected via the conditional selector;
- physical dedupe by canonical path: content once, bytes once, all references
  kept, first-seen order preserved (deterministic);
- ``emit_content()`` returns the frozen concatenation; JSON default carries no
  content, only metadata and the overall payload hash.
"""
from __future__ import annotations

import hashlib
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .runtime_gate import GateReceipt, require_gate_receipt

from .context import (
    AgentContext,
    AssetMetadata,
    CATEGORY_ACTIVE_SCOPE,
    CATEGORY_CROSS_CUTTING,
    CATEGORY_ROOT,
    CATEGORY_ROUTE_RULE,
    CATEGORY_SKILL,
    Reference,
    SourceMetadata,
    resolve_agent_context,
)
from .registry import Registry
from .repository import read_text, resolve_repo_path


# AT-06 (schema v2): Projection becomes phase-aware. Only current-phase required
# Skills plus explicitly selected conditional Skills are injected as payload
# content; deferred route Skills are metadata-only (never read). Legacy
# ``route_required_skills`` payload group is replaced by the phase-effective set.
PROJECTION_SCHEMA_VERSION = 2

#: payload asset kinds (frozen contract).
KIND_ROOT = "root"
KIND_RULE = "rule"
KIND_SKILL = "skill"

#: conditional candidate source namespaces (typed selection, Issue #1292 I1).
SOURCE_RULE = "rule"            # conditional_rules entries
SOURCE_SKILL = "skill"          # conditional_skills entries
SOURCE_CROSS_CUTTING = "cross_cutting"  # non-always cross-cutting Rules

#: frozen concatenation groups (Section 7 of Issue #1292).
GROUP_ROOT = 1
GROUP_ROUTE_RULES = 2
GROUP_ACTIVE_SCOPED = 3
GROUP_ALWAYS_CROSS_CUTTING = 4
GROUP_SELECTED_CONDITIONAL_RULES = 5
GROUP_ROUTE_SKILLS = 6
GROUP_SELECTED_CONDITIONAL_SKILLS = 7


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _asset_by_id(context: AgentContext, asset_id: str) -> AssetMetadata | None:
    for asset in context.assets:
        if asset.id == asset_id:
            return asset
    return None


@dataclass(frozen=True)
class PayloadAsset:
    """One unique physical asset entering the default required payload."""

    id: str
    kind: str
    path: str
    status: str
    bytes: int
    sha256: str
    references: tuple[Reference, ...]
    content_order: int

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "kind": self.kind,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "references": [ref.as_dict() for ref in self.references],
            "content_order": self.content_order,
        }


@dataclass(frozen=True)
class ConditionalCandidate:
    """A not-yet-selected conditional Rule/Skill or non-always cross-cutting Rule.

    Metadata only: content never enters the default payload or payload bytes.
    """

    id: str
    kind: str
    source_kind: str
    condition: str
    path: str
    status: str
    bytes: int
    sha256: str
    references: tuple[Reference, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "kind": self.kind,
            "source_kind": self.source_kind,
            "condition": self.condition,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "references": [ref.as_dict() for ref in self.references],
        }


@dataclass(frozen=True)
class SelectedConditional:
    """An explicitly selected conditional Rule/Skill/cross-cutting asset.

    Its content enters the payload (deduped by physical path). ``condition`` is
    the candidate's when/applies_when text. ``source_kind`` records the typed
    namespace from which it was selected (rule/skill/cross_cutting).
    """

    id: str
    kind: str
    source_kind: str
    condition: str
    path: str
    status: str
    bytes: int
    sha256: str
    references: tuple[Reference, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "kind": self.kind,
            "source_kind": self.source_kind,
            "condition": self.condition,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "references": [ref.as_dict() for ref in self.references],
        }


@dataclass(frozen=True)
class ShadowPreview:
    """Shadow scope Rule preview metadata (include_shadow=true only)."""

    id: str
    path: str
    status: str
    bytes: int
    sha256: str
    references: tuple[Reference, ...]

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "path": self.path,
            "status": self.status,
            "bytes": self.bytes,
            "sha256": self.sha256,
            "references": [ref.as_dict() for ref in self.references],
        }


@dataclass(frozen=True)
class AgentProjection:
    """Deterministic, fail-closed Projection Packet over an Agent Context.

    ``blocked`` mirrors the source Context and adds projection-local fail-closed
    conditions (invalid selection, shadow bypass, stale Hash). A blocked
    projection never carries payload content or a payload hash as if valid.
    """

    projection_schema_version: int = PROJECTION_SCHEMA_VERSION
    context_schema_version: int = 0
    registry_metadata: SourceMetadata | None = None
    root_contract_metadata: SourceMetadata | None = None
    input: dict[str, Any] | None = None
    blocked: bool = False
    diagnostics: tuple[str, ...] = ()
    required_payload_assets: tuple[PayloadAsset, ...] = ()
    required_payload_text_hash: str = ""
    required_payload_unique_bytes: int = 0
    required_payload_unicode_chars: int = 0
    conditional_candidates: tuple[ConditionalCandidate, ...] = ()
    selected_conditionals: tuple[SelectedConditional, ...] = ()
    shadow_previews: tuple[ShadowPreview, ...] = ()
    route: str = ""
    phase: str = ""
    # AT-06 phase-aware Skill metadata (mirrors the Context v3 plan).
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
    source_context_hash: str = ""
    _content: tuple[bytes, ...] = ()  # deduped payload content, frozen order.

    def emit_content(self) -> str:
        """Return the frozen concatenated payload content (deterministic)."""
        if self.blocked:
            return ""
        return "".join(chunk.decode("utf-8") for chunk in self._content)

    def as_dict(self) -> dict[str, Any]:
        return {
            "projection_schema_version": self.projection_schema_version,
            "context_schema_version": self.context_schema_version,
            "registry_metadata": self.registry_metadata.as_dict()
            if self.registry_metadata is not None else None,
            "root_contract_metadata": self.root_contract_metadata.as_dict()
            if self.root_contract_metadata is not None else None,
            "input": self.input,
            "blocked": self.blocked,
            "diagnostics": list(self.diagnostics),
            "required_payload_assets": [a.as_dict() for a in self.required_payload_assets],
            "required_payload_text_hash": self.required_payload_text_hash,
            "required_payload_unique_bytes": self.required_payload_unique_bytes,
            "required_payload_unicode_chars": self.required_payload_unicode_chars,
            "conditional_candidates": [c.as_dict() for c in self.conditional_candidates],
            "selected_conditionals": [s.as_dict() for s in self.selected_conditionals],
            "shadow_previews": [s.as_dict() for s in self.shadow_previews],
            "route": self.route,
            "phase": self.phase,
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
            "source_context_hash": self.source_context_hash,
        }


def _input_dict(
    *,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool,
    selected_conditional_rule_ids: list[str],
    selected_conditional_skill_ids: list[str],
    selected_cross_cutting_rule_ids: list[str],
) -> dict[str, Any]:
    return {
        "route_id": route_id,
        "phase": phase,
        "changed_paths": list(changed_paths),
        "include_shadow": include_shadow,
        "selected_conditional_rule_ids": list(selected_conditional_rule_ids),
        "selected_conditional_skill_ids": list(selected_conditional_skill_ids),
        "selected_cross_cutting_rule_ids": list(selected_cross_cutting_rule_ids),
    }


def _read_payload_bytes(
    registry: Registry,
    context: AgentContext,
    *,
    asset_id: str,
    path_value: str,
    expected_sha256: str,
    diagnostics: list[str],
) -> bytes | None:
    """Re-read a payload asset and fail closed on stale Hash or non-UTF-8.

    The Context already validated path/status/UTF-8 at resolve time; here we
    re-read the physical file and require the re-read Hash to equal the Context
    Hash recorded in the Context (stale Hash protection).
    """
    try:
        resolved = resolve_repo_path(registry.root, path_value)
    except ValueError as exc:
        diagnostics.append(f"projection payload path escapes repository: {asset_id}: {exc}")
        return None
    if not resolved.is_file():
        diagnostics.append(f"projection payload asset missing or not a file: {asset_id}: {path_value}")
        return None
    try:
        raw = resolved.read_bytes()
    except OSError as exc:
        diagnostics.append(f"projection payload asset unreadable: {asset_id}: {exc}")
        return None
    try:
        raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        diagnostics.append(f"projection payload asset not valid UTF-8: {asset_id}: {exc}")
        return None
    actual = _sha256(raw)
    if actual != expected_sha256:
        diagnostics.append(
            f"stale Hash for payload asset: {asset_id} ({path_value}) "
            f"context={expected_sha256} re-read={actual}"
        )
        return None
    return raw


def _candidate_meta(
    context: AgentContext,
    *,
    asset_id: str,
    kind: str,
    source_kind: str,
    condition: str,
) -> ConditionalCandidate | None:
    asset = _asset_by_id(context, asset_id)
    if asset is None:
        return None
    return ConditionalCandidate(
        id=asset_id,
        kind=kind,
        source_kind=source_kind,
        condition=condition,
        path=asset.path,
        status=asset.status,
        bytes=asset.bytes,
        sha256=asset.sha256,
        references=asset.references,
    )


def _build_candidate_index(
    context: AgentContext,
) -> dict[tuple[str, str], ConditionalCandidate]:
    """Typed conditional candidate namespace keyed by ``(source_kind, id)``.

    Separates conditional Rules (SOURCE_RULE), conditional Skills
    (SOURCE_SKILL) and non-always cross-cutting Rules (SOURCE_CROSS_CUTTING).
    A selector consumes only the namespace it is typed for, so a Rule cannot be
    selected through --select-skill or --select-cross-cutting and a Skill cannot
    be selected through --select-rule. The same ``id`` present in more than one
    source is retained under each (source_kind, id) key (never silently dropped).
    """
    candidates: dict[tuple[str, str], ConditionalCandidate] = {}
    # conditional Rules -> SOURCE_RULE
    for item in context.conditional_rules:
        rid = item.get("id", "")
        cond = item.get("when", "")
        meta = _candidate_meta(
            context, asset_id=rid, kind=KIND_RULE,
            source_kind=SOURCE_RULE, condition=cond,
        )
        if meta is not None:
            candidates[(SOURCE_RULE, rid)] = meta
    # conditional Skills -> SOURCE_SKILL
    for item in context.conditional_skills:
        sid = item.get("id", "")
        cond = item.get("when", "")
        meta = _candidate_meta(
            context, asset_id=sid, kind=KIND_SKILL,
            source_kind=SOURCE_SKILL, condition=cond,
        )
        if meta is not None:
            candidates[(SOURCE_SKILL, sid)] = meta
    # non-always cross-cutting Rules -> SOURCE_CROSS_CUTTING
    for item in context.cross_cutting_rules:
        if item.get("applies_when") == "all tasks":
            continue
        cid = item.get("id", "")
        cond = item.get("applies_when", "")
        meta = _candidate_meta(
            context, asset_id=cid, kind=KIND_RULE,
            source_kind=SOURCE_CROSS_CUTTING, condition=cond,
        )
        if meta is not None:
            candidates[(SOURCE_CROSS_CUTTING, cid)] = meta
    return candidates


def _select_conditionals(
    candidates: dict[tuple[str, str], ConditionalCandidate],
    *,
    source_kind: str,
    ids: list[str],
    shadow_ids: set[str],
    diagnostics: list[str],
    kind_label: str,
) -> tuple[SelectedConditional, ...]:
    """Validate typed conditional selection (fail-closed) and select it.

    Only consumes candidates under ``source_kind``. An ``id`` that is a shadow
    scope Rule is denied explicitly (shadow bypass is not permitted regardless
    of candidate membership). Unknown/not-applicable ids fail closed.
    """
    selected: list[SelectedConditional] = []
    for raw in ids or []:
        if not isinstance(raw, str) or not raw:
            diagnostics.append(f"invalid {kind_label} selection id: {raw!r}")
            continue
        if raw in shadow_ids:
            diagnostics.append(
                f"selected {kind_label} is a shadow scope Rule and cannot be "
                f"selected via the conditional selector: {raw}"
            )
            continue
        cand = candidates.get((source_kind, raw))
        if cand is None:
            diagnostics.append(
                f"selected {kind_label} not a current {source_kind} "
                f"conditional candidate: {raw}"
            )
            continue
        selected.append(
            SelectedConditional(
                id=cand.id,
                kind=cand.kind,
                source_kind=cand.source_kind,
                condition=cand.condition,
                path=cand.path,
                status=cand.status,
                bytes=cand.bytes,
                sha256=cand.sha256,
                references=cand.references,
            )
        )
    return tuple(selected)


def resolve_agent_projection(
    registry: Registry,
    *,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool = False,
    selected_conditional_rule_ids: list[str] | None = None,
    selected_conditional_skill_ids: list[str] | None = None,
    selected_cross_cutting_rule_ids: list[str] | None = None,
    gate_receipt: GateReceipt | None = None,
    require_gate: bool = False,
) -> AgentProjection:
    """Resolve a deterministic, fail-closed Agent Projection over canonical facts.

    Always resolves the Agent Context first (AT-04A) and builds the projection
    from it, without re-implementing Route/Scope/path/status/Hash/asset-closure
    logic.

    F4 (Runtime Action Gate): mutation / progression callers MUST pass
    ``require_gate=True`` together with a valid ALLOW ``gate_receipt`` obtained
    from ``check_runtime_action_gate``; a missing or BLOCKed receipt fails closed
    (``RuntimeGateBlocked``). Pure read-only queries keep ``require_gate=False``
    (default) so the projection layer stays backward compatible; in that case
    ``gate_receipt`` is ignored.
    """
    if require_gate:
        require_gate_receipt(gate_receipt, context="resolve_agent_projection")
    sel_rules = list(selected_conditional_rule_ids or [])
    sel_skills = list(selected_conditional_skill_ids or [])
    sel_cross = list(selected_cross_cutting_rule_ids or [])

    inp = _input_dict(
        route_id=route_id,
        phase=phase,
        changed_paths=list(changed_paths),
        include_shadow=include_shadow,
        selected_conditional_rule_ids=sel_rules,
        selected_conditional_skill_ids=sel_skills,
        selected_cross_cutting_rule_ids=sel_cross,
    )

    context = resolve_agent_context(
        registry,
        route_id=route_id,
        phase=phase,
        changed_paths=changed_paths,
        include_shadow=include_shadow,
        selected_conditional_skill_ids=sel_skills,
    )

    diagnostics: list[str] = list(context.diagnostics)

    # source context hash (deterministic over the resolved Context).
    source_context_hash = _sha256(
        _context_hash_source(context).encode("utf-8")
    )

    projection = AgentProjection(
        context_schema_version=context.context_schema_version,
        registry_metadata=context.registry,
        root_contract_metadata=context.root_contract_metadata,
        input=inp,
        blocked=context.blocked,
        diagnostics=tuple(sorted(set(diagnostics))),
        route=context.route_id,
        phase=context.phase,
        route_declared_skills=context.route_declared_skills,
        phase_required_skills=context.phase_required_skills,
        deferred_route_skills=context.deferred_route_skills,
        eligible_conditional_skills=context.eligible_conditional_skills,
        ineligible_conditional_skills=context.ineligible_conditional_skills,
        selected_conditional_skill_ids=context.selected_conditional_skill_ids,
        default_full_body_count=context.default_full_body_count,
        effective_full_body_count=context.effective_full_body_count,
        semantic_sources=context.semantic_sources,
        machine_sources=context.machine_sources,
        validation_profile=context.validation_profile,
        stop_conditions=context.stop_conditions,
        source_context_hash=source_context_hash,
    )

    if context.blocked:
        # Blocked Context: propagate block; no payload content/hash.
        return projection

    candidates = _build_candidate_index(context)

    # fail-closed selection validation.
    # Shadow scope Rule ids: selecting any of them via a conditional selector is
    # an explicit shadow bypass and must fail closed (Issue #1292 I2).
    # R1: the deny set must be independent of the include_shadow display switch.
    # A default (include_shadow=false) Context does not surface shadow Rules, so
    # resolve a guard Context with include_shadow=True purely for the deny set.
    # It affects only deny/blocked determination and never changes the primary
    # projection's shadow_previews or payload.
    if include_shadow:
        shadow_ids = set(context.shadow_scoped_rules)
    else:
        guard_context = resolve_agent_context(
            registry, route_id=route_id, phase=phase,
            changed_paths=changed_paths, include_shadow=True,
        )
        shadow_ids = set(guard_context.shadow_scoped_rules)

    selected_conditionals: list[SelectedConditional] = []
    selected_conditionals.extend(
        _select_conditionals(
            candidates, source_kind=SOURCE_RULE, ids=sel_rules,
            shadow_ids=shadow_ids, diagnostics=diagnostics,
            kind_label="conditional rule",
        )
    )
    selected_conditionals.extend(
        _select_conditionals(
            candidates, source_kind=SOURCE_SKILL, ids=sel_skills,
            shadow_ids=shadow_ids, diagnostics=diagnostics,
            kind_label="conditional skill",
        )
    )
    selected_conditionals.extend(
        _select_conditionals(
            candidates, source_kind=SOURCE_CROSS_CUTTING, ids=sel_cross,
            shadow_ids=shadow_ids, diagnostics=diagnostics,
            kind_label="cross-cutting",
        )
    )

    # always cross-cutting Rule ids (auto payload, ID stable order).
    always_cross = sorted(
        item.get("id", "") for item in context.cross_cutting_rules
        if item.get("applies_when") == "all tasks"
    )

    # Frozen ordered payload groups: (group, kind, [ids in stable order]).
    ordered_groups: list[tuple[int, str, list[str]]] = [
        (GROUP_ROOT, KIND_ROOT, ["root_contract"]),
        (GROUP_ROUTE_RULES, KIND_RULE, list(context.route_required_rules)),
        (GROUP_ACTIVE_SCOPED, KIND_RULE, list(context.active_scoped_rules)),
        (GROUP_ALWAYS_CROSS_CUTTING, KIND_RULE, always_cross),
        (GROUP_SELECTED_CONDITIONAL_RULES, KIND_RULE,
         sorted(s.id for s in selected_conditionals if s.kind == KIND_RULE)),
        # AT-06: only phase-effective required Skills enter the default payload;
        # deferred route Skills are metadata-only (see projection metadata).
        (GROUP_ROUTE_SKILLS, KIND_SKILL, list(context.phase_required_skills)),
        (GROUP_SELECTED_CONDITIONAL_SKILLS, KIND_SKILL,
         sorted(s.id for s in selected_conditionals if s.kind == KIND_SKILL)),
    ]

    # Dedupe by physical path, keep first-seen group order, merge references.
    payload_by_path: dict[str, PayloadAsset] = {}
    payload_order: list[str] = []
    payload_content: list[bytes] = []
    payload_assets: list[PayloadAsset] = []

    for group, kind, ids in ordered_groups:
        for asset_id in ids:
            if not asset_id:
                continue
            asset = _asset_by_id(context, asset_id)
            if asset is None:
                diagnostics.append(f"projection payload references missing Context asset: {asset_id}")
                continue
            if asset.path in payload_by_path:
                existing = payload_by_path[asset.path]
                merged_refs: list[Reference] = []
                seen: set[tuple[str, str]] = set()
                for ref in list(existing.references) + list(asset.references):
                    key = (ref.category, ref.origin)
                    if key not in seen:
                        seen.add(key)
                        merged_refs.append(ref)
                payload_by_path[asset.path] = PayloadAsset(
                    id=existing.id,
                    kind=existing.kind,
                    path=existing.path,
                    status=existing.status,
                    bytes=existing.bytes,
                    sha256=existing.sha256,
                    references=tuple(merged_refs),
                    content_order=existing.content_order,
                )
                continue
            raw = _read_payload_bytes(
                registry,
                context,
                asset_id=asset_id,
                path_value=asset.path,
                expected_sha256=asset.sha256,
                diagnostics=diagnostics,
            )
            if raw is None:
                continue
            payload_by_path[asset.path] = PayloadAsset(
                id=asset_id,
                kind=kind,
                path=asset.path,
                status=asset.status,
                bytes=asset.bytes,
                sha256=asset.sha256,
                references=asset.references,
                content_order=group,
            )
            payload_order.append(asset.path)
            payload_content.append(raw)

    # Rebuild assets in first-seen order.
    payload_assets = [payload_by_path[path] for path in payload_order]

    blocked = context.blocked or bool(diagnostics)
    if blocked:
        return AgentProjection(
            projection_schema_version=PROJECTION_SCHEMA_VERSION,
            context_schema_version=context.context_schema_version,
            registry_metadata=context.registry,
            root_contract_metadata=context.root_contract_metadata,
            input=inp,
            blocked=True,
            diagnostics=tuple(sorted(set(diagnostics))),
            route=context.route_id,
            phase=context.phase,
            route_declared_skills=context.route_declared_skills,
            phase_required_skills=context.phase_required_skills,
            deferred_route_skills=context.deferred_route_skills,
            eligible_conditional_skills=context.eligible_conditional_skills,
            ineligible_conditional_skills=context.ineligible_conditional_skills,
            selected_conditional_skill_ids=context.selected_conditional_skill_ids,
            default_full_body_count=context.default_full_body_count,
            effective_full_body_count=context.effective_full_body_count,
            semantic_sources=context.semantic_sources,
            machine_sources=context.machine_sources,
            validation_profile=context.validation_profile,
            stop_conditions=context.stop_conditions,
            source_context_hash=source_context_hash,
        )

    content_bytes = b"".join(payload_content)
    unique_bytes = sum(asset.bytes for asset in payload_assets)
    unicode_chars = sum(len(chunk.decode("utf-8")) for chunk in payload_content)

    # unselected conditional candidates (all typed candidates minus selected
    # (source_kind, id) entries). Deterministic order by (source_kind, id).
    selected_keys = {(s.source_kind, s.id) for s in selected_conditionals}
    unselected_candidates = tuple(
        cand for cand in sorted(candidates.values(), key=lambda c: (c.source_kind, c.id))
        if (cand.source_kind, cand.id) not in selected_keys
    )
    shadow_previews = _build_shadow_previews(context)

    return AgentProjection(
        projection_schema_version=PROJECTION_SCHEMA_VERSION,
        context_schema_version=context.context_schema_version,
        registry_metadata=context.registry,
        root_contract_metadata=context.root_contract_metadata,
        input=inp,
        blocked=False,
        diagnostics=(),
        required_payload_assets=tuple(payload_assets),
        required_payload_text_hash=_sha256(content_bytes),
        required_payload_unique_bytes=unique_bytes,
        required_payload_unicode_chars=unicode_chars,
        conditional_candidates=unselected_candidates,
        selected_conditionals=tuple(selected_conditionals),
        shadow_previews=shadow_previews,
        route=context.route_id,
        phase=context.phase,
        route_declared_skills=context.route_declared_skills,
        phase_required_skills=context.phase_required_skills,
        deferred_route_skills=context.deferred_route_skills,
        eligible_conditional_skills=context.eligible_conditional_skills,
        ineligible_conditional_skills=context.ineligible_conditional_skills,
        selected_conditional_skill_ids=context.selected_conditional_skill_ids,
        default_full_body_count=context.default_full_body_count,
        effective_full_body_count=context.effective_full_body_count,
        semantic_sources=context.semantic_sources,
        machine_sources=context.machine_sources,
        validation_profile=context.validation_profile,
        stop_conditions=context.stop_conditions,
        source_context_hash=source_context_hash,
        _content=tuple(payload_content),
    )


def _context_hash_source(context: AgentContext) -> str:
    """Deterministic canonical text over the Context for the source hash."""
    import json

    root = ""
    registry = ""
    if context.root_contract_metadata is not None:
        root = context.root_contract_metadata.sha256
    if context.registry is not None:
        registry = context.registry.sha256
    payload = {
        "route_id": context.route_id,
        "phase": context.phase,
        "changed_paths": list(context.changed_paths),
        "include_shadow": context.include_shadow,
        "root_contract_sha256": root,
        "registry_sha256": registry,
        "route_required_rules": list(context.route_required_rules),
        "active_scoped_rules": list(context.active_scoped_rules),
        "cross_cutting_rules": list(context.cross_cutting_rules),
        "route_required_skills": list(context.route_required_skills),
        "phase_required_skills": list(context.phase_required_skills),
        "deferred_route_skills": list(context.deferred_route_skills),
        "selected_conditional_skill_ids": list(context.selected_conditional_skill_ids),
        "conditional_rules": list(context.conditional_rules),
        "conditional_skills": list(context.conditional_skills),
        "assets": sorted((a.path, a.sha256) for a in context.assets),
    }
    return json.dumps(payload, ensure_ascii=False, sort_keys=True)


def _build_shadow_previews(context: AgentContext) -> tuple[ShadowPreview, ...]:
    """Shadow scope Rule preview metadata (include_shadow=true only)."""
    previews: list[ShadowPreview] = []
    seen: set[str] = set()
    for rule_id in context.shadow_scoped_rules:
        if rule_id in seen:
            continue
        seen.add(rule_id)
        asset = _asset_by_id(context, rule_id)
        if asset is None:
            continue
        previews.append(
            ShadowPreview(
                id=rule_id,
                path=asset.path,
                status=asset.status,
                bytes=asset.bytes,
                sha256=asset.sha256,
                references=asset.references,
            )
        )
    return tuple(previews)
