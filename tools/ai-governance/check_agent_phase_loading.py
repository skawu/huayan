#!/usr/bin/env python3
"""AT-06 phase-aware Skill loading checker (Issue #1298).

Validates the frozen 24-item matrix that governs the deterministic Route x Phase
Skill loading plan. It is read-only and tool-neutral: it never writes, never
compiles bytecode (run with ``python -B``), never emits tool-private targets,
and only reads canonical files through the shared resolver APIs. All phase
rules come from ``agent_governance.registry.resolve_phase_skill_plan()`` and
``validate_registry`` -- this checker never re-implements them.

Run:
  python -B tools/ai-governance/check_agent_phase_loading.py
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import resolve_agent_context, CONTEXT_SCHEMA_VERSION
from agent_governance.diagnostics import Reporter
from agent_governance.projection import (
    PROJECTION_SCHEMA_VERSION,
    resolve_agent_projection,
)
from agent_governance.registry import (
    FROZEN_CONDITIONAL_PHASES,
    FROZEN_PHASE_SKILLS,
    PHASE_ENUM,
    Registry,
    RegistryError,
    resolve_phase_skill_plan,
    validate_registry,
)

# Eight AT-05 representative scenarios (frozen) used for payload comparisons.
# route, phase, changed-path sample
AT05_SCENARIOS = [
    ("governance.agent-assets", "implement", "AGENTS.md"),
    ("code.cpp", "implement", "apps/designer/src/main.cpp"),
    ("ui.qml", "implement", "apps/designer/qml/Test.qml"),
    ("build.cmake", "validate", "cmake/HuayanMacros.cmake"),
    ("docs.formal", "validate", "docs/README.md"),
    ("architecture.design", "plan", "docs/adr/HY-013.md"),
    ("review.pr", "review", ".agents/README.md"),
    ("release.delivery", "deliver", "deploy/values.yaml"),
]

# Five representative scenarios with AT-05 vs AT-06 payload comparison.
AT05_VS_AT06_SCENARIOS = [
    ("code.cpp", "implement", "apps/designer/src/main.cpp"),
    ("ui.qml", "validate", "apps/designer/qml/Test.qml"),
    ("docs.formal", "implement", "docs/README.md"),
    ("architecture.design", "plan", "docs/adr/HY-013.md"),
    ("release.delivery", "deliver", "deploy/values.yaml"),
]


def _check_registry_schema(reporter: Reporter, registry: Registry) -> None:
    """Matrix 1: Registry schema v4 validates cleanly."""
    errors = [d for d in validate_registry(registry) if d.severity == "ERROR"]
    for item in errors:
        reporter.error("P001", f"registry v4 validation: {item.code} {item.message}", ".agents/registry.json")


def _check_phase_keys(reporter: Reporter, registry: Registry) -> None:
    """Matrix 2: all 8 routes have all 7 phase keys in fixed order."""
    for route_id, route in registry.by_id("task_routes").items():
        phase_skills = route.get("phase_skills")
        if not isinstance(phase_skills, dict):
            reporter.error("P002", f"{route_id}.phase_skills missing/not object", ".agents/registry.json")
            continue
        if list(phase_skills) != list(PHASE_ENUM):
            reporter.error(
                "P003",
                f"{route_id}.phase_skills keys not exactly {list(PHASE_ENUM)}: {list(phase_skills)}",
                ".agents/registry.json",
            )


def _check_phase_skills_valid(reporter: Reporter, registry: Registry) -> None:
    """Matrix 3: phase_skills ids valid, no dupes per phase, each default <= 2."""
    skills = registry.by_id("skills")
    for route_id, route in registry.by_id("task_routes").items():
        phase_skills = route.get("phase_skills")
        if not isinstance(phase_skills, dict):
            continue
        for phase in PHASE_ENUM:
            window = phase_skills.get(phase)
            if not isinstance(window, list):
                reporter.error("P004", f"{route_id}.phase_skills[{phase}] not a list", ".agents/registry.json")
                continue
            if len(window) != len(set(window)):
                reporter.error("P005", f"{route_id}.phase_skills[{phase}] duplicate skill id", ".agents/registry.json")
            for skill_id in window:
                if not isinstance(skill_id, str) or not skill_id:
                    reporter.error("P004", f"{route_id}.phase_skills[{phase}] non-text id", ".agents/registry.json")
                    continue
                if skill_id not in skills:
                    reporter.error("P004", f"{route_id}.phase_skills unknown Skill: {skill_id}", ".agents/registry.json")
            if len(window) > 2:
                reporter.error("P006", f"{route_id} phase '{phase}' default body count {len(window)} > 2", ".agents/registry.json")


def _check_phase_union(reporter: Reporter, registry: Registry) -> None:
    """Matrix 4: each route phase_skills union == route.skills set."""
    for route_id, route in registry.by_id("task_routes").items():
        declared = {s for s in route.get("skills", []) if isinstance(s, str)}
        union: set[str] = set()
        phase_skills = route.get("phase_skills")
        if isinstance(phase_skills, dict):
            for phase in PHASE_ENUM:
                window = phase_skills.get(phase)
                if isinstance(window, list):
                    union.update(s for s in window if isinstance(s, str))
        if union != declared:
            reporter.error(
                "P007",
                f"{route_id} phase_skills union != skills: missing={sorted(declared - union)} "
                f"extra={sorted(union - declared)}",
                ".agents/registry.json",
            )


def _check_conditional_skills(reporter: Reporter, registry: Registry) -> None:
    """Matrix 5: conditional Skill phases valid, no overlap with required Skills."""
    for route_id, route in registry.by_id("task_routes").items():
        declared = {s for s in route.get("skills", []) if isinstance(s, str)}
        for cond in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            if not isinstance(cond, dict):
                continue
            skill_id = cond.get("id")
            if not isinstance(skill_id, str) or not skill_id:
                continue
            if skill_id in declared:
                reporter.error("P008", f"conditional Skill also required on route: {route_id}.{skill_id}", ".agents/registry.json")
            phases = cond.get("phases")
            if not isinstance(phases, list) or not phases:
                reporter.error("P009", f"{route_id}.{skill_id}.phases missing/empty", ".agents/registry.json")
                continue
            if len(phases) != len(set(phases)):
                reporter.error("P009", f"{route_id}.{skill_id}.phases duplicate", ".agents/registry.json")
            if any(p not in PHASE_ENUM for p in phases):
                reporter.error("P009", f"{route_id}.{skill_id}.phases has unknown phase", ".agents/registry.json")


def _check_frozen_mappings(reporter: Reporter, registry: Registry) -> None:
    """Matrix 6 + 7: phase_skills and conditional phases match the frozen matrix."""
    for route_id, route in registry.by_id("task_routes").items():
        phase_skills = route.get("phase_skills")
        frozen = FROZEN_PHASE_SKILLS.get(route_id, {})
        if not isinstance(phase_skills, dict):
            continue
        for phase in PHASE_ENUM:
            actual = tuple(phase_skills.get(phase, []))
            if actual != frozen.get(phase, ()):
                reporter.error(
                    "P010",
                    f"{route_id}.phase_skills[{phase}] != frozen matrix: {list(actual)} != {list(frozen.get(phase, ()))}",
                    ".agents/registry.json",
                )
    for route_id, route in registry.by_id("task_routes").items():
        declared = {s for s in route.get("skills", []) if isinstance(s, str)}
        for cond in route.get("conditional_skills", []) if isinstance(route.get("conditional_skills"), list) else []:
            if not isinstance(cond, dict):
                continue
            skill_id = cond.get("id")
            if not isinstance(skill_id, str) or not skill_id:
                continue
            phases = cond.get("phases")
            if skill_id == "owner-gate" and skill_id in declared:
                expected: tuple[str, ...] = ()
            else:
                expected = FROZEN_CONDITIONAL_PHASES.get(skill_id, ())
            if isinstance(phases, list) and tuple(phases) != expected:
                reporter.error(
                    "P011",
                    f"{route_id}.{skill_id}.phases != frozen: {list(phases)} != {list(expected)}",
                    ".agents/registry.json",
                )


def _check_all_plans_deterministic(reporter: Reporter, registry: Registry) -> None:
    """Matrix 8: every route x phase plan resolves, no default > 2, no block."""
    for route_id in registry.by_id("task_routes"):
        for phase in PHASE_ENUM:
            plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
            if plan.blocked:
                reporter.error("P012", f"plan blocked {route_id}/{phase}: {plan.diagnostics}", ".agents/registry.json")
            if plan.default_full_body_count > 2:
                reporter.error("P013", f"{route_id}/{phase} default body {plan.default_full_body_count} > 2", ".agents/registry.json")


def _check_effective_only(reporter: Reporter, registry: Registry) -> None:
    """Matrix 9 + 10: current phase reads only required Skills; deferred absent."""
    for route_id, phase, changed in AT05_SCENARIOS:
        context = resolve_agent_context(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        if context.blocked:
            reporter.error("P014", f"AT-05 scenario blocked {route_id}/{phase}: {context.diagnostics}", ".agents/registry.json")
            continue
        loaded = {a.id for a in context.assets if a.category == "skill"}
        if set(context.phase_required_skills) != loaded:
            reporter.error(
                "P015",
                f"{route_id}/{phase} loaded skills {sorted(loaded)} != phase_required {sorted(context.phase_required_skills)}",
                ".agents/registry.json",
            )
        if loaded & set(context.deferred_route_skills):
            reporter.error("P015", f"{route_id}/{phase} deferred Skill entered assets", ".agents/registry.json")


def _check_deferred_missing_not_block(reporter: Reporter, registry: Registry) -> None:
    """Matrix 11: deferred Skill corrupt in current phase does not block; blocks in target phase."""
    # We cannot mutate canonical files; simulate by checking a synthetic registry
    # (in-memory only, zero writes) where a deferred Skill path is removed.
    import json
    data = registry.data
    skills = registry.by_id("skills")
    target = None
    # Pick a route skill that is deferred in one phase and required in another.
    for route_id, phase, _ in AT05_SCENARIOS:
        plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
        if plan.deferred_route_skill_ids:
            target = (route_id, phase, plan.deferred_route_skill_ids[0])
            break
    if target is None:
        return
    route_id, phase, skill_id = target
    plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
    # Find a phase where this skill IS required.
    skill_phases = [ph for ph in PHASE_ENUM if skill_id in plan.route_declared_skill_ids
                    and _phases_of(registry, route_id, skill_id) and ph in _phases_of(registry, route_id, skill_id)]
    if not skill_phases:
        return
    target_phase = skill_phases[0]
    skill = skills.get(skill_id, {})
    original_path = skill.get("path")
    # Build in-memory synthetic data with the skill path broken in the deferred
    # phase's Context. We emulate by pointing the skill path at a nonexistent file.
    import copy
    synthetic = copy.deepcopy(data)
    for s in synthetic["skills"]:
        if s.get("id") == skill_id:
            s["path"] = ".agents/__missing_phase_skill__.md"
    synthetic_registry = Registry(root=registry.root, data=synthetic)
    # Deferred phase: must NOT block.
    ctx_deferred = resolve_agent_context(synthetic_registry, route_id=route_id, phase=phase, changed_paths=["x.md"])
    if ctx_deferred.blocked:
        reporter.error(
            "P016",
            f"deferred corrupt Skill '{skill_id}' blocked {route_id}/{phase} (must not block)",
            ".agents/registry.json",
        )
    # Target phase (required): must block.
    ctx_target = resolve_agent_context(synthetic_registry, route_id=route_id, phase=target_phase, changed_paths=["x.md"])
    if not ctx_target.blocked:
        reporter.error(
            "P017",
            f"required corrupt Skill '{skill_id}' did not block {route_id}/{target_phase} (must block)",
            ".agents/registry.json",
        )


def _phases_of(registry: Registry, route_id: str, skill_id: str) -> tuple[str, ...]:
    """Return the phases in which a route Skill is effective."""
    route = registry.by_id("task_routes").get(route_id)
    if route is None:
        return ()
    phases: list[str] = []
    phase_skills = route.get("phase_skills")
    if isinstance(phase_skills, dict):
        for phase in PHASE_ENUM:
            if skill_id in phase_skills.get(phase, []):
                phases.append(phase)
    return tuple(phases)


def _check_conditional_meta_vs_selected(reporter: Reporter, registry: Registry) -> None:
    """Matrix 12 + 13: eligible unselected = metadata only; selected enters payload."""
    for route_id, phase, changed in AT05_SCENARIOS:
        plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
        if not plan.eligible_conditional_skills:
            continue
        # Unselected: no eligible Skill content in payload/assets.
        projection = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        payload_skill_ids = {a.id for a in projection.required_payload_assets if a.kind == "skill"}
        eligible_ids = {skill_id for skill_id, _when in plan.eligible_conditional_skills}
        if eligible_ids & payload_skill_ids:
            reporter.error(
                "P018",
                f"{route_id}/{phase} unselected eligible conditional Skill entered payload",
                ".agents/registry.json",
            )
        # Select one eligible -> its body enters payload/assets.
        first = sorted(eligible_ids)[0]
        projection_sel = resolve_agent_projection(
            registry, route_id=route_id, phase=phase, changed_paths=[changed],
            selected_conditional_skill_ids=[first],
        )
        if projection_sel.blocked:
            reporter.error("P019", f"{route_id}/{phase} selecting '{first}' blocked", ".agents/registry.json")
            continue
        payload_skill_ids_sel = {a.id for a in projection_sel.required_payload_assets if a.kind == "skill"}
        if first not in payload_skill_ids_sel:
            reporter.error("P019", f"{route_id}/{phase} selected '{first}' not in payload", ".agents/registry.json")
        if first not in projection_sel.selected_conditional_skill_ids:
            reporter.error("P019", f"{route_id}/{phase} selected '{first}' not recorded", ".agents/registry.json")


def _check_selection_fail_closed(reporter: Reporter, registry: Registry) -> None:
    """Matrix 14: wrong-phase / unknown / duplicate / non-candidate selection fail-closed."""
    # wrong phase (planning eligible only in plan; select in implement).
    p = resolve_phase_skill_plan(registry, route_id="code.cpp", phase="implement", selected_conditional_skill_ids=["planning"])
    if not p.blocked:
        reporter.error("P020", "wrong-phase conditional selection did not block", ".agents/registry.json")
    # unknown
    p = resolve_phase_skill_plan(registry, route_id="code.cpp", phase="implement", selected_conditional_skill_ids=["no-such-skill"])
    if not p.blocked:
        reporter.error("P020", "unknown conditional selection did not block", ".agents/registry.json")
    # non-candidate: a Skill that exists but is not a conditional Skill on the route.
    p = resolve_phase_skill_plan(registry, route_id="code.cpp", phase="implement", selected_conditional_skill_ids=["code-review"])
    if not p.blocked:
        reporter.error("P020", "non-candidate selection did not block", ".agents/registry.json")
    # duplicate
    p = resolve_phase_skill_plan(registry, route_id="ui.qml", phase="plan", selected_conditional_skill_ids=["huayan-ui-ux", "huayan-ui-ux"])
    if not p.blocked:
        reporter.error("P020", "duplicate conditional selection did not block", ".agents/registry.json")


def _check_lifecycle_fail_closed(reporter: Reporter, registry: Registry) -> None:
    """Matrix 15: non-executable lifecycle Skill fails closed when loaded."""
    import copy
    data = registry.data
    synthetic = copy.deepcopy(data)
    # Find a route with a phase-required skill and mark it non-executable.
    for route_id, phase, _ in AT05_SCENARIOS:
        plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
        if plan.phase_required_skill_ids:
            skill_id = plan.phase_required_skill_ids[0]
            for s in synthetic["skills"]:
                if s.get("id") == skill_id:
                    s["status"] = "redirected" if s.get("status") != "redirected" else "retired"
            synthetic_registry = Registry(root=registry.root, data=synthetic)
            ctx = resolve_agent_context(synthetic_registry, route_id=route_id, phase=phase, changed_paths=["x.md"])
            if not ctx.blocked:
                reporter.error(
                    "P021", f"non-executable Skill '{skill_id}' did not block {route_id}/{phase}", ".agents/registry.json"
                )
            return


def _check_context_matches_plan(reporter: Reporter, registry: Registry) -> None:
    """Matrix 16 + 17: Context v3 and Projection v2 fields match PhaseSkillPlan."""
    for route_id, phase, changed in AT05_SCENARIOS:
        context = resolve_agent_context(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        if context.blocked:
            continue
        if context.context_schema_version != CONTEXT_SCHEMA_VERSION:
            reporter.error("P022", f"{route_id}/{phase} context schema != {CONTEXT_SCHEMA_VERSION}", ".agents/registry.json")
        plan = resolve_phase_skill_plan(registry, route_id=route_id, phase=phase)
        if tuple(context.route_declared_skills) != plan.route_declared_skill_ids:
            reporter.error("P022", f"{route_id}/{phase} route_declared_skills mismatch", ".agents/registry.json")
        if tuple(context.phase_required_skills) != plan.phase_required_skill_ids:
            reporter.error("P022", f"{route_id}/{phase} phase_required_skills mismatch", ".agents/registry.json")
        if tuple(context.deferred_route_skills) != plan.deferred_route_skill_ids:
            reporter.error("P022", f"{route_id}/{phase} deferred_route_skills mismatch", ".agents/registry.json")
        if context.default_full_body_count != plan.default_full_body_count:
            reporter.error("P022", f"{route_id}/{phase} default_full_body_count mismatch", ".agents/registry.json")
        projection = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        if projection.projection_schema_version != PROJECTION_SCHEMA_VERSION:
            reporter.error("P023", f"{route_id}/{phase} projection schema != {PROJECTION_SCHEMA_VERSION}", ".agents/registry.json")
        if tuple(projection.phase_required_skills) != context.phase_required_skills:
            reporter.error("P023", f"{route_id}/{phase} projection phase_required != context", ".agents/registry.json")
        if tuple(projection.deferred_route_skills) != context.deferred_route_skills:
            reporter.error("P023", f"{route_id}/{phase} projection deferred != context", ".agents/registry.json")


def _check_adapter_receipt(reporter: Reporter, registry: Registry) -> None:
    """Matrix 18: Adapter receipt records Projection schema v2 and matches payload metadata."""
    try:
        from agent_governance import adapter_render
    except Exception as exc:  # pragma: no cover - defensive
        reporter.error("P024", f"adapter_render unavailable: {exc}", ".agents/registry.json")
        return
    try:
        ownership = adapter_render.load_ownership_for_registry(registry)
    except Exception as exc:  # pragma: no cover - defensive
        reporter.error("P024", f"adapter ownership load failed: {exc}", ".agents/registry.json")
        return
    adapter_ids = sorted(ownership.projection_ids)
    if not adapter_ids:
        reporter.error("P024", "no projection adapter registered", ".agents/registry.json")
        return
    adapter_id = adapter_ids[0]
    for route_id, phase, changed in AT05_SCENARIOS:
        result = adapter_render.render_agent_adapter(
            registry, adapter_id=adapter_id, route_id=route_id, phase=phase,
            changed_paths=[changed],
        )
        if result.blocked:
            reporter.error("P024", f"adapter render blocked {route_id}/{phase}: {result.diagnostics}", ".agents/registry.json")
            continue
        receipt = result.receipt or {}
        if receipt.get("projection_schema_version") != PROJECTION_SCHEMA_VERSION:
            reporter.error(
                "P024",
                f"{route_id}/{phase} adapter receipt projection_schema_version "
                f"!= {PROJECTION_SCHEMA_VERSION}: {receipt.get('projection_schema_version')}",
                ".agents/registry.json",
            )
        if receipt.get("projection_payload_hash") != result.projection_payload_hash:
            reporter.error("P024", f"{route_id}/{phase} adapter receipt payload hash mismatch", ".agents/registry.json")


def _check_no_drift(reporter: Reporter, registry: Registry) -> None:
    """Matrix 19: Root/Rules/Scopes/Profile/stop conditions unchanged from v3 baseline.

    We only verify the phase-aware resolver does not mutate those canonical
    fields: required rules / conditional rules / scopes / profile / stops come
    straight from the registry with no phase-dependent branching.
    """
    for route_id, phase, changed in AT05_SCENARIOS:
        c1 = resolve_agent_context(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        c2 = resolve_agent_context(registry, route_id=route_id, phase="intake", changed_paths=[changed])
        if c1.blocked or c2.blocked:
            continue
        # Rules/scopes/profile/stops must be phase-independent.
        if tuple(c1.route_required_rules) != tuple(c2.route_required_rules):
            reporter.error("P025", f"{route_id} route rules changed across phase", ".agents/registry.json")
        if tuple(c1.active_scoped_rules) != tuple(c2.active_scoped_rules):
            reporter.error("P025", f"{route_id} active scoped rules changed across phase", ".agents/registry.json")
        if c1.validation_profile != c2.validation_profile:
            reporter.error("P025", f"{route_id} profile changed across phase", ".agents/registry.json")
        if tuple(c1.stop_conditions) != tuple(c2.stop_conditions):
            reporter.error("P025", f"{route_id} stop conditions changed across phase", ".agents/registry.json")


def _check_deterministic(reporter: Reporter, registry: Registry) -> None:
    """Matrix 20 + 21: same input -> identical hash/bytes; include-shadow does not change Skill payload."""
    for route_id, phase, changed in AT05_SCENARIOS:
        p1 = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        p2 = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        if p1.blocked or p2.blocked:
            continue
        if p1.source_context_hash != p2.source_context_hash:
            reporter.error("P026", f"{route_id}/{phase} source hash not deterministic", ".agents/registry.json")
        if p1.required_payload_text_hash != p2.required_payload_text_hash:
            reporter.error("P026", f"{route_id}/{phase} payload hash not deterministic", ".agents/registry.json")
        if p1.required_payload_unique_bytes != p2.required_payload_unique_bytes:
            reporter.error("P026", f"{route_id}/{phase} payload bytes not deterministic", ".agents/registry.json")
        # include-shadow must not change skill payload.
        p_shadow = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed], include_shadow=True)
        if p_shadow.blocked:
            continue
        if p_shadow.required_payload_text_hash != p1.required_payload_text_hash:
            reporter.error("P027", f"{route_id}/{phase} include-shadow changed payload hash", ".agents/registry.json")


def _check_zero_write(reporter: Reporter, registry: Registry) -> None:
    """Matrix 22: checker makes no writes (all checks above are read-only).

    Ensures no __pycache__/bytecode was produced by this module import. The
    process is expected to be run with ``python -B``; if bytecode exists we flag
    it (defensive -- the import below would have created it only when -B off).
    """
    here = Path(__file__).resolve().parent
    pycache = here / "__pycache__"
    if pycache.is_dir():
        reporter.error("P028", "bytecode/__pycache__ detected", str(pycache))


def _check_scenario_payload_vs_at05(reporter: Reporter, registry: Registry) -> None:
    """Matrix 24: AT-05 vs AT-06 payload comparison for five representative scenarios.

    AT-05 loaded the full route.skills universe; AT-06 loads only phase-effective
    skills. We assert AT-06 payload Skill bodies <= the full declared set and
    that every phase-effective skill appears.
    """
    for route_id, phase, changed in AT05_VS_AT06_SCENARIOS:
        projection = resolve_agent_projection(registry, route_id=route_id, phase=phase, changed_paths=[changed])
        if projection.blocked:
            reporter.error("P029", f"AT06 blocked {route_id}/{phase}", ".agents/registry.json")
            continue
        payload_skill_ids = sorted(a.id for a in projection.required_payload_assets if a.kind == "skill")
        # AT-06 payload skills must exactly equal the phase-effective required skills.
        if tuple(payload_skill_ids) != tuple(sorted(projection.phase_required_skills)):
            reporter.error(
                "P029",
                f"{route_id}/{phase} payload skills {payload_skill_ids} != phase_required {sorted(projection.phase_required_skills)}",
                ".agents/registry.json",
            )
        # Deferred skills must never appear in payload.
        if set(payload_skill_ids) & set(projection.deferred_route_skills):
            reporter.error("P029", f"{route_id}/{phase} deferred Skill in payload", ".agents/registry.json")


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("P000", str(exc), ".agents/registry.json")
        return reporter
    _check_registry_schema(reporter, registry)
    _check_phase_keys(reporter, registry)
    _check_phase_skills_valid(reporter, registry)
    _check_phase_union(reporter, registry)
    _check_conditional_skills(reporter, registry)
    _check_frozen_mappings(reporter, registry)
    _check_all_plans_deterministic(reporter, registry)
    _check_effective_only(reporter, registry)
    _check_deferred_missing_not_block(reporter, registry)
    _check_conditional_meta_vs_selected(reporter, registry)
    _check_selection_fail_closed(reporter, registry)
    _check_lifecycle_fail_closed(reporter, registry)
    _check_context_matches_plan(reporter, registry)
    _check_adapter_receipt(reporter, registry)
    _check_no_drift(reporter, registry)
    _check_deterministic(reporter, registry)
    _check_zero_write(reporter, registry)
    _check_scenario_payload_vs_at05(reporter, registry)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="AT-06 phase-aware Skill loading checker")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
