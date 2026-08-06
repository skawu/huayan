"""Tool-neutral, read-only, deterministic Projection -> Adapter renderer (AT-04B2).

Renders a frozen ``AgentProjection`` payload into an explicitly-managed OpenCode
adapter target via a template registered in the ``projection_adapters`` region
of ``.agents/adapters/manifest.json``.

This layer:
- MUST call ``resolve_agent_projection()`` and never re-implement Route, Scope,
  path, status, Hash, asset-closure, typed-selector or shadow-deny logic;
- renders only a registered projection adapter target (no arbitrary output path,
  template, Shell, URL, or tool enrollment);
- fails closed on unknown adapter, blocked Projection, invalid template
  placeholders (unknown/missing/duplicate), unmanaged/foreign-marker targets
  and non-atomic writes;
- is deterministic: the same inputs produce byte-identical receipt JSON and
  rendered bytes/hash; stdout and the written target always match.

The renderer itself never performs Git, never writes tool-private directories,
never enables any Adapter by default (activation is explicit), and never copies
Huayan product facts, root contract, Rule/Skill body or task flows into the
template: payload text comes only from ``AgentProjection.emit_content()``.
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
from .registry import Registry, RegistryError
from .repository import read_text, resolve_repo_path


ADAPTER_SCHEMA_VERSION = 1
RENDERED_SCHEMA_VERSION = 1

#: placeholder tokens the template must contain, each exactly once.
PLACEHOLDER_MARKER = "{{MANAGED_MARKER}}"
PLACEHOLDER_RECEIPT = "{{RECEIPT_JSON}}"
PLACEHOLDER_PAYLOAD = "{{PROJECTION_PAYLOAD}}"
ALL_PLACEHOLDERS = (PLACEHOLDER_MARKER, PLACEHOLDER_RECEIPT, PLACEHOLDER_PAYLOAD)

#: accepted renderer identifiers.
APPROVED_RENDERERS = {"opencode-agent-v1"}
#: accepted activation modes (explicit-only for pilot).
APPROVED_ACTIVATIONS = {"explicit"}
#: approved tool roots for projection adapter targets.
APPROVED_TOOL_ROOTS = {"opencode": ".opencode"}

#: manifest top-level key for projection adapters.
PROJECTION_ADAPTERS_KEY = "projection_adapters"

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

    def as_dict(self) -> dict[str, Any]:
        return {
            "id": self.id,
            "tool": self.tool,
            "activation": self.activation,
            "template": self.template,
            "target": self.target,
            "renderer": self.renderer,
            "managed_marker": self.managed_marker,
            "required_tool_root": self.required_tool_root,
            "allow_unmanaged_overwrite": self.allow_unmanaged_overwrite,
        }


@dataclass(frozen=True)
class AdapterRenderResult:
    """Deterministic render result for one adapter + projection.

    ``blocked`` mirrors a blocked Projection and adds render-local fail-closed
    conditions. A blocked result never carries a rendered_text or a
    ``rendered_bytes`` usable as a writable target.
    """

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
    rendered_sha256: str = ""
    rendered_bytes: int = 0
    receipt: dict[str, Any] | None = None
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
            "rendered_sha256": self.rendered_sha256,
            "rendered_bytes": self.rendered_bytes,
            "receipt": self.receipt,
        }


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _valid_relative(value: object, label: str) -> bool:
    if not isinstance(value, str) or not value.strip():
        raise AdapterError(f"{label} must be non-empty text")
    path = Path(value)
    if path.is_absolute() or ".." in path.parts or "\\" in path.parts:
        raise AdapterError(f"{label} must be a repository-relative POSIX path: {value!r}")
    return True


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


def load_projection_adapters(manifest_path: Path) -> list[ProjectionAdapter]:
    """Parse and validate the ``projection_adapters`` region of the adapter manifest.

    Fail-closed on schema/entry-level violations. ``adapters`` region semantics
    are untouched (this function only reads ``projection_adapters``).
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
    raw_items = data.get(PROJECTION_ADAPTERS_KEY)
    if raw_items is None:
        return []
    if not isinstance(raw_items, list):
        raise AdapterError(f"{PROJECTION_ADAPTERS_KEY} must be a list")

    items: list[ProjectionAdapter] = []
    ids: set[str] = set()
    targets: set[str] = set()
    for index, raw in enumerate(raw_items):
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
        if item_id in ids:
            raise AdapterError(f"duplicate projection adapter id: {item_id}")
        if target in targets:
            raise AdapterError(f"duplicate projection adapter target: {target}")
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
        if not marker.startswith("HUAYAN-MANAGED:"):
            raise AdapterError(f"managed_marker must start with 'HUAYAN-MANAGED:': {item_id}")

        _valid_relative(template, f"{where}.template")
        _valid_relative(target, f"{where}.target")
        canonical_root = (root / ".agents").resolve(strict=False)
        approved_target_root = (root / APPROVED_TOOL_ROOTS[tool]).resolve(strict=False)
        if not _is_within((root / template).resolve(strict=False), canonical_root):
            raise AdapterError(f"template must be under .agents/: {template}")
        if not _is_within((root / target).resolve(strict=False), approved_target_root):
            raise AdapterError(f"target must be under {APPROVED_TOOL_ROOTS[tool]}/: {target}")

        ids.add(item_id)
        targets.add(target)
        items.append(
            ProjectionAdapter(
                id=item_id,
                tool=tool,
                activation=activation,
                template=template,
                target=target,
                renderer=renderer,
                managed_marker=marker,
                required_tool_root=required_tool_root,
                allow_unmanaged_overwrite=allow_unmanaged,
            )
        )
    return items


