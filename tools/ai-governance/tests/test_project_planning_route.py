#!/usr/bin/env python3
"""Project-planning-operation / write-guard / re-anchor mechanical Gate tests (Issue #2206).

Scope: governance.agent-assets. Registry structural delta = 0, Skill identity delta = 0.
These semantics live in Rule layer (.agents/rules/wbs-governance.md §9,
.agents/rules/autonomous-execution.md). Tests assert the mechanical Gate logic
(fail-closed), not just string presence:
  - registry stays structurally frozen (8 routes, no new skill);
  - re-anchor Gate: legal Parent but main-line drift is rejected; completed Parent
    blocks new child; Next Direct Step must prove it is a direct Remaining result;
  - mutation Plan write-guard: unauthorised family / actual delta exceeding plan fails.
"""
from __future__ import annotations

import json
import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.registry import Registry, validate_registry
import check_agent_assets
import check_agent_routes

AGENTS = ROOT.parents[1] / ".agents"
REGISTRY_PATH = AGENTS / "registry.json"
WBS_GOV = AGENTS / "rules" / "wbs-governance.md"
AUTO_EXEC = AGENTS / "rules" / "autonomous-execution.md"

# Forbidden mutation families for project-planning-operation mode (Rule layer).
FORBIDDEN_FAMILIES = {
    "wbs_body_mutation",
    "repo_file",
    "repo_branch",
    "repo_commit",
    "repo_pr",
    "milestone",
    "product_wbs_semantic",
}


def evaluate_reanchor(rec: dict) -> bool:
    """Mechanical Parent Goal Re-anchor Gate.

    rec keys: parent_goal, parent_completed (bool), completed_child,
             remaining (list), next_direct_step, is_local_optimization (bool).
    Returns True only when re-anchor record is valid (fail-closed).
    """
    # Parent reference present and not conflicted is assumed upstream; here we
    # enforce main-line drift prevention.
    if rec.get("parent_completed"):
        # Parent Goal already done -> no new child allowed.
        return False
    if not rec.get("remaining"):
        return False
    if rec.get("is_local_optimization"):
        # Next step is only a local optimisation of completed child, not a
        # direct remaining result of Parent Goal.
        return False
    # Next Direct Step must be one of the direct remaining results.
    return rec.get("next_direct_step") in rec.get("remaining", [])


def evaluate_mutation_plan(plan: dict, actual: dict) -> bool:
    """Mechanical Project mutation write-guard.

    plan: target_project, allowed_family, expected_delta (count),
          forbidden_family (optional extra).
    actual: family, delta (count), unrelated_delta (count).
    Returns True only when write is within authorised plan (fail-closed).
    """
    if plan.get("target_project") != actual.get("target_project"):
        return False
    fam = actual.get("family")
    if fam in FORBIDDEN_FAMILIES:
        return False
    if fam != plan.get("allowed_family"):
        return False
    if actual.get("delta") != plan.get("expected_delta"):
        return False
    if actual.get("unrelated_delta", 0) != 0:
        return False
    return True


class ProjectPlanningRouteTests(unittest.TestCase):
    def test_registry_structural_delta_zero(self) -> None:
        registry = Registry.load(ROOT.parents[1])
        self.assertEqual(len(validate_registry(registry)), 0,
                         msg="registry must stay structurally frozen")
        self.assertEqual(check_agent_assets.check(ROOT.parents[1]).error_count, 0)
        self.assertEqual(check_agent_routes.check(ROOT.parents[1]).error_count, 0)
        self.assertEqual(len(list(registry.by_id("task_routes"))), 8)

    def test_project_planning_operation_declared_projection_only(self) -> None:
        text = WBS_GOV.read_text(encoding="utf-8")
        self.assertIn("project-planning-operation", text)
        self.assertIn("Project Planning Projection", text)
        self.assertIn("仅 projection", text)
        self.assertIn("不拥有 planning 语义", text)
        self.assertNotIn("project-operations", text)

    def test_write_guard_and_reanchor_gate_present(self) -> None:
        text = AUTO_EXEC.read_text(encoding="utf-8")
        self.assertIn("Project-only mutation write-guard", text)
        self.assertIn("Parent Goal Re-anchor Gate", text)
        self.assertIn("Mutation Plan", text)
        self.assertIn("full read-back", text)
        self.assertIn("expected delta == actual delta", text)
        self.assertIn("WBS body mutation", text)
        self.assertIn("repository file / branch / commit / PR", text)
        # Gate requires the 5-field re-anchor record
        for field in ("Parent Goal", "Completed Child", "Remaining",
                      "Next Direct Step", "Drift Check"):
            self.assertIn(field, text)

    # ---- Re-anchor Gate mechanical tests ----
    def test_reanchor_pass_direct_remaining(self) -> None:
        rec = dict(parent_goal="#1501", parent_completed=False,
                   completed_child="WBS-V0.1.1-01-01",
                   remaining=["WBS-V0.1.1-01-02", "WBS-V0.1.1-01-03"],
                   next_direct_step="WBS-V0.1.1-01-02",
                   is_local_optimization=False)
        self.assertTrue(evaluate_reanchor(rec))

    def test_reanchor_fail_local_optimization_drift(self) -> None:
        # Legal Parent, but Next Step is only a local optimisation of completed child.
        rec = dict(parent_goal="#1501", parent_completed=False,
                   completed_child="WBS-V0.1.1-01-01",
                   remaining=["WBS-V0.1.1-01-02", "WBS-V0.1.1-01-03"],
                   next_direct_step="refine-WBS-V0.1.1-01-01-ui",
                   is_local_optimization=True)
        self.assertFalse(evaluate_reanchor(rec))

    def test_reanchor_fail_parent_completed(self) -> None:
        # Parent Goal already completed -> must not create next child.
        rec = dict(parent_goal="#1501", parent_completed=True,
                   completed_child="WBS-V0.1.1-01-03",
                   remaining=[],
                   next_direct_step="WBS-V0.1.1-01-04",
                   is_local_optimization=False)
        self.assertFalse(evaluate_reanchor(rec))

    # ---- Mutation Plan write-guard mechanical tests ----
    def test_mutation_pass_authorized(self) -> None:
        plan = dict(target_project="P-1486", allowed_family="project_field",
                    expected_delta=2)
        actual = dict(target_project="P-1486", family="project_field",
                      delta=2, unrelated_delta=0)
        self.assertTrue(evaluate_mutation_plan(plan, actual))

    def test_mutation_fail_forbidden_family(self) -> None:
        plan = dict(target_project="P-1486", allowed_family="project_field",
                    expected_delta=2)
        actual = dict(target_project="P-1486", family="wbs_body_mutation",
                      delta=1, unrelated_delta=0)
        self.assertFalse(evaluate_mutation_plan(plan, actual))

    def test_mutation_fail_delta_exceeds_plan(self) -> None:
        plan = dict(target_project="P-1486", allowed_family="project_field",
                    expected_delta=2)
        actual = dict(target_project="P-1486", family="project_field",
                      delta=5, unrelated_delta=0)
        self.assertFalse(evaluate_mutation_plan(plan, actual))

    def test_mutation_fail_unrelated_delta(self) -> None:
        plan = dict(target_project="P-1486", allowed_family="project_field",
                    expected_delta=2)
        actual = dict(target_project="P-1486", family="project_field",
                      delta=2, unrelated_delta=3)
        self.assertFalse(evaluate_mutation_plan(plan, actual))


if __name__ == "__main__":
    unittest.main()
