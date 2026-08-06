from __future__ import annotations

import json
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.context import (
    resolve_agent_context,
    CATEGORY_ROOT,
    CATEGORY_ROUTE_RULE,
    CATEGORY_CONDITIONAL_RULE,
    CATEGORY_CROSS_CUTTING,
    CATEGORY_ACTIVE_SCOPE,
    CATEGORY_SHADOW_SCOPE,
    CATEGORY_SKILL,
)
from agent_governance.registry import PHASE_ENUM, Registry
from tests.test_governance import Fixture


def _scope(id, *, enforcement="shadow", routes=None, phases=None, paths=None, rules, description="test"):
    selectors = {}
    if routes is not None:
        selectors["routes"] = routes
    if phases is not None:
        selectors["phases"] = phases
    if paths is not None:
        selectors["paths"] = paths
    return {
        "id": id,
        "description": description,
        "enforcement": enforcement,
        "selectors": selectors,
        "rules": rules,
    }


def _configure_routes(fx: Fixture) -> None:
    """Add richer task routes with rules, conditional rules, skills, sources."""
    # base Fixture has one route: review.pr -> [git-review] / skills [code-review].
    fx.registry["task_routes"].extend(
        [
            {
                "id": "ui.qml",
                "rules": ["git-review"],
                "conditional_rules": [{"id": "security", "when": "safety-critical interaction"}],
                "skills": ["code-review"],
                "conditional_skills": [{"id": "huayan-ui-ux", "when": "visual change"}],
                "semantic_sources": ["effective UX facts"],
                "machine_sources": ["QML", "resources.qrc"],
                "validation_profile": "review",
                "stop_conditions": ["frozen UI change without approval"],
            },
            {
                "id": "governance.agent-assets",
                "rules": ["git-review", "documentation-governance"],
                "skills": ["code-review"],
                "semantic_sources": ["AGENTS.md"],
                "machine_sources": ["tools/ai-governance/"],
                "validation_profile": "review",
                "stop_conditions": ["external tool enablement without Owner Gate"],
            },
        ]
    )
    fx.registry["rules"].append(
        {
            "id": "qt-cmake-qml",
            "path": ".agents/rules/qt-cmake-qml.md",
            "status": "active",
            "owner": "owner",
            "risk": "high",
            "conflicts_with": [],
        }
    )
    fx.registry["rules"].append(
        {
            "id": "documentation-governance",
            "path": ".agents/rules/documentation-governance.md",
            "status": "active",
            "owner": "owner",
            "risk": "high",
            "conflicts_with": [],
        }
    )
    fx.registry["rules"].append(
        {
            "id": "autonomous-execution",
            "path": ".agents/rules/autonomous-execution.md",
            "status": "active",
            "owner": "owner",
            "risk": "medium",
            "conflicts_with": [],
        }
    )
    fx.registry["skills"].append(
        {
            "id": "huayan-ui-ux",
            "path": ".agents/skills/huayan-ui-ux/SKILL.md",
            "status": "active",
            "category": "engineering",
            "risk": "medium",
            "owner_gate": False,
        }
    )
    fx.registry["cross_cutting_rules"] = [
        {"id": "security", "applies_when": "all tasks"},
        {"id": "autonomous-execution", "applies_when": "implementation"},
    ]
    fx.write(".agents/rules/qt-cmake-qml.md", "# qt-cmake-qml rule\n")
    fx.write(".agents/rules/documentation-governance.md", "# documentation-governance rule\n")
    fx.write(".agents/rules/autonomous-execution.md", "# autonomous-execution rule\n")
    fx.write(".agents/skills/huayan-ui-ux/SKILL.md", "# huayan-ui-ux\n")
    fx.registry["instruction_scopes"] = [
        _scope("scope.qt-qml", routes=["ui.qml"], phases=["implement"],
               paths=["apps/**"], rules=["qt-cmake-qml"]),
    ]
    fx.save_registry()


class AgentContextTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        _configure_routes(self.fx)
        self.registry = Registry.load(self.fx.root)

    def tearDown(self) -> None:
        self.fx.close()

    def _resolve(self, route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                 include_shadow=False):
        return resolve_agent_context(
            self.registry,
            route_id=route_id,
            phase=phase,
            changed_paths=list(changed_paths),
            include_shadow=include_shadow,
        )

    def test_text_and_json_share_same_model(self) -> None:
        ctx = self._resolve(include_shadow=True)
        data = ctx.as_dict()
        self.assertEqual(data["context_schema_version"], ctx.context_schema_version)
        self.assertEqual(data["route_id"], "ui.qml")
        self.assertEqual(data["phase"], "implement")
        self.assertEqual(data["changed_paths"], ["apps/a.qml"])
        self.assertEqual(data["blocked"], False)
        # deterministic JSON
        r1 = json.dumps(data, sort_keys=True)
        r2 = json.dumps(ctx.as_dict(), sort_keys=True)
        self.assertEqual(r1, r2)

    def test_route_required_rules_and_skills(self) -> None:
        ctx = self._resolve(include_shadow=True)
        self.assertIn("git-review", ctx.route_required_rules)
        self.assertNotIn("qt-cmake-qml", ctx.route_required_rules)
        self.assertIn("code-review", ctx.route_required_skills)
        self.assertFalse(ctx.blocked)

    def test_conditional_rules_and_skills_preserve_when(self) -> None:
        ctx = self._resolve(include_shadow=True)
        cond_rules = {item["id"]: item["when"] for item in ctx.conditional_rules}
        self.assertEqual(cond_rules["security"], "safety-critical interaction")
        cond_skills = {item["id"]: item["when"] for item in ctx.conditional_skills}
        self.assertEqual(cond_skills["huayan-ui-ux"], "visual change")
        # conditional items must NOT be declared effective
        self.assertNotIn("security", ctx.declared_effective_rule_ids())

    def test_cross_cutting_rules_preserve_applies_when(self) -> None:
        ctx = self._resolve(include_shadow=True)
        cross = {item["id"]: item["applies_when"] for item in ctx.cross_cutting_rules}
        self.assertEqual(cross["security"], "all tasks")
        self.assertEqual(cross["autonomous-execution"], "implementation")
        self.assertNotIn("security", ctx.declared_effective_rule_ids())

    def test_active_shadow_scope_separation(self) -> None:
        # only shadow scope exists in this fixture; default excludes it
        ctx_default = self._resolve(include_shadow=False)
        self.assertEqual(ctx_default.shadow_scoped_rules, ())
        self.assertNotIn("qt-cmake-qml", ctx_default.declared_effective_rule_ids())
        # include_shadow surfaces preview but never effective
        ctx_shadow = self._resolve(include_shadow=True)
        self.assertIn("scope.qt-qml", ctx_shadow.matched_scope_ids)
        self.assertIn("qt-cmake-qml", ctx_shadow.shadow_scoped_rules)
        self.assertIn("qt-cmake-qml", ctx_shadow.assembled_scope_rule_ids)
        self.assertNotIn("qt-cmake-qml", ctx_shadow.declared_effective_rule_ids())

    def test_shadow_never_effective(self) -> None:
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.qt-qml", enforcement="shadow", routes=["ui.qml"],
                   phases=["implement"], paths=["apps/**"], rules=["qt-cmake-qml"]),
            _scope("scope.active-x", enforcement="active", routes=["ui.qml"],
                   phases=["implement"], paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        ctx = self._resolve(include_shadow=True)
        self.assertIn("git-review", ctx.active_scoped_rules)
        self.assertIn("qt-cmake-qml", ctx.shadow_scoped_rules)
        self.assertIn("git-review", ctx.declared_effective_rule_ids())
        self.assertNotIn("qt-cmake-qml", ctx.declared_effective_rule_ids())

    def test_asset_metadata_path_status_bytes_hash(self) -> None:
        ctx = self._resolve(include_shadow=True)
        by_id = {asset.id: asset for asset in ctx.assets}
        self.assertIn("root_contract", by_id)  # AGENTS.md
        self.assertEqual(by_id["root_contract"].category, CATEGORY_ROOT)
        git_rule = by_id["git-review"]
        self.assertEqual(git_rule.category, CATEGORY_ROUTE_RULE)
        self.assertEqual(git_rule.status, "active")
        self.assertGreater(git_rule.bytes, 0)
        self.assertEqual(len(git_rule.sha256), 64)
        skill = by_id["code-review"]
        self.assertEqual(skill.category, CATEGORY_SKILL)
        # conditional rule asset present
        self.assertEqual(by_id["security"].category, CATEGORY_CONDITIONAL_RULE)
        # cross-cutting asset present
        self.assertEqual(by_id["autonomous-execution"].category, CATEGORY_CROSS_CUTTING)
        # shadow scope asset
        self.assertEqual(by_id["qt-cmake-qml"].category, CATEGORY_SHADOW_SCOPE)

    def test_sources_profile_stop_conditions(self) -> None:
        ctx = self._resolve(include_shadow=True)
        self.assertIn("effective UX facts", ctx.semantic_sources)
        self.assertIn("QML", ctx.machine_sources)
        self.assertEqual(ctx.validation_profile, "review")
        self.assertIn("frozen UI change without approval", ctx.stop_conditions)

    def test_changed_path_dedup_and_file_input(self) -> None:
        ctx = self._resolve(changed_paths=["apps/a.qml", "apps/a.qml", "apps/b.qml"],
                            include_shadow=True)
        self.assertEqual(ctx.changed_paths, ("apps/a.qml", "apps/b.qml"))

    def test_unknown_route_phase_invalid_path_fail_closed(self) -> None:
        for kwargs in (
            {"route_id": "no-such"},
            {"phase": "nonsense"},
            {"changed_paths": ["a\\b"]},
            {"changed_paths": ["/abs"]},
            {"changed_paths": ["./rel"]},
        ):
            ctx = self._resolve(**kwargs)
            self.assertTrue(ctx.blocked, kwargs)
            self.assertTrue(ctx.diagnostics, kwargs)

    def test_scope_resolver_conflict_blocked(self) -> None:
        # git-review and security are not mutually conflicting in the fixture by default.
        # Build an explicit conflict pair to prove resolver block propagates.
        self.fx.registry["rules"][0]["conflicts_with"] = ["security"]  # git-review
        self.fx.registry["rules"][1]["conflicts_with"] = ["git-review"]  # security
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.conflict", enforcement="active", routes=["ui.qml"],
                   phases=["implement"], paths=["apps/**"], rules=["git-review", "security"]),
        ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        ctx = self._resolve(include_shadow=True)
        self.assertTrue(ctx.blocked)
        self.assertTrue(any("conflict" in d for d in ctx.diagnostics))

    def test_missing_canonical_asset_fail_closed(self) -> None:
        (self.fx.root / ".agents/rules/qt-cmake-qml.md").unlink()
        self.registry = Registry.load(self.fx.root)
        ctx = self._resolve(include_shadow=True)
        self.assertTrue(ctx.blocked)
        self.assertTrue(any("canonical asset" in d for d in ctx.diagnostics))

    def test_size_summary_matches_asset_bytes(self) -> None:
        ctx = self._resolve(include_shadow=True)
        summary = ctx.size_summary()
        self.assertEqual(summary["total_bytes"], sum(a.bytes for a in ctx.assets))
        self.assertEqual(summary["asset_count"], len(ctx.assets))

    def test_deterministic_ordering_and_serialization(self) -> None:
        r1 = json.dumps(self._resolve(include_shadow=True).as_dict(), sort_keys=True)
        r2 = json.dumps(self._resolve(include_shadow=True).as_dict(), sort_keys=True)
        self.assertEqual(r1, r2)

    def test_phase_does_not_trim_skills(self) -> None:
        # route required skills must stay complete regardless of phase.
        for phase in ("plan", "implement", "review"):
            ctx = self._resolve(phase=phase, include_shadow=True)
            self.assertIn("code-review", ctx.route_required_skills, phase)


if __name__ == "__main__":
    unittest.main()
