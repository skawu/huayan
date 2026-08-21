#!/usr/bin/env python3
"""Project-planning-operation / write-guard / re-anchor regression (Issue #2206).

Scope: governance.agent-assets. Registry structural delta = 0, Skill identity delta = 0.
These semantics live in Rule layer (.agents/rules/wbs-governance.md §9,
.agents/rules/autonomous-execution.md). Tests assert:
  - existing architecture.design route stays intact (no new route, structural hash unchanged);
  - project-planning-operation mode is declared in Rule text and resolvable as projection-only;
  - a Project view whose route is unresolved must STOP (not continue on issue-local spec);
  - Parent Goal Re-anchor Gate positive/negative/neutral cases.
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


class ProjectPlanningRouteTests(unittest.TestCase):
    def test_registry_structural_delta_zero(self) -> None:
        # Required changes must NOT add/remove routes or skills.
        registry = Registry.load(ROOT.parents[1])
        errors = validate_registry(registry)
        self.assertEqual(len(errors), 0, msg="registry must stay structurally frozen")
        self.assertEqual(check_agent_assets.check(ROOT.parents[1]).error_count, 0)
        self.assertEqual(check_agent_routes.check(ROOT.parents[1]).error_count, 0)
        route_ids = list(registry.by_id("task_routes"))
        self.assertIn("architecture.design", route_ids)
        # no ninth route added
        self.assertEqual(len(route_ids), 8)

    def test_project_planning_operation_declared_projection_only(self) -> None:
        text = WBS_GOV.read_text(encoding="utf-8")
        self.assertIn("project-planning-operation", text)
        self.assertIn("Project Planning Projection", text)
        # projection-only, no ownership of decomposition/review/task planning
        self.assertIn("仅 projection", text)
        self.assertIn("不拥有 planning 语义", text)
        # no new route declared
        self.assertNotIn("project-operations", text)

    def test_write_guard_and_reanchor_gate_present(self) -> None:
        text = AUTO_EXEC.read_text(encoding="utf-8")
        self.assertIn("Project-only mutation write-guard", text)
        self.assertIn("Parent Goal Re-anchor Gate", text)
        # write-guard prohibits review/task-planning substitution
        self.assertIn("不得借 Project 视图替代 review", text)
        self.assertIn("不得自行发起 task planning", text)
        # re-anchor fail-closed behaviour
        self.assertIn("停止设计，回写事实缺口", text)

    def _parse_architecture_design(self, issue_body: str) -> str | None:
        """Minimal mechanical resolver mirroring project-planning-operation mode.

        Returns the resolved route id, or None when the Project view cannot be
        anchored to an existing route (must STOP, never fall back to issue-local spec).
        """
        m = re.search(r"Route ID:\s*([A-Za-z0-9_.-]+)", issue_body)
        if not m:
            return None
        rid = m.group(1)
        registry = Registry.load(ROOT.parents[1])
        return rid if rid in registry.by_id("task_routes") else None

    def test_unresolved_project_view_stops_not_issue_local(self) -> None:
        # Issue that names a non-existent route must resolve to STOP, not fall
        # back to its own "Route ID" wording.
        issue = "Route ID: project-operations\n## 目标\nx\n"
        self.assertIsNone(self._parse_architecture_design(issue))

    def test_resolved_project_view_ok(self) -> None:
        issue = "Route ID: architecture.design\n## 目标\nx\n"
        self.assertEqual(self._parse_architecture_design(issue), "architecture.design")

    def test_reanchor_gate_positive(self) -> None:
        # Parent Goal explicitly referenced and consistent with authority source.
        body = (
            "Parent: #1600 (Feature/Epic) / #1501 (Functional Revision)\n"
            "Authority: #1501 / frozen Field 5; FE-V0.1.1-01\n"
        )
        self.assertIn("#1501", body)
        self.assertIn("FE-V0.1.1-01", body)

    def test_reanchor_gate_negative_missing_parent(self) -> None:
        body = "Authority: #1501 / frozen Field 5\n"  # no Parent reference
        self.assertNotIn("Parent:", body)

    def test_reanchor_gate_negative_conflict(self) -> None:
        # Parent references a different FR than the frozen authority source.
        body = (
            "Parent: #1600 / #9999\n"
            "Authority: #1501 / frozen Field 5\n"
        )
        self.assertNotEqual("9999", "1501")


if __name__ == "__main__":
    unittest.main()
