#!/usr/bin/env python3
"""Tool-neutral, read-only Agent Context observability CLI (AT-04A).

Renders the deterministic ``AgentContext`` model from ``agent_governance.context``
in stable text or JSON form. It never generates tool-private targets, never
copies Rule/Skill bodies, and fails closed on invalid input.

Usage examples:
  python tools/ai-governance/show_agent_context.py \\
    --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml
  python tools/ai-governance/show_agent_context.py \\
    --route ui.qml --phase implement --changed-path apps/designer/qml/Test.qml \\
    --include-shadow --format json
  python tools/ai-governance/show_agent_context.py \\
    --route review.pr --phase review --format text
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import CONTEXT_SCHEMA_VERSION, resolve_agent_context
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import resolve_repo_path, read_text


def _load_changed_paths(args) -> list[str]:
    paths: list[str] = []
    paths.extend(args.changed_path or [])
    if args.changed_path_file:
        try:
            path = resolve_repo_path(args.repo_root.resolve(), args.changed_path_file)
        except ValueError as exc:
            raise SystemExit(f"[ERROR] changed-path file escapes repository: {args.changed_path_file}: {exc}")
        if not path.is_file():
            raise SystemExit(f"[ERROR] changed-path file is missing: {args.changed_path_file}")
        try:
            text = read_text(path)
        except (OSError, UnicodeError) as exc:
            raise SystemExit(f"[ERROR] changed-path file unreadable: {args.changed_path_file}: {exc}")
        for line in text.splitlines():
            line = line.strip()
            if line:
                paths.append(line)
    return paths


def _render_text(context) -> str:
    lines: list[str] = []
    lines.append(f"context_schema_version: {context.context_schema_version}")
    lines.append(f"route_id: {context.route_id}")
    lines.append(f"phase: {context.phase}")
    lines.append(f"include_shadow: {context.include_shadow}")
    lines.append(f"blocked: {context.blocked}")
    if context.diagnostics:
        lines.append("diagnostics:")
        for item in context.diagnostics:
            lines.append(f"  - {item}")
    lines.append(f"root_contract: {context.root_contract}")
    if context.root_contract_metadata is not None:
        meta = context.root_contract_metadata
        lines.append(
            f"root_contract_metadata: kind={meta.kind} path={meta.path} "
            f"bytes={meta.bytes} sha256={meta.sha256} status={meta.status}"
        )
    if context.registry is not None:
        meta = context.registry
        lines.append(
            f"registry: kind={meta.kind} path={meta.path} "
            f"bytes={meta.bytes} sha256={meta.sha256} status={meta.status}"
        )
    lines.append(f"validation_profile: {context.validation_profile}")
    lines.append("changed_paths:")
    for item in context.changed_paths or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("route_required_rules:")
    for item in context.route_required_rules or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("conditional_rules:")
    if not context.conditional_rules:
        lines.append("  - <none>")
    for item in context.conditional_rules:
        lines.append(f"  - {item['id']} (when: {item['when']})")
    lines.append("cross_cutting_rules:")
    if not context.cross_cutting_rules:
        lines.append("  - <none>")
    for item in context.cross_cutting_rules:
        lines.append(f"  - {item['id']} (applies_when: {item['applies_when']})")
    lines.append("active_scoped_rules:")
    for item in context.active_scoped_rules or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("shadow_scoped_rules (preview, non-effective):")
    for item in context.shadow_scoped_rules or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("route_required_skills:")
    for item in context.route_required_skills or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("conditional_skills:")
    if not context.conditional_skills:
        lines.append("  - <none>")
    for item in context.conditional_skills:
        lines.append(f"  - {item['id']} (when: {item['when']})")
    lines.append("declared_effective_rule_ids:")
    for item in context.declared_effective_rule_ids() or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("matched_scope_ids:")
    for item in context.matched_scope_ids or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("semantic_sources:")
    for item in context.semantic_sources or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("machine_sources:")
    for item in context.machine_sources or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("stop_conditions:")
    for item in context.stop_conditions or ["<none>"]:
        lines.append(f"  - {item}")
    lines.append("assets:")
    if not context.assets:
        lines.append("  - <none>")
    for asset in context.assets:
        refs = ";".join(f"{r.category}@{r.origin}" for r in asset.references)
        lines.append(
            f"  - {asset.category}/{asset.id}@{asset.origin} status={asset.status} "
            f"bytes={asset.bytes} sha256={asset.sha256} path={asset.path} refs=[{refs}]"
        )
    summary = context.size_summary()
    lines.append(
        f"size_summary: total_bytes={summary['total_bytes']} "
        f"unique_total_bytes={summary['unique_total_bytes']} "
        f"asset_count={summary['asset_count']} unique_file_count={summary['unique_file_count']}"
    )
    for category, size in summary["by_category_bytes"].items():
        lines.append(f"  by_category {category}: {size}")
    for origin, size in summary["by_origin_bytes"].items():
        lines.append(f"  by_origin {origin}: {size}")
    return "\n".join(lines) + "\n"


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Show deterministic Agent Context (read-only observability)"
    )
    parser.add_argument("--route", required=True, help="Registry task route id")
    parser.add_argument("--phase", required=True, help="Registry phase id")
    parser.add_argument("--changed-path", action="append", default=None,
                        help="repo-relative POSIX changed path (repeatable)")
    parser.add_argument("--changed-path-file", default=None,
                        help="newline-separated repo-relative changed-path file")
    parser.add_argument("--include-shadow", action="store_true",
                        help="show shadow scoped Rules as preview (non-effective)")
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
        changed_paths = _load_changed_paths(args)
    except SystemExit as exc:
        print(str(exc), file=sys.stderr)
        return 1

    context = resolve_agent_context(
        registry,
        route_id=args.route,
        phase=args.phase,
        changed_paths=changed_paths,
        include_shadow=args.include_shadow,
    )

    if args.format == "json":
        try:
            rendered = json.dumps(context.as_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n"
        except (TypeError, ValueError) as exc:
            print(f"[ERROR] serialization failed: {exc}", file=sys.stderr)
            return 1
        sys.stdout.write(rendered)
    else:
        sys.stdout.write(_render_text(context))

    return 1 if context.blocked else 0


if __name__ == "__main__":
    raise SystemExit(main())
