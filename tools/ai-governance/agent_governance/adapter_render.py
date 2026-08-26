"""Tool-neutral, read-only, deterministic Projection -> Adapter renderer (AT-04B2).

Renders a frozen ``AgentProjection`` payload into an explicitly-managed OpenCode
adapter target via a template registered in the ``projection_adapters`` region
of ``.agents/adapters/manifest.json``.

Contract (Issue #1294, NEEDS-REWORK B1-B6):

- **Global adapter ownership (B1)** — ``adapters`` + ``projection_adapters`` are
  one global namespace: id, target and managed_marker are globally unique; the
  pilot allows exactly one ``opencode`` projection adapter; templates must sit
  strictly under ``.agents/adapters/``; ``allow_unmanaged_overwrite`` may only
  be ``false`` (any other value fails closed).
- **Precise marker ownership (B2)** — markers are owned globally; the own marker
  must appear on its frozen template header line (not anywhere in the text);
  foreign owners are resolved before the own owner; own-marker+foreign-marker is
  always ``blocked``; ``classify_target()`` truthfully returns ``foreign-marker``.
- **Arbitrary Markdown payload boundary (B3)** — the template must render the
  payload as its final raw-byte section with no closing delimiter; any triple/
  quadruple backtick, HTML comment, marker-like or placeholder-like payload text
  cannot break the header/receipt boundaries; the embedded payload is the trailing
  byte slice starting at ``payload_offset``.
- **Three-way integrity (B4)** — before rendering, the renderer must prove
  ``sha256(emit_content()) == required_payload_text_hash`` and
  ``len(emit_content().encode()) == required_payload_unique_bytes``; a mismatch
  is ``blocked``. Checkers must compare the actual embedded trailing slice
  against the receipt and the Projection metadata.
- **Write field semantics (B5)** — ``required_tool_root=true`` with a missing
  tool root is ``blocked`` and creates nothing; ``allow_unmanaged_overwrite``
  is rejected; ``--write`` on a current target reports ``CURRENT``, not
  ``WRITTEN``.

The renderer never performs Git, never writes tool-private directories beyond
the manifest-fixed target during an explicit ``--write``, never enables any
Adapter by default (activation is explicit), and never copies Huayan product
facts, root contract, Rule/Skill body or task flows into the template: the
payload text comes only from ``AgentProjection.emit_content()``.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Any

from .projection import resolve_agent_projection
from .registry import Registry
from .repository import read_text, resolve_repo_path
from .runtime_gate import (
    ActionRequest,
    GateReceipt,
    WorkStateResolver,
    require_gate_receipt,
    resolve_runtime_gate,
)


ADAPTER_SCHEMA_VERSION = 1
RENDERED_SCHEMA_VERSION = 1

PLACEHOLDER_MARKER = "{{MANAGED_MARKER}}"
PLACEHOLDER_RECEIPT = "{{RECEIPT_JSON}}"
PLACEHOLDER_PAYLOAD = "{{PROJECTION_PAYLOAD}}"
ALL_PLACEHOLDERS = (PLACEHOLDER_MARKER, PLACEHOLDER_RECEIPT, PLACEHOLDER_PAYLOAD)

APPROVED_RENDERERS = {"opencode-agent-v1"}
APPROVED_ACTIVATIONS = {"explicit"}
APPROVED_TOOL_ROOTS = {"opencode": ".opencode"}

ADAPTERS_KEY = "adapters"
PROJECTION_ADAPTERS_KEY = "projection_adapters"

MANAGED_MARKER_PREFIX = "HUAYAN-MANAGED:"

_PLACEHOLDER_RE = re.compile(r"\{\{[^}]*\}\}")


class AdapterError(ValueError):
    """Raised on invalid adapter manifest or render input."""


@dataclass(frozen=True)
class ProjectionAdapter:
    """One registered projection adapter entry."""

    id: str
    tool: str
    activation: str
    template: str
    target: str
    renderer: str
    managed_marker: str
    required_tool_root: bool
    allow_unmanaged_overwrite: bool


@dataclass(frozen=True)
class OwnerRecord:
    """One adapter owner (static ``adapters`` or ``projection_adapters``)."""

    adapter_id: str
    tool: str
    target: str
    marker: str
    region: str


@dataclass(frozen=True)
class GlobalAdapterOwnership:
    """Global ownership registry across both manifest regions."""

    all_by_id: dict[str, OwnerRecord]
    projection_ids: frozenset[str]

    def foreign_markers(self, exclude_id: str) -> list[str]:
        return [
            rec.marker for rec in self.all_by_id.values()
            if rec.adapter_id != exclude_id
        ]

    def marker_owner(self, marker: str) -> str | None:
        for rec in self.all_by_id.values():
            if rec.marker == marker:
                return rec.adapter_id
        return None


@dataclass(frozen=True)
class AdapterRenderResult:
    adapter_schema_version: int = ADAPTER_SCHEMA_VERSION
    adapter_id: str = ""
    tool: str = ""
    activation: str = ""
    managed_marker: str = ""
    required_tool_root: bool = False
    allow_unmanaged_overwrite: bool = False
    template_path: str = ""
    template_sha256: str = ""
    target_path: str = ""
    blocked: bool = False
    diagnostics: tuple[str, ...] = ()
    route: str = ""
    phase: str = ""
    changed_paths: tuple[str, ...] = ()
    source_context_hash: str = ""
    projection_payload_hash: str = ""
    projection_payload_unique_bytes: int = 0
    payload_offset: int = 0
    rendered_sha256: str = ""
    rendered_bytes: int = 0
    receipt: dict[str, Any] | None = None
    runtime_gate_receipt: dict[str, Any] | None = None
    _rendered_text: str = ""

    def rendered_text(self) -> str:
        """The rendered target text. In-memory only; never enters default JSON."""
        return self._rendered_text

    def as_dict(self) -> dict[str, Any]:
        return {
            "adapter_schema_version": self.adapter_schema_version,
            "adapter_id": self.adapter_id,
            "tool": self.tool,
            "activation": self.activation,
            "managed_marker": self.managed_marker,
            "required_tool_root": self.required_tool_root,
            "allow_unmanaged_overwrite": self.allow_unmanaged_overwrite,
            "template_path": self.template_path,
            "template_sha256": self.template_sha256,
            "target_path": self.target_path,
            "blocked": self.blocked,
            "diagnostics": list(self.diagnostics),
            "route": self.route,
            "phase": self.phase,
            "changed_paths": list(self.changed_paths),
            "source_context_hash": self.source_context_hash,
            "projection_payload_hash": self.projection_payload_hash,
            "projection_payload_unique_bytes": self.projection_payload_unique_bytes,
            "payload_offset": self.payload_offset,
            "rendered_sha256": self.rendered_sha256,
            "rendered_bytes": self.rendered_bytes,
            "receipt": self.receipt,
            "runtime_gate_receipt": self.runtime_gate_receipt,
        }


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _require_text(entry: dict[str, Any], key: str, where: str) -> str:
    value = entry.get(key)
    if not isinstance(value, str) or not value.strip():
        raise AdapterError(f"{where}.{key} must be non-empty text")
    return value.strip()


def _require_bool(entry: dict[str, Any], key: str, where: str) -> bool:
    value = entry.get(key)
    if not isinstance(value, bool):
        raise AdapterError(f"{where}.{key} must be boolean")
    return value


def _valid_relative(value: str, label: str) -> None:
    path = Path(value)
    if path.is_absolute() or ".." in path.parts or "\\" in path.parts:
        raise AdapterError(f"{label} must be a repository-relative POSIX path: {value!r}")


def _is_within(path: Path, parent: Path) -> bool:
    try:
        path.relative_to(parent)
    except ValueError:
        return False
    return True


def load_global_ownership(manifest_path: Path) -> GlobalAdapterOwnership:
    """Parse both manifest regions and build a global adapter ownership registry.

    Fail-closed on:
      - schema/canonical violations;
      - id / target / managed_marker collisions across the two regions;
      - a second ``opencode`` projection adapter (pilot allows exactly one);
      - ``allow_unmanaged_overwrite`` other than ``false``;
      - projection templates not strictly under ``.agents/adapters/``;
      - projection targets not under the approved tool root.
    """
    try:
        data = json.loads(read_text(manifest_path))
    except FileNotFoundError as exc:
        raise AdapterError(f"adapter manifest missing: {manifest_path}") from exc
    except json.JSONDecodeError as exc:
        raise AdapterError(
            f"adapter manifest JSON invalid: {manifest_path}:{exc.lineno}:{exc.colno}: {exc.msg}"
        ) from exc
    if not isinstance(data, dict):
        raise AdapterError("adapter manifest root must be an object")
    if data.get("schema_version") != 1:
        raise AdapterError("adapter manifest schema_version must be 1")
    if data.get("canonical") is not False:
        raise AdapterError("adapter manifest must declare canonical=false")

    root = manifest_path.resolve().parents[2]
    all_by_id: dict[str, OwnerRecord] = {}
    projection_ids: set[str] = set()

    def check_global_uniqueness(value: str, kind: str, owner_id: str, seen: dict[str, str]) -> None:
        if value in seen:
            raise AdapterError(
                f"global {kind} collision: {value!r} owned by {seen[value]!r} and {owner_id!r}"
            )
        seen[value] = owner_id

    id_seen: dict[str, str] = {}
    target_seen: dict[str, str] = {}
    marker_seen: dict[str, str] = {}

    # ---- static ``adapters`` region (must keep parity with sync_agent_assets) ----
    static_raw = data.get(ADAPTERS_KEY)
    if static_raw is not None:
        if not isinstance(static_raw, list):
            raise AdapterError(f"{ADAPTERS_KEY} must be a list")
        for index, raw in enumerate(static_raw):
            where = f"{ADAPTERS_KEY}[{index}]"
            if not isinstance(raw, dict):
                raise AdapterError(f"{where} must be an object")
            item_id = _require_text(raw, "id", where)
            tool = _require_text(raw, "tool", where)
            source = _require_text(raw, "source", where)
            target = _require_text(raw, "target", where)
            marker = _require_text(raw, "managed_marker", where)
            if raw.get("canonical") is not False:
                raise AdapterError(f"{where}.canonical must be false")
            if not marker.startswith(MANAGED_MARKER_PREFIX):
                raise AdapterError(f"{where}.managed_marker must start with '{MANAGED_MARKER_PREFIX}'")
            _valid_relative(source, f"{where}.source")
            _valid_relative(target, f"{where}.target")
            check_global_uniqueness(item_id, "id", item_id, id_seen)
            check_global_uniqueness(target, "target", item_id, target_seen)
            check_global_uniqueness(marker, "managed_marker", item_id, marker_seen)
            all_by_id[item_id] = OwnerRecord(
                adapter_id=item_id, tool=tool, target=target,
                marker=marker, region=ADAPTERS_KEY,
            )

    # ---- ``projection_adapters`` region ----
    proj_raw = data.get(PROJECTION_ADAPTERS_KEY)
    if proj_raw is None:
        proj_raw = []
    if not isinstance(proj_raw, list):
        raise AdapterError(f"{PROJECTION_ADAPTERS_KEY} must be a list")

    opencode_projection_count = 0
    for index, raw in enumerate(proj_raw):
        where = f"{PROJECTION_ADAPTERS_KEY}[{index}]"
        if not isinstance(raw, dict):
            raise AdapterError(f"{where} must be an object")
        item_id = _require_text(raw, "id", where)
        tool = _require_text(raw, "tool", where)
        activation = _require_text(raw, "activation", where)
        template = _require_text(raw, "template", where)
        target = _require_text(raw, "target", where)
        renderer = _require_text(raw, "renderer", where)
        marker = _require_text(raw, "managed_marker", where)
        required_tool_root = _require_bool(raw, "required_tool_root", where)
        allow_unmanaged = _require_bool(raw, "allow_unmanaged_overwrite", where)

        if raw.get("canonical") is not False:
            raise AdapterError(f"{where}.canonical must be false")
        if activation not in APPROVED_ACTIVATIONS:
            raise AdapterError(
                f"unsupported activation for {item_id}: {activation} "
                f"(approved: {sorted(APPROVED_ACTIVATIONS)})"
            )
        if tool not in APPROVED_TOOL_ROOTS:
            raise AdapterError(
                f"unsupported tool for {item_id}: {tool} "
                f"(approved: {sorted(APPROVED_TOOL_ROOTS)})"
            )
        if renderer not in APPROVED_RENDERERS:
            raise AdapterError(
                f"unsupported renderer for {item_id}: {renderer} "
                f"(approved: {sorted(APPROVED_RENDERERS)})"
            )
        if not marker.startswith(MANAGED_MARKER_PREFIX):
            raise AdapterError(
                f"{where}.managed_marker must start with '{MANAGED_MARKER_PREFIX}'"
            )
        if allow_unmanaged is not False:
            # B1/B5: pilot only allows false; anything else fails closed.
            raise AdapterError(
                f"{where}.allow_unmanaged_overwrite must be false (got {allow_unmanaged})"
            )

        _valid_relative(template, f"{where}.template")
        _valid_relative(target, f"{where}.target")
        adapters_root = (root / ".agents" / "adapters").resolve(strict=False)
        if not _is_within((root / template).resolve(strict=False), adapters_root):
            raise AdapterError(
                f"template must be strictly under .agents/adapters/: {template}"
            )
        approved_target_root = (root / APPROVED_TOOL_ROOTS[tool]).resolve(strict=False)
        if not _is_within((root / target).resolve(strict=False), approved_target_root):
            raise AdapterError(
                f"target must be under {APPROVED_TOOL_ROOTS[tool]}/: {target}"
            )

        check_global_uniqueness(item_id, "id", item_id, id_seen)
        check_global_uniqueness(target, "target", item_id, target_seen)
        check_global_uniqueness(marker, "managed_marker", item_id, marker_seen)

        if tool == "opencode":
            opencode_projection_count += 1
        projection_ids.add(item_id)
        all_by_id[item_id] = OwnerRecord(
            adapter_id=item_id, tool=tool, target=target,
            marker=marker, region=PROJECTION_ADAPTERS_KEY,
        )

    if opencode_projection_count != 1:
        raise AdapterError(
            f"pilot requires exactly one opencode projection adapter, got {opencode_projection_count}"
        )
    return GlobalAdapterOwnership(
        all_by_id=all_by_id, projection_ids=frozenset(projection_ids),
    )


def load_projection_adapters(manifest_path: Path) -> list[ProjectionAdapter]:
    """Return the validated projection adapters from the global ownership."""
    ownership = load_global_ownership(manifest_path)
    items: list[ProjectionAdapter] = []
    for adapter_id in ownership.projection_ids:
        rec = ownership.all_by_id[adapter_id]
        raw = _load_raw_projection(manifest_path, adapter_id)
        items.append(ProjectionAdapter(
            id=adapter_id,
            tool=rec.tool,
            activation=_require_text(raw, "activation", adapter_id),
            template=_require_text(raw, "template", adapter_id),
            target=rec.target,
            renderer=_require_text(raw, "renderer", adapter_id),
            managed_marker=rec.marker,
            required_tool_root=_require_bool(raw, "required_tool_root", adapter_id),
            allow_unmanaged_overwrite=_require_bool(
                raw, "allow_unmanaged_overwrite", adapter_id),
        ))
    return items


def _load_raw_projection(manifest_path: Path, adapter_id: str) -> dict[str, Any]:
    data = json.loads(read_text(manifest_path))
    for raw in data.get(PROJECTION_ADAPTERS_KEY, []):
        if raw.get("id") == adapter_id:
            return raw
    raise AdapterError(f"projection adapter {adapter_id} not found in manifest")


def load_projection_adapter_by_id(registry: Registry, adapter_id: str) -> ProjectionAdapter:
    for item in load_projection_adapters(registry.root / ".agents/adapters/manifest.json"):
        if item.id == adapter_id:
            return item
    raise AdapterError(f"unknown projection adapter: {adapter_id}")


def load_ownership_for_registry(registry: Registry) -> GlobalAdapterOwnership:
    return load_global_ownership(registry.root / ".agents/adapters/manifest.json")


def _template_bytes(registry: Registry, adapter: ProjectionAdapter) -> tuple[str, bytes]:
    """Read the template, validate placeholders each exactly once and no unknown."""
    template_path = resolve_repo_path(registry.root, adapter.template)
    if not template_path.is_file():
        raise AdapterError(f"template missing: {adapter.template}")
    raw = template_path.read_bytes()
    try:
        text = raw.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise AdapterError(f"template is not UTF-8: {adapter.template}") from exc
    for placeholder in ALL_PLACEHOLDERS:
        count = text.count(placeholder)
        if count != 1:
            raise AdapterError(
                f"template placeholder {placeholder} must appear exactly once, got {count}: "
                f"{adapter.template}"
            )
    for match in _PLACEHOLDER_RE.finditer(text):
        token = match.group(0)
        if token not in ALL_PLACEHOLDERS:
            raise AdapterError(f"unknown template placeholder: {token}")
    # B3: payload must be the final raw-byte section (no closing delimiter after it).
    if not text.rstrip().endswith(PLACEHOLDER_PAYLOAD):
        raise AdapterError(
            f"template must end with {PLACEHOLDER_PAYLOAD} as its final section: {adapter.template}"
        )
    # B2: marker must sit on its own frozen header line (standalone line).
    if PLACEHOLDER_MARKER not in text.splitlines():
        raise AdapterError(
            f"template must place {PLACEHOLDER_MARKER} on its own line: {adapter.template}"
        )
    return adapter.template, raw


def _receipt_dict(
    *,
    adapter: ProjectionAdapter,
    projection,
    template_sha256: str,
    selected_conditional_ids: list[str],
    payload_hash: str,
    payload_offset: int,
) -> dict[str, Any]:
    # NOTE: rendered_sha256 / rendered_bytes are intentionally NOT embedded in the
    # receipt to avoid a self-referential hash (the rendered file would contain the
    # hash of itself). The receipt carries the independently verifiable hashes:
    # payload hash + unique bytes + payload_offset + template hash + source hash.
    return {
        "adapter_id": adapter.id,
        "tool": adapter.tool,
        "activation": adapter.activation,
        "renderer": adapter.renderer,
        "route": projection.route,
        "phase": projection.phase,
        "changed_paths": list(projection.input.get("changed_paths", [])
                              if isinstance(projection.input, dict) else []),
        "source_context_hash": projection.source_context_hash,
        "projection_schema_version": projection.projection_schema_version,
        "projection_payload_hash": payload_hash,
        "projection_payload_unique_bytes": projection.required_payload_unique_bytes,
        "payload_offset": payload_offset,
        "selected_conditional_ids": sorted(selected_conditional_ids),
        "template_sha256": template_sha256,
        "rendered_schema_version": RENDERED_SCHEMA_VERSION,
    }


def render_agent_adapter(
    registry: Registry,
    *,
    adapter_id: str,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool = False,
    selected_conditional_rule_ids: list[str] | None = None,
    selected_conditional_skill_ids: list[str] | None = None,
    selected_cross_cutting_rule_ids: list[str] | None = None,
    gate_receipt: GateReceipt | None = None,
    require_gate: bool = False,
    # #2297 Mutation Boundary Recompute: when both are supplied, the gate is
    # re-evaluated from the live resolver here (the receipt, if any, is only a
    # freshness hint) instead of trusting caller input.
    resolver: WorkStateResolver | None = None,
    req: ActionRequest | None = None,
) -> AdapterRenderResult:
    """Resolve a Projection and render it through a registered adapter template.

    Calls ``resolve_agent_projection()`` for all Route/Scope/asset/hash/selector
    logic. A blocked Projection (or any render-local fail-closed condition)
    produces a blocked result with no writable rendered bytes.

    F4 / #2297 (Runtime Action Gate): mutation / progression callers MUST pass
    ``require_gate=True``. When ``resolver`` + ``req`` are supplied the gate is
    RE-EVALUATED from the live resolver (mutation-boundary recompute) and the
    optional ``gate_receipt`` only adds freshness; a stale/mismatched receipt
    still fails closed. A receipt without resolver/request/selector context is
    never authorization. Pure read-only queries keep ``require_gate=False``
    (default); in that case all mutation authority inputs are ignored.
    """
    runtime_gate_evidence: dict[str, Any] | None = None
    if require_gate:
        if resolver is not None and req is not None and (req.issue is not None or req.pr is not None):
            # #2297: re-derive canonical state and re-evaluate the gate.
            try:
                ws = resolver.resolve(issue=req.issue, pr=req.pr)
                live_receipt = resolve_runtime_gate(req, ws)
                if not live_receipt.ok:
                    return AdapterRenderResult(
                        blocked=True,
                        diagnostics=(f"runtime-gate: [{live_receipt.code}] "
                                     f"{live_receipt.decision.reason}",),
                        adapter_id=adapter_id,
                    )
                runtime_gate_evidence = live_receipt.as_dict()
                # Freshness: a supplied receipt must match the live state.
                require_gate_receipt(gate_receipt, context="render_agent_adapter",
                                     current=ws, request=req)
            except Exception as exc:  # fail-closed: surface as a blocked render
                return AdapterRenderResult(
                    blocked=True, diagnostics=(f"runtime-gate: {exc}",),
                    adapter_id=adapter_id,
                )
        else:
            return AdapterRenderResult(
                blocked=True,
                diagnostics=("runtime-gate: mutation requires resolver, request, "
                             "and canonical issue/pr selector",),
                adapter_id=adapter_id,
            )
    try:
        adapter = load_projection_adapter_by_id(registry, adapter_id)
    except AdapterError as exc:
        return AdapterRenderResult(
            blocked=True, diagnostics=(str(exc),), adapter_id=adapter_id,
        )

    base = dict(
        adapter_id=adapter.id,
        tool=adapter.tool,
        activation=adapter.activation,
        managed_marker=adapter.managed_marker,
        required_tool_root=adapter.required_tool_root,
        allow_unmanaged_overwrite=adapter.allow_unmanaged_overwrite,
        template_path=adapter.template,
        target_path=adapter.target,
    )

    projection = resolve_agent_projection(
        registry,
        route_id=route_id,
        phase=phase,
        changed_paths=list(changed_paths),
        include_shadow=include_shadow,
        selected_conditional_rule_ids=selected_conditional_rule_ids,
        selected_conditional_skill_ids=selected_conditional_skill_ids,
        selected_cross_cutting_rule_ids=selected_cross_cutting_rule_ids,
    )
    if projection.blocked:
        return AdapterRenderResult(
            **base, blocked=True,
            diagnostics=tuple(projection.diagnostics),
            route=projection.route, phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )

    try:
        _template_rel, template_raw = _template_bytes(registry, adapter)
        template_sha256 = _sha256(template_raw)
    except AdapterError as exc:
        return AdapterRenderResult(
            **base, blocked=True, diagnostics=(str(exc),),
            route=projection.route, phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )

    # ---- B4: three-way integrity before rendering ----
    payload = projection.emit_content()
    payload_bytes = payload.encode("utf-8")
    payload_hash = _sha256(payload_bytes)
    if payload_hash != projection.required_payload_text_hash:
        return AdapterRenderResult(
            **base, blocked=True,
            diagnostics=(
                "payload hash mismatch: renderer "
                f"{payload_hash} != projection metadata "
                f"{projection.required_payload_text_hash}",
            ),
            route=projection.route, phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )
    if len(payload_bytes) != projection.required_payload_unique_bytes:
        return AdapterRenderResult(
            **base, blocked=True,
            diagnostics=(
                "payload byte-size mismatch: renderer "
                f"{len(payload_bytes)} != projection metadata "
                f"{projection.required_payload_unique_bytes}",
            ),
            route=projection.route, phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )

    selected_conditional_ids = [s.id for s in projection.selected_conditionals]
    template_text = template_raw.decode("utf-8")

    # payload_offset is the byte length of everything before the
    # {{PROJECTION_PAYLOAD}} token after substituting marker + receipt. Because
    # payload_offset is itself a receipt field, its decimal length affects the
    # offset; iterate to a fixed point (converges in 1-2 steps).
    payload_offset = 0
    for _ in range(4):
        receipt = _receipt_dict(
            adapter=adapter, projection=projection, template_sha256=template_sha256,
            selected_conditional_ids=selected_conditional_ids, payload_hash=payload_hash,
            payload_offset=payload_offset,
        )
        receipt_json = json.dumps(receipt, ensure_ascii=False, sort_keys=True)
        head_with_receipt = (
            template_text
            .replace(PLACEHOLDER_MARKER, adapter.managed_marker)
            .replace(PLACEHOLDER_RECEIPT, receipt_json)
        )
        computed = len(
            head_with_receipt[:head_with_receipt.index(PLACEHOLDER_PAYLOAD)].encode("utf-8")
        )
        if computed == payload_offset:
            break
        payload_offset = computed

    rendered_text = (
        template_text
        .replace(PLACEHOLDER_MARKER, adapter.managed_marker)
        .replace(PLACEHOLDER_RECEIPT, receipt_json)
        .replace(PLACEHOLDER_PAYLOAD, payload)
    )
    rendered_bytes_out = rendered_text.encode("utf-8")
    rendered_sha256 = _sha256(rendered_bytes_out)

    return AdapterRenderResult(
        **base,
        template_sha256=template_sha256,
        blocked=False,
        diagnostics=(),
        route=projection.route, phase=projection.phase,
        changed_paths=tuple(changed_paths),
        source_context_hash=projection.source_context_hash,
        projection_payload_hash=payload_hash,
        projection_payload_unique_bytes=projection.required_payload_unique_bytes,
        payload_offset=payload_offset,
        rendered_sha256=rendered_sha256,
        rendered_bytes=len(rendered_bytes_out),
        receipt=receipt,
        runtime_gate_receipt=runtime_gate_evidence,
        _rendered_text=rendered_text,
    )


def extract_embedded_payload(rendered_bytes: bytes, payload_offset: int) -> bytes:
    """Return the embedded payload (the trailing raw-byte section, B3).

    Because the payload is the final section, it is exactly
    ``rendered_bytes[payload_offset:]``. This is used by Checkers to prove the
    embedded payload matches the receipt hash and the Projection metadata.
    """
    if payload_offset < 0 or payload_offset > len(rendered_bytes):
        raise AdapterError(
            f"payload_offset {payload_offset} out of range for {len(rendered_bytes)} bytes"
        )
    return rendered_bytes[payload_offset:]


def classify_target(registry: Registry, result: AdapterRenderResult) -> tuple[str, str]:
    """Classify the manifest-fixed target state for ``--check``/``--write``.

    Returns ``(status, detail)``. Statuses:
    ``blocked`` (result blocked / required tool root missing / non-regular file),
    ``skipped`` (optional tool root missing), ``missing``, ``current``, ``stale``,
    ``unmanaged`` (no own marker), ``foreign-marker`` (a foreign owner's marker is
    present — resolved before the own owner; own+foreign is always blocked).
    """
    if result.blocked:
        return "blocked", "; ".join(result.diagnostics)
    target_path = resolve_repo_path(registry.root, result.target_path)
    tool_root = (registry.root / APPROVED_TOOL_ROOTS[result.tool]).resolve(strict=False)
    if not tool_root.is_dir():
        if result.required_tool_root:
            return "blocked", "required tool root missing (zero-create)"
        return "skipped", "optional tool root missing"
    if not target_path.exists():
        return "missing", f"expected sha256={result.rendered_sha256}"
    if not target_path.is_file():
        return "blocked", "target exists but is not a regular file"
    try:
        actual = target_path.read_bytes()
        text = actual.decode("utf-8")
    except (OSError, UnicodeError) as exc:
        return "blocked", f"target unreadable: {exc}"

    ownership = load_ownership_for_registry(registry)

    # B2: resolve foreign owners FIRST. A foreign marker (static or projection)
    # makes this target foreign-owned, regardless of the own marker.
    foreign_present = [
        marker for marker in ownership.foreign_markers(result.adapter_id)
        if marker in text.splitlines()
    ]
    own_marker = result.managed_marker
    own_present = bool(own_marker) and own_marker in text.splitlines()

    if foreign_present:
        owners = [
            ownership.marker_owner(m) for m in foreign_present
            if ownership.marker_owner(m) is not None
        ]
        if own_present:
            return "blocked", (
                "target contains own marker AND foreign marker(s): "
                f"{','.join(sorted(owners))}"
            )
        return "foreign-marker", (
            "target contains foreign marker(s): " + ",".join(sorted(owners))
        )

    if not own_present:
        return "unmanaged", "target does not contain the exact managed marker line"

    expected = result.rendered_text().encode("utf-8")
    if actual == expected:
        return "current", f"sha256={result.rendered_sha256}"
    return "stale", f"source={result.rendered_sha256} target={_sha256(actual)}"


def atomic_write_target(
    registry: Registry,
    result: AdapterRenderResult,
    *,
    resolver: "WorkStateResolver",
    req: "ActionRequest",
    gate_receipt: GateReceipt | None = None,
) -> tuple[bool, str]:
    """Write the rendered target atomically via same-directory temp + os.replace().

    B5 semantics:
    - ``required_tool_root=true`` with a missing tool root is ``blocked`` and
      creates nothing;
    - ``allow_unmanaged_overwrite`` is rejected (must be ``false``);
    - never overwrites a target without the exact own marker line, and never
      overwrites a foreign-owned target;
    - on ``current`` reports ``CURRENT`` (no change) instead of ``WRITTEN``;
    - never leaves a temp file on failure.

    #2297 Mutation Boundary Recompute: this is the TRUE file-mutation entry and
    it NEVER trusts a caller-supplied ``gate_receipt`` as authorization. Instead
    it re-derives the canonical Work State from ``resolver`` and re-evaluates the
    gate for ``req`` *before* any write. A hand-crafted ``GateReceipt(ok=True)``
    is useless here: the decision comes from the live resolver, and even a legit
    receipt is rejected by :func:`require_gate_receipt` freshness if its bound
    ``state_fingerprint`` / ``active_branch`` no longer matches the re-derived
    canonical state (stale / replayed). read-only paths must NOT call this entry.
    """
    # 1) Re-derive canonical state from the resolver (single source of truth).
    try:
        # Re-resolve with the selector frozen into the pre-action request.
        if req.issue is None and req.pr is None:
            return False, "blocked: runtime-gate canonical issue/pr selector required"
        ws = resolver.resolve(issue=req.issue, pr=req.pr)
    except Exception as exc:  # pragma: no cover - defensive
        return False, f"blocked: runtime-gate resolver error: {exc}"
    # 2) Re-evaluate the gate for the requested action on the live state.
    live_receipt = resolve_runtime_gate(req, ws)
    if not live_receipt.ok:
        return False, f"blocked: runtime-gate: [{live_receipt.code}] {live_receipt.decision.reason}"
    gate_trace = json.dumps(live_receipt.as_dict(), ensure_ascii=False, sort_keys=True)
    # 3) Freshness: even a legit caller receipt must match the live fingerprint.
    try:
        require_gate_receipt(gate_receipt, context="atomic_write_target",
                             current=ws, request=req)
    except Exception as exc:  # fail-closed: stale/mismatched receipt
        # A missing caller receipt is acceptable (the live recompute already
        # authorized the write); only a MISMATCHED receipt is fatal.
        if gate_receipt is not None:
            return False, f"blocked: runtime-gate: {exc}"
    if result.blocked:
        return False, "blocked: " + "; ".join(result.diagnostics)
    if result.allow_unmanaged_overwrite is not False:
        return False, "blocked: allow_unmanaged_overwrite must be false"

    target_path = resolve_repo_path(registry.root, result.target_path)
    tool_root = (registry.root / APPROVED_TOOL_ROOTS[result.tool]).resolve(strict=False)
    if not tool_root.is_dir():
        if result.required_tool_root:
            # B5: zero-create on required root missing.
            return False, "blocked: required tool root missing (zero-create)"
        # optional tool root missing: create only the fixed target parent dir.
        if not target_path.parent.is_dir():
            target_path.parent.mkdir(parents=True, exist_ok=True)
    elif not target_path.parent.is_dir():
        target_path.parent.mkdir(parents=True, exist_ok=True)

    expected = result.rendered_text().encode("utf-8")
    ownership = load_ownership_for_registry(registry)

    if target_path.exists():
        if not target_path.is_file():
            return False, "target exists but is not a regular file"
        try:
            actual = target_path.read_bytes()
            text = actual.decode("utf-8")
        except (OSError, UnicodeError) as exc:
            return False, f"target unreadable: {exc}"
        own_marker = result.managed_marker
        own_present = bool(own_marker) and own_marker in text.splitlines()
        foreign_present = [
            m for m in ownership.foreign_markers(result.adapter_id)
            if m in text.splitlines()
        ]
        if foreign_present:
            owners = sorted({
                ownership.marker_owner(m) for m in foreign_present
                if ownership.marker_owner(m) is not None
            })
            return False, f"blocked: target contains foreign marker(s) {owners}; not overwriting"
        if not own_present:
            return False, "blocked: target has no exact managed marker (unmanaged; not overwriting)"
        if actual == expected:
            return True, ("CURRENT: target already current (no change); "
                          f"runtime_gate_receipt={gate_trace}")

    fd = None
    tmp_name = None
    try:
        fd, tmp_name = tempfile.mkstemp(dir=str(target_path.parent), suffix=".tmp")
        with os.fdopen(fd, "wb") as handle:
            fd = None
            handle.write(expected)
        os.replace(tmp_name, str(target_path))
        tmp_name = None
        return True, (f"WRITTEN: sha256={result.rendered_sha256}; "
                      f"runtime_gate_receipt={gate_trace}")
    except OSError as exc:
        return False, f"blocked: atomic write failed: {exc}"
    finally:
        if fd is not None:
            try:
                os.close(fd)
            except OSError:
                pass
        if tmp_name is not None:
            try:
                os.unlink(tmp_name)
            except OSError:
                pass


def mutate_adapter_target(
    registry: Registry,
    *,
    adapter_id: str,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    resolver: WorkStateResolver,
    req: ActionRequest,
    gate_receipt: GateReceipt | None = None,
    **render_kwargs: Any,
) -> tuple[bool, str, AdapterRenderResult | None]:
    """#2297 controlled writable closure for a Projection Adapter.

    Single authorized write path:
      1. render with mutation-boundary recompute (live resolver re-evaluation);
      2. if the render is not blocked, call ``atomic_write_target`` which
         RE-DERIVES canonical state from ``resolver`` and re-evaluates the gate
         before touching disk — a caller-supplied receipt is never trusted as
         authorization;
      3. returns ``(ok, message, result)``; on success ``result`` is the
         traceable render produced inside the authorized closure.
    """
    result = render_agent_adapter(
        registry,
        adapter_id=adapter_id,
        route_id=route_id,
        phase=phase,
        changed_paths=changed_paths,
        require_gate=True,
        resolver=resolver,
        req=req,
        gate_receipt=gate_receipt,
        **render_kwargs,
    )
    if result.blocked:
        return False, "blocked: " + "; ".join(result.diagnostics), result
    ok, msg = atomic_write_target(
        registry, result, resolver=resolver, req=req, gate_receipt=gate_receipt
    )
    return ok, msg, result