def _is_within(path: Path, parent: Path) -> bool:
    try:
        path.relative_to(parent)
    except ValueError:
        return False
    return True


def adapter_by_id(registry: Registry, adapter_id: str) -> ProjectionAdapter:
    """Look up a registered projection adapter by id (fail-closed on unknown)."""
    manifest_path = registry.root / ".agents/adapters/manifest.json"
    items = load_projection_adapters(manifest_path)
    for item in items:
        if item.id == adapter_id:
            return item
    raise AdapterError(f"unknown projection adapter: {adapter_id}")


def _template_bytes(registry: Registry, adapter: ProjectionAdapter) -> tuple[str, bytes]:
    """Read the template, validate placeholders each exactly once."""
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
    # no unknown {{...}} placeholders
    for match in _PLACEHOLDER_RE.finditer(text):
        token = match.group(0)
        if token not in ALL_PLACEHOLDERS:
            raise AdapterError(f"unknown template placeholder: {token}")
    return adapter.template, raw


def _receipt_dict(
    *,
    adapter: ProjectionAdapter,
    projection,
    template_sha256: str,
    selected_conditional_ids: list[str],
    payload_hash: str,
) -> dict[str, Any]:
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
) -> AdapterRenderResult:
    """Resolve a Projection and render it through a registered adapter template.

    Calls ``resolve_agent_projection()`` for all Route/Scope/asset/hash/selector
    logic. A blocked Projection (or any render-local fail-closed condition)
    produces a blocked result with no writable rendered bytes.
    """
    try:
        adapter = adapter_by_id(registry, adapter_id)
    except AdapterError as exc:
        return AdapterRenderResult(
            blocked=True,
            diagnostics=(str(exc),),
            adapter_id=adapter_id,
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
            **base,
            blocked=True,
            diagnostics=tuple(projection.diagnostics),
            route=projection.route,
            phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )

    try:
        _template_rel, template_raw = _template_bytes(registry, adapter)
        template_sha256 = _sha256(template_raw)
    except AdapterError as exc:
        return AdapterRenderResult(
            **base,
            blocked=True,
            diagnostics=(str(exc),),
            route=projection.route,
            phase=projection.phase,
            changed_paths=tuple(changed_paths),
            source_context_hash=projection.source_context_hash,
        )

    payload = projection.emit_content()
    payload_hash = _sha256(payload.encode("utf-8"))

    selected_conditional_ids = [
        s.id for s in projection.selected_conditionals
    ]
    receipt = _receipt_dict(
        adapter=adapter,
        projection=projection,
        template_sha256=template_sha256,
        selected_conditional_ids=selected_conditional_ids,
        payload_hash=payload_hash,
    )
    receipt_json = json.dumps(receipt, ensure_ascii=False, sort_keys=True)

    template_text = template_raw.decode("utf-8")
    rendered = (
        template_text
        .replace(PLACEHOLDER_MARKER, adapter.managed_marker)
        .replace(PLACEHOLDER_RECEIPT, receipt_json)
        .replace(PLACEHOLDER_PAYLOAD, payload)
    )
    rendered_bytes = rendered.encode("utf-8")
    rendered_sha256 = _sha256(rendered_bytes)

    return AdapterRenderResult(
        **base,
        template_sha256=template_sha256,
        blocked=False,
        diagnostics=(),
        route=projection.route,
        phase=projection.phase,
        changed_paths=tuple(changed_paths),
        source_context_hash=projection.source_context_hash,
        projection_payload_hash=payload_hash,
        projection_payload_unique_bytes=projection.required_payload_unique_bytes,
        rendered_sha256=rendered_sha256,
        rendered_bytes=len(rendered_bytes),
        receipt=receipt,
        _rendered_text=rendered,
    )


