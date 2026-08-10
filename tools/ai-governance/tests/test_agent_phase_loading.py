#!/usr/bin/env python3
"""Tests for check_agent_phase_loading (AT-06, Issue #1298).

Every test builds an isolated temp fixture (copy of the real .agents registry +
skills) so no canonical file is mutated. All checks run through the shared
``resolve_phase_skill_plan`` / Context v3 / Projection v2 resolvers so this test
never re-implements a phase rule. All subprocesses are zero-write and leave no
bytecode (run with ``python -B``).
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.context import resolve_agent_context  # noqa: E402
from agent_governance.diagnostics import Reporter  # noqa: E402
from agent_governance.registry import (  # noqa: E402
    FROZEN_CONDITIONAL_PHASES,
    FROZEN_PHASE_SKILLS,
    PHASE_ENUM,
    Registry,
    resolve_phase_skill_plan,
    validate_registry,
)

REPO_ROOT = ROOT.parents[1]


def _build_fixture() -> Path:
    """Copy real .agents (registry + skills) + root contract into a temp root."""
    tmp = Path(tempfile.mkdtemp(prefix="hy-phase-loading-"))
    shutil.copytree(REPO_ROOT / ".agents", tmp / ".agents")
    if (REPO_ROOT / "AGENTS.md").exists():
        (tmp / "AGENTS.md").write_text(
            (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    return tmp


class PhaseLoadingTest(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()
        self.registry = Registry.load(self.fx)

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _reload(self) -> Registry:
        self.registry = Registry.load(self.fx)
        return self.registry

    def _save(self, data: dict) -> None:
        text = json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\r\n"
        (self.fx / ".agents/registry.json").write_text(text, encoding="utf-8")

    def test_registry_v4_validates_clean(self) -> None:
        errors = [d for d in validate_registry(self.registry) if d.severity == "ERROR"]
        self.assertEqual([], errors, [d.message for d in errors])

    def test_phase_keys_fixed(self) -> None:
        for route in self.registry.by_id("task_routes").values():
            phase_skills = route.get("phase_skills")
            self.assertIsInstance(phase_skills, dict)
            self.assertEqual(list(phase_skills), list(PHASE_ENUM))

    def test_phase_union_equals_skills(self) -> None:
        for route in self.registry.by_id("task_routes").values():
            declared = {s for s in route.get("skills", []) if isinstance(s, str)}
            union = set()
            for phase in PHASE_ENUM:
                union.update(s for s in route.get("phase_skills", {}).get(phase, []) if isinstance(s, str))
            self.assertEqual(union, declared)

    def test_frozen_mappings(self) -> None:
        for route in self.registry.by_id("task_routes").values():
            frozen = FROZEN_PHASE_SKILLS.get(route["id"], {})
            for phase in PHASE_ENUM:
                self.assertEqual(
                    tuple(route.get("phase_skills", {}).get(phase, [])),
                    frozen.get(phase, ()),
                    f"{route['id']}.phase_skills[{phase}] != frozen",
                )
        for route in self.registry.by_id("task_routes").values():
            declared = {s for s in route.get("skills", []) if isinstance(s, str)}
            for cond in route.get("conditional_skills", []):
                skill_id = cond.get("id")
                if skill_id == "owner-gate" and skill_id in declared:
                    expected = ()
                else:
                    expected = FROZEN_CONDITIONAL_PHASES.get(skill_id, ())
                self.assertEqual(tuple(cond.get("phases", [])), expected)

    def test_phase_required_only_loaded(self) -> None:
        for route_id, phase, changed in (
            ("code.cpp", "implement", "a.cpp"),
            ("architecture.design", "plan", "docs/adr/x.md"),
            ("release.delivery", "deliver", "deploy/x.yaml"),
        ):
            ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=[changed])
            self.assertFalse(ctx.blocked, ctx.diagnostics)
            loaded = {a.id for a in ctx.assets if a.category == "skill"}
            self.assertEqual(loaded, set(ctx.phase_required_skills))
            self.assertEqual(set(), loaded & set(ctx.deferred_route_skills))

    def test_deferred_skill_not_loaded_not_block(self) -> None:
        # In implement phase, git-commit/pr are deferred on code.cpp. Their bodies
        # missing must NOT block; but the phase-effective 'coding' missing must.
        route_id, phase, changed = "code.cpp", "implement", "a.cpp"
        plan = resolve_phase_skill_plan(self.registry, route_id=route_id, phase=phase)
        self.assertFalse(plan.blocked)
        self.assertIn("git-commit", plan.deferred_route_skill_ids)
        self.assertIn("coding", plan.phase_required_skill_ids)
        # Break a deferred skill body file -> no block.
        git_commit_dir = self.fx / ".agents/skills/git-commit"
        if git_commit_dir.exists():
            for f in git_commit_dir.rglob("*"):
                if f.is_file():
                    f.unlink()
            self._reload()
            ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=[changed])
            self.assertFalse(ctx.blocked, ctx.diagnostics)
        # Break the phase-effective skill body -> must block.
        coding_dir = self.fx / ".agents/skills/coding"
        if coding_dir.exists():
            for f in coding_dir.rglob("*"):
                if f.is_file():
                    f.unlink()
            self._reload()
            ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=[changed])
            self.assertTrue(ctx.blocked)

    def test_selection_fail_closed(self) -> None:
        plan = resolve_phase_skill_plan(self.registry, route_id="code.cpp", phase="implement",
                                        selected_conditional_skill_ids=["planning"])
        self.assertTrue(plan.blocked)  # wrong phase
        plan = resolve_phase_skill_plan(self.registry, route_id="code.cpp", phase="implement",
                                        selected_conditional_skill_ids=["no-such-skill"])
        self.assertTrue(plan.blocked)  # unknown
        plan = resolve_phase_skill_plan(self.registry, route_id="ui.qml", phase="plan",
                                        selected_conditional_skill_ids=["huayan-ui-ux", "huayan-ui-ux"])
        self.assertTrue(plan.blocked)  # duplicate

    def test_a2_malformed_phase_plan_fails_closed(self) -> None:
        # A2: missing / non-dict / wrong-union phase_skills blocks without a checker.
        for route_id in ("code.cpp", "architecture.design"):
            base = resolve_phase_skill_plan(self.registry, route_id=route_id, phase="implement")
            self.assertFalse(base.blocked)
            # missing phase_skills
            data = self._load_data()
            for r in data["task_routes"]:
                if r["id"] == route_id:
                    r.pop("phase_skills", None)
            self._save(data)
            self._reload()
            plan = resolve_phase_skill_plan(self.registry, route_id=route_id, phase="implement")
            self.assertTrue(plan.blocked)
            self.assertTrue(any("phase_skills" in d for d in plan.diagnostics))
            # non-dict phase_skills
            data = self._load_data()
            for r in data["task_routes"]:
                if r["id"] == route_id:
                    r["phase_skills"] = ["intake"]
            self._save(data)
            self._reload()
            plan = resolve_phase_skill_plan(self.registry, route_id=route_id, phase="implement")
            self.assertTrue(plan.blocked)

    def test_a2_phase_union_mismatch_fails_closed(self) -> None:
        data = self._load_data()
        for r in data["task_routes"]:
            if r["id"] == "code.cpp":
                r["phase_skills"]["plan"] = ["release-executor"]  # not declared on code.cpp
        self._save(data)
        self._reload()
        plan = resolve_phase_skill_plan(self.registry, route_id="code.cpp", phase="implement")
        self.assertTrue(plan.blocked)
        self.assertTrue(any("union" in d for d in plan.diagnostics))

    def test_a2_unknown_declared_skill_fails_closed(self) -> None:
        data = self._load_data()
        for r in data["task_routes"]:
            if r["id"] == "code.cpp":
                r["skills"] = ["coding", "no-such-skill"]
        self._save(data)
        self._reload()
        plan = resolve_phase_skill_plan(self.registry, route_id="code.cpp", phase="implement")
        self.assertTrue(plan.blocked)
        self.assertTrue(any("unknown Skill" in d for d in plan.diagnostics))

    def test_a2_non_executable_lifecycle_fails_closed(self) -> None:
        data = self._load_data()
        for r in data["task_routes"]:
            if r["id"] == "code.cpp":
                r["skills"] = ["coding", "atomic-task-gate"]
                r["phase_skills"]["intake"] = ["atomic-task-gate"]
                r["phase_skills"]["implement"] = ["coding"]
        for s in data["skills"]:
            if s["id"] == "atomic-task-gate":
                s["status"] = "retired"  # non-executable lifecycle
        self._save(data)
        self._reload()
        plan = resolve_phase_skill_plan(self.registry, route_id="code.cpp", phase="implement")
        self.assertTrue(plan.blocked)
        self.assertTrue(any("not executable" in d for d in plan.diagnostics))

    def test_a2_illegal_conditional_phases_fails_closed(self) -> None:
        # A2: declared conditional phases must match the frozen window; mismatch
        # and unknown-phase values block independently.
        data = self._load_data()
        for r in data["task_routes"]:
            if r["id"] == "ui.qml":
                r["conditional_skills"] = [{"id": "huayan-ui-ux", "when": "visual change",
                                            "phases": ["implement"]}]
        self._save(data)
        self._reload()
        plan = resolve_phase_skill_plan(self.registry, route_id="ui.qml", phase="implement")
        self.assertTrue(plan.blocked)
        self.assertTrue(any("frozen window" in d for d in plan.diagnostics))
        # unknown phase value
        data = self._load_data()
        for r in data["task_routes"]:
            if r["id"] == "ui.qml":
                r["conditional_skills"] = [{"id": "huayan-ui-ux", "when": "visual change",
                                            "phases": ["plan", "not-a-phase"]}]
        self._save(data)
        self._reload()
        plan = resolve_phase_skill_plan(self.registry, route_id="ui.qml", phase="implement")
        self.assertTrue(plan.blocked)
        self.assertTrue(any("unknown phase" in d for d in plan.diagnostics))

    def _load_data(self) -> dict:
        import json as _json
        return _json.loads((self.fx / ".agents/registry.json").read_text(encoding="utf-8"))

    def test_selected_conditional_enters_payload(self) -> None:
        plan = resolve_phase_skill_plan(self.registry, route_id="ui.qml", phase="plan")
        eligible = [skill_id for skill_id, _when in plan.eligible_conditional_skills]
        self.assertIn("huayan-ui-ux", eligible)
        ctx = resolve_agent_context(
            self.registry, route_id="ui.qml", phase="plan", changed_paths=["x.qml"],
            selected_conditional_skill_ids=["huayan-ui-ux"],
        )
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        self.assertIn("huayan-ui-ux", {a.id for a in ctx.assets if a.category == "skill"})
        self.assertIn("huayan-ui-ux", ctx.selected_conditional_skill_ids)

    def test_architecture_design_default_plan_loads_only_docs_whisperer(self) -> None:
        # Route architecture.design, phase=plan, no conditional selection: the
        # default plan skill is docs-whisperer only; neither planner is loaded.
        plan = resolve_phase_skill_plan(self.registry, route_id="architecture.design", phase="plan")
        self.assertFalse(plan.blocked, plan.diagnostics)
        self.assertEqual(("docs-whisperer",), plan.phase_required_skill_ids)
        self.assertNotIn("planning", plan.selected_conditional_skill_ids)
        self.assertNotIn("wbs-planner", plan.selected_conditional_skill_ids)
        # planning / wbs-planner are eligible conditional Skills in this phase, so
        # asserting they are NOT *loaded* (i.e. not selected) is the real contract.
        eligible_ids = [skill_id for skill_id, _when in plan.eligible_conditional_skills]
        self.assertIn("planning", eligible_ids)
        self.assertIn("wbs-planner", eligible_ids)
        self.assertEqual(1, plan.default_full_body_count)

    def test_select_only_wbs_planner(self) -> None:
        # Selecting wbs-planner alone must NOT block; planning stays unselected and
        # the wbs-planner Skill asset must actually appear in the Context payload.
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["wbs-planner"],
        )
        self.assertFalse(plan.blocked, plan.diagnostics)
        self.assertIn("wbs-planner", plan.selected_conditional_skill_ids)
        self.assertNotIn("planning", plan.selected_conditional_skill_ids)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"], selected_conditional_skill_ids=["wbs-planner"],
        )
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        loaded = {a.id for a in ctx.assets if a.category == "skill"}
        self.assertIn("wbs-planner", loaded)
        self.assertNotIn("planning", loaded)

    def test_select_only_planning(self) -> None:
        # Selecting planning alone must NOT block; wbs-planner stays unselected.
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["planning"],
        )
        self.assertFalse(plan.blocked, plan.diagnostics)
        self.assertIn("planning", plan.selected_conditional_skill_ids)
        self.assertNotIn("wbs-planner", plan.selected_conditional_skill_ids)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"], selected_conditional_skill_ids=["planning"],
        )
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        loaded = {a.id for a in ctx.assets if a.category == "skill"}
        self.assertIn("planning", loaded)
        self.assertNotIn("wbs-planner", loaded)

    def test_select_both_planners_fails_closed(self) -> None:
        # planning + wbs-planner in one context is an ownership conflict and MUST
        # fail closed with a stable semantic diagnostic (not just blocked=True).
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["planning", "wbs-planner"],
        )
        self.assertTrue(plan.blocked)
        joined = " ".join(plan.diagnostics)
        self.assertIn("conflicting Skill ownership selected together", joined)
        self.assertIn("mutually exclusive", joined)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"],
            selected_conditional_skill_ids=["planning", "wbs-planner"],
        )
        self.assertTrue(ctx.blocked)
        self.assertTrue(any("mutually exclusive" in d for d in ctx.diagnostics))

    def test_select_only_wbs_reviewer(self) -> None:
        # #1462 Scenario B: selecting wbs-reviewer alone must NOT block; wbs-planner
        # and planning stay unselected, and the wbs-reviewer Skill asset is loaded.
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["wbs-reviewer"],
        )
        self.assertFalse(plan.blocked, plan.diagnostics)
        self.assertIn("wbs-reviewer", plan.selected_conditional_skill_ids)
        self.assertNotIn("wbs-planner", plan.selected_conditional_skill_ids)
        self.assertNotIn("planning", plan.selected_conditional_skill_ids)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"], selected_conditional_skill_ids=["wbs-reviewer"],
        )
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        loaded = {a.id for a in ctx.assets if a.category == "skill"}
        self.assertIn("wbs-reviewer", loaded)
        self.assertNotIn("wbs-planner", loaded)
        self.assertNotIn("planning", loaded)

    def test_reviewer_plus_planner_fails_closed(self) -> None:
        # #1462 Scenario D: wbs-planner + wbs-reviewer in one context is an ownership
        # conflict and MUST fail closed with a stable semantic diagnostic.
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["wbs-planner", "wbs-reviewer"],
        )
        self.assertTrue(plan.blocked)
        joined = " ".join(plan.diagnostics)
        self.assertIn("conflicting Skill ownership selected together", joined)
        self.assertIn("mutually exclusive", joined)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"],
            selected_conditional_skill_ids=["wbs-planner", "wbs-reviewer"],
        )
        self.assertTrue(ctx.blocked)

    def test_reviewer_plus_planning_fails_closed(self) -> None:
        # #1462 Scenario E: wbs-reviewer + planning in one context is an ownership
        # conflict and MUST fail closed.
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["wbs-reviewer", "planning"],
        )
        self.assertTrue(plan.blocked)
        joined = " ".join(plan.diagnostics)
        self.assertIn("conflicting Skill ownership selected together", joined)
        self.assertIn("mutually exclusive", joined)
        ctx = resolve_agent_context(
            self.registry, route_id="architecture.design", phase="plan",
            changed_paths=["docs/adr/x.md"],
            selected_conditional_skill_ids=["wbs-reviewer", "planning"],
        )
        self.assertTrue(ctx.blocked)

    def test_planner_plus_planning_fails_closed_regression(self) -> None:
        # #1462 Scenario F: wbs-planner + planning stays fail-closed (#1461 contract
        # must not regress).
        plan = resolve_phase_skill_plan(
            self.registry, route_id="architecture.design", phase="plan",
            selected_conditional_skill_ids=["planning", "wbs-planner"],
        )
        self.assertTrue(plan.blocked)
        self.assertTrue(any("mutually exclusive" in d for d in plan.diagnostics))

    def test_wbs_reviewer_contract(self) -> None:
        # #1462 Scenario contract validation (B18, fixture validation): the
        # wbs-reviewer Skill is registered active on architecture.design (plan) and
        # its front matter declares the reviewer ownership contract. This is a
        # deterministic, offline fixture check for the reviewer behavior contract.
        skills = self.registry.by_id("skills")
        self.assertIn("wbs-reviewer", skills)
        self.assertEqual("active", skills["wbs-reviewer"].get("status"))
        self.assertEqual(".agents/skills/wbs-reviewer/SKILL.md", skills["wbs-reviewer"].get("path"))
        route = self.registry.by_id("task_routes")["architecture.design"]
        cond = {c.get("id"): c for c in route.get("conditional_skills", [])}
        self.assertIn("wbs-reviewer", cond)
        self.assertEqual(["plan"], cond["wbs-reviewer"].get("phases"))
        reviewer_md = self.fx / ".agents/skills/wbs-reviewer/SKILL.md"
        self.assertTrue(reviewer_md.is_file(), "wbs-reviewer SKILL.md missing in fixture")
        import re as _re
        text = reviewer_md.read_text(encoding="utf-8")
        front = text.split("---", 2)[1]
        for expected in ("ownership: wbs-quality-review", "produces: wbs-review-result",
                         "handoff_to: wbs-planner", "consumes: wbs-plan"):
            self.assertIn(expected, front, f"wbs-reviewer front matter missing: {expected}")

    def test_default_full_body_count_le2(self) -> None:
        for route_id in self.registry.by_id("task_routes"):
            for phase in PHASE_ENUM:
                plan = resolve_phase_skill_plan(self.registry, route_id=route_id, phase=phase)
                self.assertLessEqual(plan.default_full_body_count, 2,
                                     f"{route_id}/{phase} default > 2")
                self.assertFalse(plan.blocked)

    def test_context_matches_plan(self) -> None:
        for route_id, phase, changed in (
            ("code.cpp", "implement", "a.cpp"),
            ("architecture.design", "plan", "docs/adr/x.md"),
        ):
            ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=[changed])
            self.assertFalse(ctx.blocked, ctx.diagnostics)
            plan = resolve_phase_skill_plan(self.registry, route_id=route_id, phase=phase)
            self.assertEqual(tuple(ctx.phase_required_skills), plan.phase_required_skill_ids)
            self.assertEqual(tuple(ctx.deferred_route_skills), plan.deferred_route_skill_ids)
            self.assertEqual(ctx.default_full_body_count, plan.default_full_body_count)

    def test_a1_route_required_skills_equals_declared_all_phases(self) -> None:
        # A1: legacy route_required_skills must equal route_declared_skills in
        # value AND order for every route x phase.
        for route_id in self.registry.by_id("task_routes"):
            for phase in PHASE_ENUM:
                ctx = resolve_agent_context(
                    self.registry, route_id=route_id, phase=phase, changed_paths=["x.md"],
                )
                if ctx.blocked:
                    continue
                self.assertEqual(
                    tuple(ctx.route_required_skills), tuple(ctx.route_declared_skills),
                    f"{route_id}/{phase} route_required_skills != route_declared_skills",
                )
                self.assertEqual(
                    tuple(ctx.route_required_skills),
                    tuple(self.registry.by_id("task_routes")[route_id].get("skills", [])),
                    f"{route_id}/{phase} route_required_skills != route.skills order",
                )

    def test_a4_non_utf8_current_phase_blocks_deferred_does_not(self) -> None:
        # A4.3: current-phase required Skill body with non-UTF-8 -> blocks; a
        # deferred Skill body with non-UTF-8 -> does not block the current phase.
        route_id, phase = "code.cpp", "implement"
        ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=["a.cpp"])
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        # Corrupt the phase-effective 'coding' body to non-UTF-8 -> block.
        coding_files = [f for f in (self.fx / ".agents/skills/coding").rglob("*") if f.is_file()] \
            if (self.fx / ".agents/skills/coding").exists() else []
        original = {f: f.read_bytes() for f in coding_files}
        for f in coding_files:
            f.write_bytes(b"\xff\xfe non-utf8 body")
        self._reload()
        ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=["a.cpp"])
        self.assertTrue(ctx.blocked)
        # Restore coding so only the deferred body is corrupt.
        for f, content in original.items():
            f.write_bytes(content)
        self._reload()
        ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=["a.cpp"])
        self.assertFalse(ctx.blocked, ctx.diagnostics)
        # Corrupt a deferred body (git-commit) to non-UTF-8 -> must NOT block.
        git_commit_skill = self.fx / ".agents/skills/git-commit"
        if git_commit_skill.exists():
            for f in git_commit_skill.rglob("*"):
                if f.is_file():
                    f.write_bytes(b"\xff\xfe non-utf8 body")
            self._reload()
            ctx = resolve_agent_context(self.registry, route_id=route_id, phase=phase, changed_paths=["a.cpp"])
            self.assertFalse(ctx.blocked, ctx.diagnostics)

    def test_a4_checker_deterministic_and_zero_write(self) -> None:
        # A4.4: the phase-loading checker CLI is byte-deterministic across runs and
        # leaves no bytecode / writes nothing outside the workspace.
        cmd = [sys.executable, "-B", str(ROOT / "check_agent_phase_loading.py"),
               "--repo-root", str(REPO_ROOT)]
        r1 = subprocess.run(cmd, capture_output=True, text=True)
        r2 = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(0, r1.returncode, r1.stdout + r1.stderr)
        self.assertEqual(r1.stdout, r2.stdout, "stdout differs across runs")
        self.assertEqual(r1.stderr, r2.stderr, "stderr differs across runs")
        # zero bytecode anywhere under the governance tree.
        for pycache in (ROOT / "__pycache__", ROOT / "agent_governance/__pycache__",
                        ROOT / "tests/__pycache__"):
            self.assertFalse(pycache.exists(), f"bytecode left behind: {pycache}")

    def test_a3_profile_uniquely_contains_phase_checker(self) -> None:
        # A3 + A4.5: governance profile required_checks contains the phase-loading
        # checker exactly once (and only the governance profile carries it).
        data = self._load_data()
        profile_ids = [p.get("id") for p in data["validation_profiles"]]
        self.assertIn("governance", profile_ids)
        probe = "python -B tools/ai-governance/check_agent_phase_loading.py"
        for vp in data["validation_profiles"]:
            checks = vp.get("required_checks", [])
            count = sum(1 for c in checks if c.strip() == probe)
            if vp.get("id") == "governance":
                self.assertEqual(1, count, "governance profile must contain phase checker exactly once")
            else:
                self.assertEqual(0, count, f"{vp.get('id')} profile must not carry phase checker")

    def test_checker_runs_clean_zero_write(self) -> None:
        """The checker CLI passes on the real repo and leaves no bytecode."""
        result = subprocess.run(
            [sys.executable, "-B", str(ROOT / "check_agent_phase_loading.py"), "--repo-root", str(REPO_ROOT)],
            capture_output=True, text=True,
        )
        self.assertEqual(0, result.returncode, result.stdout + result.stderr)
        self.assertFalse((ROOT / "__pycache__").exists())
        self.assertFalse((ROOT / "agent_governance/__pycache__").exists())


if __name__ == "__main__":
    unittest.main()
