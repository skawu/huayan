#!/usr/bin/env python3
"""Tool-neutral CLI to render a Projection into a registered OpenCode adapter target.

Renders the frozen ``AgentProjection`` (AT-04B1) through a template registered
in the ``projection_adapters`` region of ``.agents/adapters/manifest.json``.

Modes (mutually exclusive):
  --stdout  print the complete rendered target to stdout (default; no file write)
  --check   classify the manifest-fixed target; non-zero on missing/stale/
            unmanaged/foreign-marker/blocked; no file write
  --write   atomically write only the manifest-fixed target (explicit operation)

The CLI never accepts an arbitrary --target/--template, Shell command or URL.
It never runs Git, never enables the Adapter by default, and is offline.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

# I5: read-only/dry-run CLI: never create __pycache__ bytecode.
sys.dont_write_bytecode = True

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.adapter_render import (
    atomic_write_target,
    classify_target,
    render_agent_adapter,
)
from agent_governance.registry import Registry, RegistryError


def _render_stdout(result) -> int:
    if result.blocked:
        print("[BLOCKED] " + "; ".join(result.diagnostics), file=sys.stderr)
        return 1
    # Emit the exact rendered bytes (binary) so stdout is byte-identical to the
    # --write target regardless of the host OS text-mode newline translation.
    sys.stdout.buffer.write(result.rendered_text().encode("utf-8"))
    sys.stdout.buffer.flush()
    return 0


def _render_check(registry, args: argparse.Namespace) -> int:
    status, detail = classify_target(registry, args.result)
    print(f"[{status.upper()}] {args.adapter}: {detail}")
    if status in {"blocked", "missing", "stale", "unmanaged", "foreign-marker"}:
        return 1
    return 0


def main() -> int:
    try:
        sys.stdout.reconfigure(encoding="utf-8")
        sys.stderr.reconfigure(encoding="utf-8")
    except (AttributeError, OSError, ValueError):
        pass

    parser = argparse.ArgumentParser(
        description="Render Projection into a registered OpenCode adapter target"
    )
    parser.add_argument("--adapter", required=True, help="registered projection adapter id")
    parser.add_argument("--route", required=True, help="Registry task route id")
    parser.add_argument("--phase", required=True, help="Registry phase id")
    parser.add_argument("--changed-path", action="append", default=None,
                        help="repo-relative POSIX changed path (repeatable)")
    parser.add_argument("--include-shadow", action="store_true",
                        help="surface shadow scope Rules as preview metadata only")
    parser.add_argument("--select-rule", action="append", default=None,
                        help="explicitly select a route conditional Rule id (repeatable)")
    parser.add_argument("--select-skill", action="append", default=None,
                        help="explicitly select a conditional Skill id (repeatable)")
    parser.add_argument("--select-cross-cutting", action="append", default=None,
                        help="explicitly select a non-always cross-cutting Rule id (repeatable)")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--stdout", action="store_true",
                      help="print the complete rendered target to stdout (default; no file write)")
    mode.add_argument("--check", action="store_true",
                      help="classify the manifest-fixed target; non-zero on drift; no file write")
    mode.add_argument("--write", action="store_true",
                      help="atomically write only the manifest-fixed target (explicit)")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()

    root = args.repo_root.resolve()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        print(f"[ERROR] registry load failed: {exc}", file=sys.stderr)
        return 1

    try:
        result = render_agent_adapter(
            registry,
            adapter_id=args.adapter,
            route_id=args.route,
            phase=args.phase,
            changed_paths=list(args.changed_path or []),
            include_shadow=args.include_shadow,
            selected_conditional_rule_ids=list(args.select_rule or []),
            selected_conditional_skill_ids=list(args.select_skill or []),
            selected_cross_cutting_rule_ids=list(args.select_cross_cutting or []),
        )
    except (TypeError, ValueError) as exc:
        print(f"[ERROR] adapter render failed: {exc}", file=sys.stderr)
        return 1

    if args.write:
        ok, message = atomic_write_target(registry, result)
        # B5: report the actual action — CURRENT when already current, WRITTEN
        # when bytes were replaced, BLOCKED on fail-closed refusal.
        if not ok:
            label = "BLOCKED"
        elif message.startswith("CURRENT"):
            label = "CURRENT"
        else:
            label = "WRITTEN"
        print(f"[{label}] {args.adapter}: {message}")
        return 0 if ok else 1

    if args.check:
        args.result = result
        return _render_check(registry, args)

    # default --stdout
    return _render_stdout(result)


if __name__ == "__main__":
    raise SystemExit(main())
