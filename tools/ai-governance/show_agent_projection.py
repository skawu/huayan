#!/usr/bin/env python3
"""Tool-neutral, read-only Agent Projection observability CLI (AT-04B1).

Renders the deterministic ``AgentProjection`` model from
``agent_governance.projection`` in stable text or JSON form. It is dry-run-only:
it never generates tool-private targets, never writes files or tool-private
directories, never enables any Adapter, and fails closed on invalid input.

Usage examples:
  python tools/ai-governance/show_agent_projection.py \\
    --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml
  python tools/ai-governance/show_agent_projection.py \\
    --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml \\
    --include-shadow --emit-content --format text
  python tools/ai-governance/show_agent_projection.py \\
    --route review.pr --phase review --select-rule documentation-governance \\
    --format json
"""
from __future__ import annotations

import argparse
import json
import sys

# I5: this CLI is read-only and must never create __pycache__ bytecode, even on
# a clean checkout. Disable bytecode writing before importing custom modules.
sys.dont_write_bytecode = True

from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.projection import resolve_agent_projection
from agent_governance.registry import Registry, RegistryError


def _render_text(projection) -> str:
    lines: list[str] = []
    lines.append(f"projection_schema_version: {projection.projection_schema_version}")
    lines.append(f"context_schema_version: {projection.context_schema_version}")
    lines.append(f"route: {projection.route}")
    lines.append(f"phase: {projection.phase}")
    lines.append(f"blocked: {projection.blocked}")
    if projection.diagnostics:
        lines.append("diagnostics:")
        for item in projection.diagnostics:
            lines.append(f"  - {item}")
    if projection.root_contract_metadata is not None:
        meta = projection.root_contract_metadata
        lines.append(
            f"root_contract_metadata: kind={meta.kind} path={meta.path} "
            f"bytes={meta.bytes} sha256={meta.sha256} status={meta.status}"
        )
    if projection.registry_metadata is not None:
        meta = projection.registry_metadata
        lines.append(
            f"registry_metadata: kind={meta.kind} path={meta.path} "
            f"bytes={meta.bytes} sha256={meta.sha256} status={meta.status}"
        )
    lines.append("input:")
    for key in ("route_id", "phase", "include_shadow"):
        lines.append(f"  {key}: {projection.input.get(key) if projection.input else None}")
    lines.append(f"source_context_hash: {projection.source_context_hash}")
    lines.append("required_payload_assets:")
    if not projection.required_payload_assets:
        lines.append("  - <none>")
    for asset in projection.required_payload_assets:
        refs = ";".join(f"{r.category}@{r.origin}" for r in asset.references)
        lines.append(
            f"  - order={asset.content_order} kind={asset.kind} id={asset.id} "
            f"status={asset.status} bytes={asset.bytes} sha256={asset.sha256} "
            f"path={asset.path} refs=[{refs}]"
        )
    lines.append(f"required_payload_text_hash: {projection.required_payload_text_hash or '<none>'}")
    lines.append(f"required_payload_unique_bytes: {projection.required_payload_unique_bytes}")
    lines.append(f"required_payload_unicode_chars: {projection.required_payload_unicode_chars}")
    lines.append("conditional_candidates:")
    if not projection.conditional_candidates:
        lines.append("  - <none>")
    for item in projection.conditional_candidates:
        lines.append(
            f"  - kind={item.kind} id={item.id} condition={item.condition} "
            f"status={item.status} bytes={item.bytes}"
        )
    lines.append("selected_conditionals:")
    if not projection.selected_conditionals:
        lines.append("  - <none>")
    for item in projection.selected_conditionals:
        lines.append(
            f"  - kind={item.kind} id={item.id} condition={item.condition} "
            f"status={item.status} bytes={item.bytes}"
        )
    lines.append("shadow_previews:")
    if not projection.shadow_previews:
        lines.append("  - <none>")
    for item in projection.shadow_previews:
        lines.append(
            f"  - id={item.id} status={item.status} bytes={item.bytes} path={item.path}"
        )
    lines.append("semantic_sources:")
    for item in projection.semantic_sources or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("machine_sources:")
    for item in projection.machine_sources or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append(f"validation_profile: {projection.validation_profile}")
    lines.append("stop_conditions:")
    for item in projection.stop_conditions or ["<none>"]:
        lines.append(f"  - {item}")
    return "\n".join(lines) + "\n"


def main() -> int:
    # I5: emit deterministic UTF-8 regardless of console codepage so the JSON
    # (including `emitted_content`) is always parseable by downstream tooling.
    try:
        sys.stdout.reconfigure(encoding="utf-8")
        sys.stderr.reconfigure(encoding="utf-8")
    except (AttributeError, OSError, ValueError):
        pass  # non-reconfigurable stream; fall through to defaults.

    parser = argparse.ArgumentParser(
        description="Show deterministic Agent Projection (read-only, dry-run-only)"
    )
    parser.add_argument("--route", required=True, help="Registry task route id")
    parser.add_argument("--phase", required=True, help="Registry phase id")
    parser.add_argument("--changed-path", action="append", default=None,
                        help="repo-relative POSIX changed path (repeatable)")
    parser.add_argument("--include-shadow", action="store_true",
                        help="surface shadow scope Rules as preview metadata (never payload)")
    parser.add_argument("--select-rule", action="append", default=None,
                        help="explicitly select a route conditional Rule id (repeatable)")
    parser.add_argument("--select-skill", action="append", default=None,
                        help="explicitly select a conditional Skill id (repeatable)")
    parser.add_argument("--select-cross-cutting", action="append", default=None,
                        help="explicitly select a non-always cross-cutting Rule id (repeatable)")
    parser.add_argument("--emit-content", action="store_true",
                        help="include the frozen payload content (JSON adds an "
                             "`emitted_content` field; text appends a content section). "
                             "Dry-run only, no file writes")
    parser.add_argument("--format", choices=("text", "json"), default="text")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()

    root = args.repo_root.resolve()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        print(f"[ERROR] registry load failed: {exc}", file=sys.stderr)
        return 1

    try:
        projection = resolve_agent_projection(
            registry,
            route_id=args.route,
            phase=args.phase,
            changed_paths=list(args.changed_path or []),
            include_shadow=args.include_shadow,
            selected_conditional_rule_ids=list(args.select_rule or []),
            selected_conditional_skill_ids=list(args.select_skill or []),
            selected_cross_cutting_rule_ids=list(args.select_cross_cutting or []),
        )
    except (TypeError, ValueError) as exc:
        print(f"[ERROR] projection resolution failed: {exc}", file=sys.stderr)
        return 1

    if args.format == "json":
        payload = projection.as_dict()
        if args.emit_content and not projection.blocked:
            # I5: keep the JSON a single parseable object; emitted content is an
            # explicit field (never arbitrary trailing text).
            payload["emitted_content"] = projection.emit_content()
        try:
            rendered = json.dumps(payload, ensure_ascii=False, sort_keys=True, indent=2)
        except (TypeError, ValueError) as exc:
            print(f"[ERROR] serialization failed: {exc}", file=sys.stderr)
            return 1
        sys.stdout.write(rendered + "\n")
    else:
        sys.stdout.write(_render_text(projection))
        if args.emit_content and not projection.blocked:
            sys.stdout.write("\n--- payload content ---\n")
            sys.stdout.write(projection.emit_content())

    return 1 if projection.blocked else 0


if __name__ == "__main__":
    raise SystemExit(main())
