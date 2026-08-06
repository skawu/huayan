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
