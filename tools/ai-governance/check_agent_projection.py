#!/usr/bin/env python3
"""Fail-closed checker for the AT-04B1 Agent Projection layer.

Runs a frozen 18-item matrix over the real Registry via
``agent_governance.projection.resolve_agent_projection``: default payload
composition, required/conditional/shadow three-layer separation, typed selector
isolation, physical dedupe, selection fail-closed, shadow-bypass fail-closed,
stale-Hash public-chain fail-closed, missing/non-UTF-8 fail-closed, determinism,
volume/hash consistency, and the CLI zero-write property.

Every frozen item has a triggerable failure assertion (no no-op loops). Emits
stable diagnostic codes P001..P018 and returns a non-zero exit code on any
failure. Depends only on the standard library.
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import copy
import hashlib
import json
import subprocess
import sys
from pathlib import Path
from unittest import mock

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

import agent_governance.projection as projection
from agent_governance.diagnostics import Reporter
from agent_governance.projection import (
    KIND_ROOT,
    KIND_RULE,
    KIND_SKILL,
    resolve_agent_projection,
)
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import resolve_repo_path

CLI = SCRIPT_DIR / "show_agent_projection.py"


def _serialize_json(projection) -> str:
    return json.dumps(projection.as_dict(), ensure_ascii=False, sort_keys=True, indent=2) + "\n"


def _snapshot_tree(root: Path) -> dict[str, str]:
    """Return {relative_posix_path: sha256} for every regular file under root."""
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            state[str(path.relative_to(root)).replace("\\", "/")] = (
                hashlib.sha256(path.read_bytes()).hexdigest()
            )
    return state


def _check_frozen_matrix(reporter: Reporter, registry: Registry) -> None:
    root = registry.root

    # Item 1: ui.qml + implement + QML path default projection.
    p = resolve_agent_projection(
        registry, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
    )
    if p.blocked:
        reporter.error("P001", "ui.qml default projection blocked: " + "; ".join(p.diagnostics),
                       ".agents/registry.json")
        return
    ids = {a.id for a in p.required_payload_assets}
    if "root_contract" not in ids:
        reporter.error("P001", "ui.qml default payload missing root contract", ".agents/registry.json")
    for required in ("git-review", "qt-cmake-qml", "security"):
        if required not in ids:
            reporter.error("P001", f"ui.qml default payload missing {required}", ".agents/registry.json")
    # AT-06: only phase-effective required Skills enter the default payload; the
    # remaining declared Skills are deferred (metadata-only) in the implement phase.
    for sid in ("coding",):
        if sid not in ids:
            reporter.error("P001", f"ui.qml default payload missing phase-effective Skill {sid}",
                           ".agents/registry.json")
    for sid in ("atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"):
        if sid in ids:
            reporter.error("P001", f"ui.qml default payload must NOT load deferred Skill {sid}",
                           ".agents/registry.json")

    # Item 2: include_shadow=true must NOT change the required payload at all;
    # shadow scope Rules are previews only. The include_shadow=false projection
    # `p` (item 1) and include_shadow=true projection `ps` must have identical
    # payload assets (path/id/hash/order), payload hash and unique bytes; only
    # shadow_previews may differ (and ps must surface at least one preview).
    ps = resolve_agent_projection(
        registry, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"], include_shadow=True,
    )
    if ps.blocked:
        reporter.error("P002", "ui.qml include_shadow projection blocked: " + "; ".join(ps.diagnostics),
                       ".agents/registry.json")
    else:
        def _payload_key(probe):
            return [
                (a.path, a.id, a.sha256, a.content_order)
                for a in probe.required_payload_assets
            ]
        if _payload_key(p) != _payload_key(ps):
            reporter.error(
                "P002",
                "include_shadow changed the required payload assets (path/id/hash/order)",
                ".agents/registry.json",
            )
        if p.required_payload_text_hash != ps.required_payload_text_hash:
            reporter.error(
                "P002",
                "include_shadow changed required_payload_text_hash",
                ".agents/registry.json",
            )
        if p.required_payload_unique_bytes != ps.required_payload_unique_bytes:
            reporter.error(
                "P002",
                "include_shadow changed required_payload_unique_bytes",
                ".agents/registry.json",
            )
        if not ps.shadow_previews:
            reporter.error(
                "P002",
                "include_shadow produced no shadow previews",
                ".agents/registry.json",
            )

    # Item 3: docs.formal + validate + docs path.
    pd = resolve_agent_projection(
        registry, route_id="docs.formal", phase="validate", changed_paths=["docs/README.md"],
    )
    if pd.blocked:
        reporter.error("P003", "docs.formal projection blocked: " + "; ".join(pd.diagnostics),
                       ".agents/registry.json")
    if "documentation-governance" not in {a.id for a in pd.required_payload_assets}:
        reporter.error("P003", "docs.formal payload missing documentation-governance", ".agents/registry.json")

    # Item 4: code.cpp + implement + src/domain path (shadow-only huayan-project excluded).
    pc = resolve_agent_projection(
        registry, route_id="code.cpp", phase="implement",
        changed_paths=["src/domain/Test.cpp"], include_shadow=True,
    )
    if pc.blocked:
        reporter.error("P004", "code.cpp projection blocked: " + "; ".join(pc.diagnostics),
                       ".agents/registry.json")
    code_ids = {a.id for a in pc.required_payload_assets}
    if "huayan-project" in code_ids:
        reporter.error("P004", "shadow-only huayan-project leaked into code.cpp payload", ".agents/registry.json")
    if "huayan-project" not in {s.id for s in pc.shadow_previews}:
        reporter.error("P004", "code.cpp include_shadow missing huayan-project shadow preview", ".agents/registry.json")

    # Item 5: review.pr + review + no changed path.
    pr = resolve_agent_projection(registry, route_id="review.pr", phase="review", changed_paths=[])
    if pr.blocked:
        reporter.error("P005", "review.pr projection blocked: " + "; ".join(pr.diagnostics),
                       ".agents/registry.json")
    if "code-review" not in {a.id for a in pr.required_payload_assets}:
        reporter.error("P005", "review.pr payload missing code-review Skill", ".agents/registry.json")

    # Item 6: root/required Rule/required Skill content enters payload with correct kind.
    kinds = {a.id: a.kind for a in pr.required_payload_assets}
    if kinds.get("root_contract") != KIND_ROOT:
        reporter.error("P006", "root contract payload kind != root", ".agents/registry.json")
    if kinds.get("git-review") != KIND_RULE:
        reporter.error("P006", "route required Rule payload kind != rule", ".agents/registry.json")
    if kinds.get("code-review") != KIND_SKILL:
        reporter.error("P006", "route required Skill payload kind != skill", ".agents/registry.json")

    # Item 7: unselected conditional candidate must NOT enter default payload.
    for c in pr.conditional_candidates:
        if c.id in {a.id for a in pr.required_payload_assets}:
            reporter.error("P007", f"unselected conditional candidate {c.id} leaked into default payload",
                           ".agents/registry.json")

    # Item 8: explicitly selecting a valid conditional enters payload exactly once.
    ps_sel = resolve_agent_projection(
        registry, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        selected_conditional_skill_ids=["huayan-ui-ux"],
    )
    if ps_sel.blocked:
        reporter.error("P008", "ui.qml selected conditional projection blocked: " + "; ".join(ps_sel.diagnostics),
                       ".agents/registry.json")
    sel_entries = [a for a in ps_sel.required_payload_assets if a.id == "huayan-ui-ux"]
    if len(sel_entries) != 1:
        reporter.error("P008", f"selected huayan-ui-ux must enter payload exactly once, got {len(sel_entries)}",
                       ".agents/registry.json")

    # Item 9: always cross-cutting auto-enters; non-always cross-cutting does not.
    if "autonomous-execution" in {a.id for a in p.required_payload_assets}:
        reporter.error("P009", "non-always cross-cutting autonomous-execution auto-entered default payload",
                       ".agents/registry.json")

    # Item 10: unknown/not-applicable conditional selection fails closed.
    for kwargs in (
        {"selected_conditional_rule_ids": ["no-such-rule"]},
        {"selected_conditional_skill_ids": ["no-such-skill"]},
    ):
        bad = resolve_agent_projection(
            registry, route_id="ui.qml", phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"], **kwargs,
        )
        if not bad.blocked or not bad.diagnostics:
            reporter.error("P010", f"unknown conditional selection did not fail closed: {kwargs}",
                           ".agents/registry.json")

    # Item 11: typed selector isolation (a Skill is not a --select-rule target).
    wrong = resolve_agent_projection(
        registry, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        selected_conditional_rule_ids=["huayan-ui-ux"],  # huayan-ui-ux is a Skill
    )
    if not wrong.blocked:
        reporter.error("P011", "typed selector isolation broken: --select-rule selected a Skill",
                       ".agents/registry.json")
    # a cross-cutting selector must not select a route conditional Rule.
    wrong2 = resolve_agent_projection(
        registry, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
        selected_cross_cutting_rule_ids=["security"],
    )
    if not wrong2.blocked:
        reporter.error("P011", "typed selector isolation broken: --select-cross-cutting selected a route conditional Rule",
                       ".agents/registry.json")

    # Item 12: shadow selection bypass fails closed (explicit shadow deny).
    bypass = resolve_agent_projection(
        registry, route_id="code.cpp", phase="implement",
        changed_paths=["src/domain/Test.cpp"], include_shadow=True,
        selected_conditional_rule_ids=["huayan-project"],
    )
    if not bypass.blocked:
        reporter.error("P012", "shadow-bypass selection did not fail closed", ".agents/registry.json")
    if not bypass.diagnostics:
        reporter.error("P012", "shadow-bypass selection produced no stable diagnostics", ".agents/registry.json")

    # Item 13: physical path dedupe + all references preserved (governance route).
    pg = resolve_agent_projection(
        registry, route_id="governance.agent-assets", phase="implement",
        changed_paths=[".agents/registry.json"], include_shadow=True,
    )
    if pg.blocked:
        reporter.error("P013", "governance projection blocked: " + "; ".join(pg.diagnostics),
                       ".agents/registry.json")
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
        if "governance.agent-assets" not in {r.origin for r in git_review.references}:
            reporter.error("P013", "git-review missing route origin in references", ".agents/registry.json")

    # Item 14: stale Hash -> public resolver fails closed (public chain, not just
    # helper). Simulates a concurrent writer entirely in memory (never modifies
    # real repository files): the re-read computes a Hash that no longer matches
    # the Context Hash, so _read_payload_bytes must signal stale and the public
    # resolver must block.
    def racing_read(reg, context, *, asset_id, path_value, expected_sha256, diagnostics):
        try:
            resolved = resolve_repo_path(reg.root, path_value)
            raw = resolved.read_bytes()
        except (OSError, ValueError):
            return None
        modified = raw + b"\n# checker-concurrent-writer-race\n"
        actual = hashlib.sha256(modified).hexdigest()
        if actual != expected_sha256:
            diagnostics.append(
                f"stale Hash for payload asset: {asset_id} ({path_value}) "
                f"context={expected_sha256} re-read={actual}"
            )
            return None
        return raw

    with mock.patch.object(projection, "_read_payload_bytes", side_effect=racing_read):
        race = resolve_agent_projection(
            registry, route_id="ui.qml", phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"],
        )
    if not race.blocked:
        reporter.error("P014", "public resolver did not fail closed on stale Hash", ".agents/registry.json")
    if not any("stale Hash" in d for d in race.diagnostics):
        reporter.error("P014", "public resolver produced no stable stale-Hash diagnostic", ".agents/registry.json")

    # Item 15: missing / non-UTF-8 / non-executable-status asset fails closed
    # through the public resolver.
    for mode in ("missing", "non-utf8"):
        def broken_read(reg, context, *, asset_id, path_value, expected_sha256, diagnostics):
            if mode == "missing":
                diagnostics.append(f"projection payload asset missing or not a file: {asset_id}: {path_value}")
            else:
                diagnostics.append(f"projection payload asset not valid UTF-8: {asset_id}")
            return None

        with mock.patch.object(projection, "_read_payload_bytes", side_effect=broken_read):
            p15 = resolve_agent_projection(
                registry, route_id="ui.qml", phase="implement",
                changed_paths=["apps/designer/qml/Test.qml"],
            )
        if not p15.blocked or not p15.diagnostics:
            reporter.error("P015", f"public resolver did not fail closed on {mode} asset", ".agents/registry.json")

    # R3: non-executable lifecycle status fails closed through the public
    # resolver. Build an in-memory Registry via copy.deepcopy (never touching
    # real repository files), set a ui.qml route required Rule to a status that
    # is not usable, and assert resolve_agent_projection() blocks with a
    # "status not usable" diagnostic.
    mutated = copy.deepcopy(registry.data)
    for rule in mutated.get("rules", []):
        if isinstance(rule, dict) and rule.get("id") == "git-review":
            rule["status"] = "needs-review"  # not in EXECUTABLE_RULE_STATUSES
    in_memory = Registry(root=registry.root, data=mutated)
    p15b = resolve_agent_projection(
        in_memory, route_id="ui.qml", phase="implement",
        changed_paths=["apps/designer/qml/Test.qml"],
    )
    if not p15b.blocked:
        reporter.error("P015", "public resolver did not fail closed on non-executable status", ".agents/registry.json")
    if not any("status not usable" in d for d in p15b.diagnostics):
        reporter.error("P015", "non-executable status produced no 'status not usable' diagnostic",
                       ".agents/registry.json")

    # Item 16: determinism -> identical inputs produce byte-identical JSON and content.
    ref_json: str | None = None
    ref_content: str | None = None
    for _ in range(2):
        probe = resolve_agent_projection(
            registry, route_id="ui.qml", phase="implement",
            changed_paths=["apps/designer/qml/Test.qml"], include_shadow=True,
            selected_conditional_skill_ids=["huayan-ui-ux"],
        )
        rendered = _serialize_json(probe)
        content = probe.emit_content()
        if ref_json is None:
            ref_json, ref_content = rendered, content
        elif rendered != ref_json or content != ref_content:
            reporter.error("P016", "Projection not byte-identical across identical inputs", ".agents/registry.json")
            break

    # Item 17: required_payload_unique_bytes equals actual unique payload asset bytes sum,
    #           and default JSON carries no content.
    for probe in (p, ps, pr):
        asset_bytes = sum(a.bytes for a in probe.required_payload_assets)
        if probe.required_payload_unique_bytes != asset_bytes:
            reporter.error("P017",
                           f"required_payload_unique_bytes={probe.required_payload_unique_bytes} != {asset_bytes}",
                           ".agents/registry.json")
    default_json = _serialize_json(p)
    parsed = json.loads(default_json)
    for asset in parsed["required_payload_assets"]:
        for forbidden in ("content", "body", "text"):
            if forbidden in asset:
                reporter.error("P017", f"default JSON leaked content field in asset {asset.get('id')}",
                               ".agents/registry.json")
    if "emitted_content" in parsed:
        reporter.error("P017", "default JSON unexpectedly carried emitted_content", ".agents/registry.json")

    # Item 18: CLI subprocess (bytecode-disabled) creates/modifies zero files and
    #           emits a parseable JSON with consistent emitted-content hash.
    # Snapshot only the trees the CLI could plausibly write (tool scripts,
    # governance assets, root contract); never the whole repo or .git.
    snapshot_roots = [
        root / "tools" / "ai-governance",
        root / ".agents",
        root / "AGENTS.md",
    ]
    before: dict[str, str] = {}
    for snap_root in snapshot_roots:
        if snap_root.is_file():
            before[str(snap_root)] = hashlib.sha256(snap_root.read_bytes()).hexdigest()
        elif snap_root.is_dir():
            for key, val in _snapshot_tree(snap_root).items():
                before[str(snap_root) + "/" + key] = val
    sub = subprocess.run(
        [sys.executable, "-B", str(CLI), "--repo-root", str(root),
         "--route", "ui.qml", "--phase", "implement",
         "--changed-path", "apps/designer/qml/Test.qml",
         "--emit-content", "--format", "json"],
        capture_output=True,
    )
    if sub.returncode != 0:
        reporter.error("P018", f"CLI subprocess failed: {sub.stderr.decode('utf-8', 'replace')}", str(CLI))
    else:
        try:
            data = json.loads(sub.stdout.decode("utf-8"))
            ec = data["emitted_content"]
        except (json.JSONDecodeError, KeyError, UnicodeDecodeError) as exc:
            reporter.error("P018", f"CLI JSON not parseable or missing emitted_content: {exc}", str(CLI))
        else:
            if hashlib.sha256(ec.encode("utf-8")).hexdigest() != data["required_payload_text_hash"]:
                reporter.error("P018", "CLI emitted-content hash does not match metadata", str(CLI))
    after: dict[str, str] = {}
    for snap_root in snapshot_roots:
        if snap_root.is_file():
            after[str(snap_root)] = hashlib.sha256(snap_root.read_bytes()).hexdigest()
        elif snap_root.is_dir():
            for key, val in _snapshot_tree(snap_root).items():
                after[str(snap_root) + "/" + key] = val
    if before != after:
        reporter.error("P018", "CLI created or modified repository files", str(CLI))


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
