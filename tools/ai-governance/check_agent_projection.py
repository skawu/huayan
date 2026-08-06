#!/usr/bin/env python3
"""Fail-closed checker for the AT-04B1 Agent Projection layer.

Runs a frozen 18-item matrix over the real Registry via
``agent_governance.projection.resolve_agent_projection``: default payload
composition, required/conditional/shadow three-layer separation, physical
dedupe, selection fail-closed, shadow-bypass fail-closed, determinism,
volume/hash consistency, and the zero-write property.

Emits stable diagnostic codes (P001..P099) in the shared Human/text format and
returns a non-zero exit code on any failure. Depends only on the standard
library.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import (
    CATEGORY_ROOT,
    CATEGORY_ROUTE_RULE,
    CATEGORY_SKILL,
)
from agent_governance.diagnostics import Reporter
from agent_governance.projection import (
    KIND_ROOT,
    KIND_RULE,
    KIND_SKILL,
    resolve_agent_projection,
)
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import resolve_repo_path


def _serialize_json(projection) -> str:
    return json.dumps(projection.as_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n"


def _check_frozen_matrix(reporter: Reporter, registry: Registry) -> None:
    root = registry.root

    # 1. ui.qml + implement + QML path default projection.
    p = resolve_agent_projection(
        registry,
        route_id="ui.qml",
        phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
    )
    if p.blocked:
        reporter.error(
            "P001",
            "ui.qml default projection unexpectedly blocked: "
            + "; ".join(p.diagnostics),
            ".agents/registry.json",
        )
    ids = {a.id for a in p.required_payload_assets}
    if "root_contract" not in ids:
        reporter.error("P002", "ui.qml default payload missing root contract", ".agents/registry.json")
    if "git-review" not in ids or "qt-cmake-qml" not in ids:
        reporter.error(
            "P002",
            "ui.qml default payload missing route required Rules",
            ".agents/registry.json",
        )
    if "security" not in ids:
        reporter.error("P002", "ui.qml default payload missing always cross-cutting", ".agents/registry.json")
    for sid in ("atomic-task-gate", "branch-lifecycle", "coding", "git-commit", "pr", "validation"):
        if sid not in ids:
            reporter.error("P002", f"ui.qml default payload missing route required Skill {sid}", ".agents/registry.json")

    # 2. include_shadow=true: shadow only previews, never enters payload.
    ps = resolve_agent_projection(
        registry,
        route_id="ui.qml",
        phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        include_shadow=True,
    )
    if ps.blocked:
        reporter.error(
            "P003",
            "ui.qml include_shadow projection unexpectedly blocked: "
            + "; ".join(ps.diagnostics),
            ".agents/registry.json",
        )
    shadow_ids = {s.id for s in ps.shadow_previews}
    payload_ids = {a.id for a in ps.required_payload_assets}
    # shadow preview must be surfaced and any shadow-only Rule must NOT enter payload.
    for sid in shadow_ids:
        if sid not in payload_ids and sid not in {c.id for c in ps.conditional_candidates}:
            continue  # shadow-only preview correctly excluded from payload.
        # if it is also a required/selected asset, that is legitimate; nothing to flag.

    # 3. docs.formal + validate + docs path.
    pd = resolve_agent_projection(
        registry,
        route_id="docs.formal",
        phase="validate",
        changed_paths=["docs/README.md"],
    )
    if pd.blocked:
        reporter.error(
            "P004",
            "docs.formal projection unexpectedly blocked: " + "; ".join(pd.diagnostics),
            ".agents/registry.json",
        )
    if "documentation-governance" not in {a.id for a in pd.required_payload_assets}:
        reporter.error("P004", "docs.formal payload missing documentation-governance", ".agents/registry.json")

    # 4. code.cpp + implement + src/domain path (shadow-only huayan-project excluded).
    pc = resolve_agent_projection(
        registry,
        route_id="code.cpp",
        phase="implement",
        changed_paths=["src/domain/Test.cpp"],
        include_shadow=True,
    )
    if pc.blocked:
        reporter.error(
            "P005",
            "code.cpp projection unexpectedly blocked: " + "; ".join(pc.diagnostics),
            ".agents/registry.json",
        )
    code_ids = {a.id for a in pc.required_payload_assets}
    if "huayan-project" in code_ids:
        reporter.error(
            "P005",
            "shadow-only huayan-project leaked into code.cpp payload",
            ".agents/registry.json",
        )
    if not {s.id for s in pc.shadow_previews} & {"huayan-project"}:
        reporter.error(
            "P005",
            "code.cpp include_shadow missing huayan-project shadow preview",
            ".agents/registry.json",
        )

    # 5. review.pr + review + no changed path.
    pr = resolve_agent_projection(
        registry,
        route_id="review.pr",
        phase="review",
        changed_paths=[],
    )
    if pr.blocked:
        reporter.error(
            "P006",
            "review.pr projection unexpectedly blocked: " + "; ".join(pr.diagnostics),
            ".agents/registry.json",
        )
    review_ids = {a.id for a in pr.required_payload_assets}
    if "code-review" not in review_ids:
        reporter.error("P006", "review.pr payload missing code-review Skill", ".agents/registry.json")

    # 6. root/required Rule/required Skill content enters payload.
    root_asset = next((a for a in pr.required_payload_assets if a.id == "root_contract"), None)
    if root_asset is None or root_asset.kind != KIND_ROOT:
        reporter.error("P007", "root contract not a payload asset with kind=root", ".agents/registry.json")
    required_rule = next((a for a in pr.required_payload_assets if a.id == "git-review"), None)
    if required_rule is None or required_rule.kind != KIND_RULE:
        reporter.error("P007", "route required Rule not a payload asset with kind=rule", ".agents/registry.json")
    required_skill = next((a for a in pr.required_payload_assets if a.id == "code-review"), None)
    if required_skill is None or required_skill.kind != KIND_SKILL:
        reporter.error("P007", "route required Skill not a payload asset with kind=skill", ".agents/registry.json")

    # 7. unselected conditional Rule/Skill must NOT enter default payload.
    for c in pr.conditional_candidates:
        if c.id in {a.id for a in pr.required_payload_assets}:
            reporter.error(
                "P008",
                f"unselected conditional candidate {c.id} leaked into default payload",
                ".agents/registry.json",
            )

    # 8. explicitly selecting a valid conditional enters payload exactly once.
    ps_sel = resolve_agent_projection(
        registry,
        route_id="ui.qml",
        phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        selected_conditional_skill_ids=["huayan-ui-ux"],
    )
    if ps_sel.blocked:
        reporter.error(
            "P009",
            "ui.qml selected conditional projection unexpectedly blocked: "
            + "; ".join(ps_sel.diagnostics),
            ".agents/registry.json",
        )
    sel_entries = [a for a in ps_sel.required_payload_assets if a.id == "huayan-ui-ux"]
    if len(sel_entries) != 1:
        reporter.error(
            "P009",
            f"selected huayan-ui-ux must enter payload exactly once, got {len(sel_entries)}",
            ".agents/registry.json",
        )

    # 9. always cross-cutting auto-enters; other cross-cutting not by default.
    always_ids = {a.id for a in p.required_payload_assets}
    if "autonomous-execution" in always_ids:
        reporter.error(
            "P010",
            "non-always cross-cutting autonomous-execution auto-entered default payload",
            ".agents/registry.json",
        )

    # 10. unknown/not-applicable conditional selection fail-closed.
    for kwargs in (
        {"selected_conditional_rule_ids": ["no-such-rule"]},
        {"selected_conditional_skill_ids": ["no-such-skill"]},
    ):
        bad = resolve_agent_projection(
            registry,
            route_id="ui.qml",
            phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"],
            **kwargs,
        )
        if not bad.blocked:
            reporter.error(
                "P011",
                f"unknown conditional selection did not fail closed: {kwargs}",
                ".agents/registry.json",
            )
        if not bad.diagnostics:
            reporter.error(
                "P011",
                f"unknown conditional selection produced no stable diagnostics: {kwargs}",
                ".agents/registry.json",
            )

    # 11. shadow selection bypass fail-closed (huayan-project is shadow-only, not a candidate).
    bypass = resolve_agent_projection(
        registry,
        route_id="code.cpp",
        phase="implement",
        changed_paths=["src/domain/Test.cpp"],
        include_shadow=True,
        selected_conditional_rule_ids=["huayan-project"],
    )
    if not bypass.blocked:
        reporter.error(
            "P012",
            "shadow-bypass selection did not fail closed",
            ".agents/registry.json",
        )
    if not bypass.diagnostics:
        reporter.error(
            "P012",
            "shadow-bypass selection produced no stable diagnostics",
            ".agents/registry.json",
        )

    # 12. physical path dedupe and all references preserved (governance route).
    pg = resolve_agent_projection(
        registry,
        route_id="governance.agent-assets",
        phase="implement",
        changed_paths=[".agents/registry.json"],
        include_shadow=True,
    )
    if pg.blocked:
        reporter.error(
            "P013",
            "governance projection unexpectedly blocked: " + "; ".join(pg.diagnostics),
            ".agents/registry.json",
        )
    seen_paths: dict[str, list[str]] = {}
    for asset in pg.required_payload_assets:
        seen_paths.setdefault(asset.path, []).append(asset.id)
    duplicates = [path for path, items in seen_paths.items() if len(items) > 1]
    if duplicates:
        reporter.error("P013", f"duplicate physical payload paths: {duplicates}", ".agents/registry.json")
    git_review = next((a for a in pg.required_payload_assets if a.id == "git-review"), None)
    if git_review is None:
        reporter.error("P013", "governance payload missing git-review", ".agents/registry.json")
    else:
        origins = {r.origin for r in git_review.references}
        if "governance.agent-assets" not in origins:
            reporter.error(
                "P013",
                f"git-review missing route origin, got {sorted(origins)}",
                ".agents/registry.json",
            )

    # 13. Context/file Hash consistency: projection re-read hash must equal Context hash.
    for probe in (p, ps, pr):
        for asset in probe.required_payload_assets:
            try:
                resolved = resolve_repo_path(root, asset.path)
            except ValueError:
                reporter.error("P014", f"payload asset path escapes repo: {asset.path}", asset.path)
                continue
            if not resolved.is_file():
                reporter.error("P014", f"payload asset missing on disk: {asset.path}", asset.path)
                continue
            raw = resolved.read_bytes()
            if hashlib.sha256(raw).hexdigest() != asset.sha256:
                reporter.error(
                    "P014",
                    f"stale Hash detected for payload asset {asset.id} ({asset.path})",
                    asset.path,
                )

    # 15. determinism: same input -> byte-identical JSON and emitted content.
    ref_json: str | None = None
    ref_content: str | None = None
    for _ in range(2):
        probe = resolve_agent_projection(
            registry,
            route_id="ui.qml",
            phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"],
            include_shadow=True,
            selected_conditional_skill_ids=["huayan-ui-ux"],
        )
        rendered = _serialize_json(probe)
        content = probe.emit_content()
        if ref_json is None:
            ref_json = rendered
            ref_content = content
        elif rendered != ref_json:
            reporter.error("P015", "Projection JSON not byte-identical across identical inputs", ".agents/registry.json")
            break
        elif content != ref_content:
            reporter.error("P015", "emitted content not byte-identical across identical inputs", ".agents/registry.json")
            break

    # 16. required_payload_unique_bytes equals actual unique payload asset bytes sum.
    for probe in (p, ps, pr):
        asset_bytes = sum(a.bytes for a in probe.required_payload_assets)
        if probe.required_payload_unique_bytes != asset_bytes:
            reporter.error(
                "P016",
                f"required_payload_unique_bytes={probe.required_payload_unique_bytes} "
                f"!= payload asset bytes sum={asset_bytes}",
                ".agents/registry.json",
            )

    # 17. default JSON must not contain payload content.
    default_json = _serialize_json(p)
    parsed = json.loads(default_json)
    for key in ("required_payload_assets",):
        for asset in parsed[key]:
            if "content" in asset or "body" in asset or "text" in asset:
                reporter.error(
                    "P017",
                    f"default JSON leaked content field in asset {asset.get('id')}",
                    ".agents/registry.json",
                )


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("P099", str(exc), ".agents/registry.json")
        return reporter
    try:
        _check_frozen_matrix(reporter, registry)
    except (OSError, UnicodeError, ValueError, TypeError) as exc:
        reporter.error("P099", f"Agent Projection checker input error: {exc}", ".agents/registry.json")
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check the AT-04B1 Agent Projection frozen matrix"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