def classify_target(registry: Registry, result: AdapterRenderResult) -> tuple[str, str]:
    """Classify the manifest-fixed target state for ``--check``/``--write``.

    Returns ``(status, detail)`` where status is one of:
    ``skipped`` (tool root missing, not required), ``missing``, ``current``,
    ``stale``, ``unmanaged`` (exists but no exact managed marker),
    ``foreign-marker`` (marker belongs to another adapter).
    """
    if result.blocked:
        return "blocked", "; ".join(result.diagnostics)
    target_path = resolve_repo_path(registry.root, result.target_path)
    tool_root = (registry.root / APPROVED_TOOL_ROOTS[result.tool]).resolve(strict=False)
    if not tool_root.is_dir():
        if result.required_tool_root:
            return "blocked", "required tool root missing"
        return "skipped", "optional tool root missing"
    if not target_path.exists():
        return "missing", f"expected sha256={result.rendered_sha256}"
    if not target_path.is_file():
        return "blocked", "target exists but is not a regular file"
    try:
        actual = target_path.read_bytes()
    except OSError as exc:
        return "blocked", f"target unreadable: {exc}"
    try:
        text = actual.decode("utf-8")
    except UnicodeDecodeError as exc:
        return "blocked", f"target is not UTF-8: {exc}"
    marker = result.managed_marker
    if not marker:
        return "unmanaged", "target has no known managed marker"
    if marker not in text:
        return "unmanaged", "target does not contain the exact managed marker"
    # foreign-marker: a different projection adapter's exact marker is present.
    for item in load_projection_adapters(registry.root / ".agents/adapters/manifest.json"):
        if item.id != result.adapter_id and item.managed_marker in text:
            return "foreign-marker", f"target contains marker of {item.id}"
    expected = result.rendered_text().encode("utf-8")
    if actual == expected:
        return "current", f"sha256={result.rendered_sha256}"
    return "stale", f"source={result.rendered_sha256} target={_sha256(actual)}"


def atomic_write_target(registry: Registry, result: AdapterRenderResult) -> tuple[bool, str]:
    """Write the rendered target atomically via same-directory temp + os.replace().

    Fails closed on unmanaged/foreign-marker targets and never leaves a temp file.
    Returns ``(ok, message)``.
    """
    if result.blocked:
        return False, "blocked: " + "; ".join(result.diagnostics)
    target_path = resolve_repo_path(registry.root, result.target_path)
    expected = result.rendered_text().encode("utf-8")
    marker = result.managed_marker

    if not target_path.parent.is_dir():
        # may create the fixed target parent directory only (never any other file).
        target_path.parent.mkdir(parents=True, exist_ok=True)

    if target_path.exists():
        if not target_path.is_file():
            return False, "target exists but is not a regular file"
        try:
            actual = target_path.read_bytes()
            text = actual.decode("utf-8")
        except (OSError, UnicodeError) as exc:
            return False, f"target unreadable: {exc}"
        if marker not in text:
            return False, "target does not contain the exact managed marker (unmanaged; not overwriting)"
        # foreign-marker: a different projection adapter's exact marker is present.
        for item in load_projection_adapters(registry.root / ".agents/adapters/manifest.json"):
            if item.id != result.adapter_id and item.managed_marker in text:
                return False, f"target contains another adapter marker {item.id}; not overwriting"
        if actual == expected:
            return True, "current (no change)"

    fd = None
    tmp_name = None
    try:
        fd, tmp_name = tempfile.mkstemp(dir=str(target_path.parent), suffix=".tmp")
        with os.fdopen(fd, "wb") as handle:
            fd = None
            handle.write(expected)
        os.replace(tmp_name, str(target_path))
        tmp_name = None
        return True, f"written sha256={result.rendered_sha256}"
    except OSError as exc:
        return False, f"atomic write failed: {exc}"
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
