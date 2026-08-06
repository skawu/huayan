#!/usr/bin/env python3
"""Fail-closed checker for the AT-04A Agent Context observability layer.

Runs a frozen matrix over the real Registry via
``agent_governance.context.resolve_agent_context``: five positive scenarios,
shadow default/preview separation, unknown Route/Phase/invalid-path fail-closed,
deterministic serialization, and size-summary/asset-bytes consistency.

Emits stable diagnostic codes in the shared Human/text and machine formats and
returns a non-zero exit code on any failure. Depends only on the standard library.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import resolve_agent_context
from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text


#: Frozen matrix: (route_id, phase, changed_paths, include_shadow).
MATRIX_POSITIVE = [
    ("governance.agent-assets", "implement", [".agents/registry.json"], False),
    ("ui.qml", "implement", ["apps/designer/qml/Test.qml"], False),
    ("docs.formal", "validate", ["docs/README.md"], False),
    ("review.pr", "review", [], False),
    ("code.cpp", "implement", ["src/domain/Test.cpp"], False),
]

MATRIX_NEGATIVE = [
    ("no-such-route", "implement", ["apps/designer/qml/Test.qml"], False),
    ("ui.qml", "no-such-phase", ["apps/designer/qml/Test.qml"], False),
    ("ui.qml", "implement", ["a\\b"], False),
]


def _serialize_json(context) -> str:
    return json.dumps(context.as_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n"


def _check_frozen_matrix(reporter: Reporter, registry: Registry) -> None:
    for index, (route_id, phase, changed_paths, include_shadow) in enumerate(MATRIX_POSITIVE, start=1):
        context = resolve_agent_context(
            registry,
            route_id=route_id,
            phase=phase,
            changed_paths=changed_paths,
            include_shadow=include_shadow,
        )
        if context.blocked:
            reporter.error(
                "C001",
                f"frozen positive matrix [{index}] unexpectedly blocked: "
                f"{route_id}/{phase}: {'; '.join(context.diagnostics)}",
                ".agents/registry.json",
            )

    # 6. default must not expose shadow previews.
    for route_id, phase, changed_paths, _ in MATRIX_POSITIVE:
        context = resolve_agent_context(
            registry,
            route_id=route_id,
            phase=phase,
            changed_paths=changed_paths,
            include_shadow=False,
        )
        if context.shadow_scoped_rules:
            reporter.error(
                "C002",
                f"default (no --include-shadow) exposed shadow preview: {route_id}/{phase}",
                ".agents/registry.json",
            )

    # 7. include_shadow correctly surfaces shadow previews for a QML implement task.
    shadow_ctx = resolve_agent_context(
        registry,
        route_id="ui.qml",
        phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        include_shadow=True,
    )
    # The qt-qml scope (shadow) must be matched and exposed as preview.
    if not shadow_ctx.shadow_scoped_rules:
        reporter.error(
            "C003",
            "include_shadow did not surface the shadow qt-qml scope preview",
            ".agents/registry.json",
        )
    # A shadow Rule may also legitimately be a Route required Rule (then it is
    # effective via the Route). It must NOT be declared effective purely from a
    # shadow scope. Check the net shadow-only contribution.
    effective = set(shadow_ctx.declared_effective_rule_ids())
    route_and_active = set(shadow_ctx.route_required_rules) | set(shadow_ctx.active_scoped_rules)
    for rule_id in shadow_ctx.shadow_scoped_rules:
        if rule_id in effective and rule_id not in route_and_active:
            reporter.error(
                "C004",
                f"shadow-only Rule leaked into declared_effective_rule_ids: {rule_id}",
                ".agents/registry.json",
            )

    # 8. unknown Route / Phase / invalid path must fail closed.
    for route_id, phase, changed_paths, include_shadow in MATRIX_NEGATIVE:
        context = resolve_agent_context(
            registry,
            route_id=route_id,
            phase=phase,
            changed_paths=changed_paths,
            include_shadow=include_shadow,
        )
        if not context.blocked:
            reporter.error(
                "C005",
                f"negative matrix entry did not fail closed: {route_id}/{phase}/{changed_paths}",
                ".agents/registry.json",
            )
        if not context.diagnostics:
            reporter.error(
                "C006",
                f"negative matrix entry produced no stable diagnostics: {route_id}/{phase}/{changed_paths}",
                ".agents/registry.json",
            )

    # 9. same input -> byte-identical JSON output (determinism).
    reference: str | None = None
    for _ in range(2):
        ctx = resolve_agent_context(
            registry,
            route_id="ui.qml",
            phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"],
            include_shadow=True,
        )
        rendered = _serialize_json(ctx)
        if reference is None:
            reference = rendered
        elif rendered != reference:
            reporter.error(
                "C007",
                "JSON output not byte-identical across identical inputs",
                ".agents/registry.json",
            )
            break

    # 10. size summary total equals the sum of listed asset bytes.
    ctx = resolve_agent_context(
        registry,
        route_id="ui.qml",
        phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        include_shadow=True,
    )
    summary = ctx.size_summary()
    asset_bytes = sum(asset.bytes for asset in ctx.assets)
    if summary["total_bytes"] != asset_bytes:
        reporter.error(
            "C008",
            f"size_summary total_bytes={summary['total_bytes']} != asset bytes sum={asset_bytes}",
            ".agents/registry.json",
        )


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("C001", str(exc), ".agents/registry.json")
        return reporter
    try:
        _check_frozen_matrix(reporter, registry)
    except (OSError, UnicodeError, ValueError, TypeError) as exc:
        reporter.error("C099", f"Agent Context checker input error: {exc}", ".agents/registry.json")
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check the AT-04A Agent Context frozen matrix"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
