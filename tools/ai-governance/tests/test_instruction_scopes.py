from __future__ import annotations

import copy
import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.registry import (
    PHASE_ENUM,
    SCHEMA_VERSION,
    Registry,
    resolve_instruction_scopes,
    validate_path_pattern,
    path_pattern_matches,
    collect_scope_validation,
    collect_conflict_validation,
)
from agent_governance.registry import validate_registry
from tests.test_governance import Fixture
import check_agent_instruction_scopes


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


class InstructionScopeTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        # Fixture routes: review.pr, governance.agent-assets (in preflight test only).
        # Add a couple of task routes and a needs-review rule for scope tests.
        self.fx.registry["task_routes"].append(
            {
                "id": "ui.qml",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        )
        self.fx.registry["task_routes"].append(
            {
                "id": "code.cpp",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        )
        self.fx.registry["rules"].append(
            {
                "id": "huayan-project",
                "path": ".agents/rules/huayan-project-rules.md",
                "status": "needs-review",
                "owner": "owner",
                "risk": "low",
                "conflicts_with": [],
            }
        )
        self.fx.write(".agents/rules/huayan-project-rules.md", "# Rule\n")
        self.fx.registry["rules"].append(
            {
                "id": "documentation-governance",
                "path": ".agents/rules/documentation-governance.md",
                "status": "active",
                "owner": "owner",
                "risk": "high",
                "conflicts_with": [],
            }
        )
        self.fx.write(".agents/rules/documentation-governance.md", "# Rule\n")
        self.fx.registry["rules"].append(
            {
                "id": "qt-cmake-qml",
                "path": ".agents/rules/qt-cmake-qml.md",
                "status": "active",
                "owner": "owner",
                "risk": "high",
                "conflicts_with": [],
            }
        )
        self.fx.write(".agents/rules/qt-cmake-qml.md", "# Rule\n")
        self.fx.registry["task_routes"].append(
            {
                "id": "docs.formal",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        )
        self.fx.registry["task_routes"].append(
            {
                "id": "governance.agent-assets",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["AGENTS.md"],
                "machine_sources": ["tools/ai-governance/"],
                "validation_profile": "review",
                "stop_conditions": ["external tool enablement without Owner Gate"],
            }
        )
        self.fx.registry["task_routes"].append(
            {
                "id": "architecture.design",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        )
        self.fx.registry["task_routes"].append(
            {
                "id": "build.cmake",
                "rules": ["git-review"],
                "skills": ["code-review"],
                "semantic_sources": ["Issue"],
                "machine_sources": ["diff"],
                "validation_profile": "review",
                "stop_conditions": ["missing diff"],
            }
        )
        self.fx.registry["governance_policies"]["required_routes"] = [
            "review.pr", "ui.qml", "code.cpp", "docs.formal",
            "governance.agent-assets", "architecture.design", "build.cmake",
        ]
        # mirror the required initial shadow scopes so the fixture is a valid
        # governance registry and the completeness checker passes
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.governance-assets", routes=["governance.agent-assets"],
                   phases=list(PHASE_ENUM),
                   paths=[".agents/**", "tools/ai-governance/**"],
                   rules=["documentation-governance", "git-review"]),
            _scope("scope.qt-qml", routes=["ui.qml", "build.cmake", "review.pr"],
                   phases=["implement", "validate", "review"],
                   paths=["apps/**", "**/*.qml", "**/resources.qrc", "**/qmldir"],
                   rules=["qt-cmake-qml"]),
            _scope("scope.formal-docs", routes=["docs.formal", "architecture.design", "review.pr"],
                   phases=["plan", "implement", "validate", "review"],
                   paths=["docs/**", "tools/docs/**"],
                   rules=["documentation-governance"]),
            _scope("scope.review", routes=["review.pr"], phases=["review"],
                   rules=["git-review"]),
            _scope("scope.cpp-core-shadow-gap", routes=["code.cpp", "architecture.design", "review.pr"],
                   phases=["implement", "validate", "review"],
                   paths=["src/foundation/**", "src/domain/**", "src/application/**"],
                   rules=["huayan-project"]),
        ]
        self.fx.save_registry()

    def tearDown(self) -> None:
        self.fx.close()

    @staticmethod
    def codes(reporter) -> set[str]:
        return {item.code for item in reporter.items}

    def _resolve(self, route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",), include_shadow=False):
        return resolve_instruction_scopes(
            Registry.load(self.fx.root),
            route_id=route_id,
            phase=phase,
            changed_paths=list(changed_paths),
            include_shadow=include_shadow,
        )

    def test_main_registry_scopes_pass(self) -> None:
        # 1. 当前主 Registry 通过（fixture setUp 已装配完整 5 个初始 shadow scope）
        self.assertEqual(check_agent_instruction_scopes.check(self.fx.root).error_count, 0)

    def test_default_resolution_excludes_shadow(self) -> None:
        # 2. 默认解析不返回 shadow
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.qt-qml", routes=["ui.qml"], phases=["implement"],
                   paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        result = self._resolve(include_shadow=False)
        self.assertEqual(result.matched_scope_ids, ())
        self.assertEqual(result.assembled_rule_ids, ())

    def test_include_shadow_returns_scope_rule_source(self) -> None:
        # 3. include_shadow 返回正确 scope/rule/source
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.qt-qml", routes=["ui.qml"], phases=["implement"],
                   paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        result = self._resolve(include_shadow=True)
        self.assertIn("scope.qt-qml", result.matched_scope_ids)
        self.assertIn("git-review", result.assembled_rule_ids)
        self.assertIn(("git-review", "scope.qt-qml"), result.rule_sources)
        self.assertFalse(result.blocked)

    def test_selector_categories(self) -> None:
        # 4. route-only、phase-only、path-only 和组合 selector
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.route-only", routes=["ui.qml"], rules=["git-review"]),
            _scope("scope.phase-only", phases=["implement"], rules=["git-review"]),
            _scope("scope.path-only", paths=["**/main.cpp"], rules=["git-review"]),
            _scope("scope.combined", routes=["ui.qml"], phases=["implement"],
                   paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        result = self._resolve(route_id="ui.qml", phase="implement",
                               changed_paths=["apps/a.qml", "src/main.cpp"], include_shadow=True)
        for sid in ("scope.route-only", "scope.phase-only", "scope.path-only", "scope.combined"):
            self.assertIn(sid, result.matched_scope_ids, sid)

    def test_path_case_sensitive(self) -> None:
        # 5. changed paths 大小写敏感
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.path", routes=["ui.qml"], paths=["Apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        # lowercase "apps/a.qml" must NOT match "Apps/**"
        result = self._resolve(changed_paths=["apps/a.qml"], include_shadow=True)
        self.assertEqual(result.matched_scope_ids, ())

    def test_additive_union_dedup(self) -> None:
        # 6. 多 scope additive union、稳定去重
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.a", routes=["ui.qml"], paths=["apps/**"], rules=["git-review"]),
            _scope("scope.b", routes=["ui.qml"], paths=["apps/**"], rules=["git-review", "security"]),
        ]
        self.fx.save_registry()
        result = self._resolve(include_shadow=True)
        self.assertEqual(result.assembled_rule_ids, ("git-review", "security"))
        self.assertFalse(result.blocked)

    def test_unknown_route_phase_rule_scope_rejected(self) -> None:
        # 7. unknown route/phase/rule
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.bad", routes=["no-such-route"], rules=["no-such-rule"]),
            _scope("scope.badphase", phases=["nonsense"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        codes = self.codes(check_agent_instruction_scopes.check(self.fx.root))
        self.assertIn("S010", codes)  # unknown route
        self.assertIn("S017", codes)  # unknown rule
        self.assertIn("S012", codes)  # unknown phase

    def test_unsafe_glob_rejected(self) -> None:
        # 8. unsafe glob：absolute、..、backslash、./、!
        self.assertFalse(validate_path_pattern("/abs/x"))
        self.assertFalse(validate_path_pattern("a/../b"))
        self.assertFalse(validate_path_pattern("a\\b"))
        self.assertFalse(validate_path_pattern("./a"))
        self.assertFalse(validate_path_pattern("!a"))
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.bad", paths=["/abs/x", "a/../b", "a\\b", "./a", "!a"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        # shared collector consolidates any unsafe pattern to one bad-path-pattern
        # category; the checker maps it to S105.
        self.assertIn("S105", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_active_scope_needs_review_rule_rejected(self) -> None:
        # 9. active scope 引用 needs-review Rule 拒绝
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.active-bad", enforcement="active", routes=["code.cpp"],
                   paths=["src/**"], rules=["huayan-project"]),
        ]
        self.fx.save_registry()
        self.assertIn("S018", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_shadow_scope_needs_review_rule_allowed(self) -> None:
        # 10. shadow scope 引用 needs-review Rule 允许
        # fixture 的 scope.cpp-core-shadow-gap 已是 shadow 且引用 needs-review 的 huayan-project
        self.assertEqual(check_agent_instruction_scopes.check(self.fx.root).error_count, 0)

    def test_embedded_content_override_exclude_rejected(self) -> None:
        # 11. embedded content/override/exclude 拒绝
        scope = _scope("scope.qt-qml", routes=["ui.qml"], rules=["git-review"])
        scope["content"] = "# embedded"
        scope["override"] = {"git-review": "x"}
        scope["exclude_rules"] = ["security"]
        self.fx.registry["instruction_scopes"] = [scope]
        self.fx.save_registry()
        self.assertTrue({"S007"} <= self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_conflicts_unknown_self_asymmetric_rejected(self) -> None:
        # 12. conflicts_with unknown/self/asymmetric
        # unknown target
        self.fx.registry["rules"][0]["conflicts_with"] = ["missing"]
        self.fx.save_registry()
        self.assertIn("S023", self.codes(check_agent_instruction_scopes.check(self.fx.root)))
        # self conflict
        self.fx.registry["rules"][0]["conflicts_with"] = ["git-review"]
        self.fx.save_registry()
        self.assertIn("S022", self.codes(check_agent_instruction_scopes.check(self.fx.root)))
        # asymmetric
        self.fx.registry["rules"][0]["conflicts_with"] = ["security"]
        self.fx.save_registry()
        self.assertIn("S024", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_explicit_conflict_blocks_resolution(self) -> None:
        # 13. 匹配显式冲突后 blocked
        self.fx.registry["rules"][0]["conflicts_with"] = ["security"]
        self.fx.registry["rules"][1]["conflicts_with"] = ["git-review"]
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.conflict", routes=["ui.qml"], paths=["apps/**"],
                   rules=["git-review", "security"]),
        ]
        self.fx.save_registry()
        result = self._resolve(include_shadow=True)
        self.assertTrue(result.blocked)
        self.assertTrue(any("conflict" in d for d in result.diagnostics))
        # symmetric pair present: checker should pass structure but resolution blocks
        codes = self.codes(check_agent_instruction_scopes.check(self.fx.root))
        self.assertNotIn("S025", codes)  # resolution conflict WAS blocked, so no S025

    def test_retired_scope_not_resolved(self) -> None:
        # I1: retired scope keeps selectors/rules as audit facts, passes the
        # schema checker (no R076/S019 mutual-exclusion), and is unconditionally
        # skipped by the resolver even with include_shadow=True.
        self.fx.registry["instruction_scopes"] = self.fx.registry["instruction_scopes"] + [
            _scope("scope.retired", enforcement="retired", routes=["ui.qml"],
                   phases=["implement"], paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        # retired scope must pass the shared schema collector
        self.assertEqual(check_agent_instruction_scopes.check(self.fx.root).error_count, 0)
        # resolver must never match it, even with include_shadow
        result = self._resolve(include_shadow=True)
        self.assertNotIn("scope.retired", result.matched_scope_ids)
        self.assertFalse(result.blocked)

    def test_resolver_fail_closed_unknown_route(self) -> None:
        # I2: unknown route_id must fail closed with empty assembly + blocked
        result = self._resolve(route_id="no-such-route", phase="implement",
                               changed_paths=["apps/a.qml"], include_shadow=True)
        self.assertTrue(result.blocked)
        self.assertEqual(result.assembled_rule_ids, ())
        self.assertTrue(any("unknown route_id" in d for d in result.diagnostics))

    def test_resolver_fail_closed_unknown_phase(self) -> None:
        # I2: unknown phase must fail closed
        result = self._resolve(route_id="ui.qml", phase="nonsense",
                               changed_paths=["apps/a.qml"], include_shadow=True)
        self.assertTrue(result.blocked)
        self.assertEqual(result.assembled_rule_ids, ())
        self.assertTrue(any("unknown phase" in d for d in result.diagnostics))

    def test_resolver_fail_closed_invalid_changed_path(self) -> None:
        # I2: non-repo-relative POSIX changed paths fail closed; no silent fixing
        for bad in ("a\\b", "/abs", "C:/abs", "./rel", "a/../b"):
            result = self._resolve(route_id="ui.qml", phase="implement",
                                   changed_paths=[bad], include_shadow=True)
            self.assertTrue(result.blocked, bad)
            self.assertEqual(result.assembled_rule_ids, (), bad)
            self.assertTrue(any("invalid changed path" in d for d in result.diagnostics), bad)

    def test_resolver_accepts_valid_repo_relative_paths(self) -> None:
        # I2: valid repo-relative POSIX paths (including leading dot dirs) resolve normally
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.gh", routes=["review.pr"], phases=["review"],
                   paths=[".github/workflows/ai-governance*.yml"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        result = resolve_instruction_scopes(
            Registry.load(self.fx.root),
            route_id="review.pr", phase="review",
            changed_paths=[".github/workflows/ai-governance-smoke.yml"],
            include_shadow=True,
        )
        self.assertFalse(result.blocked)
        self.assertIn("scope.gh", result.matched_scope_ids)

    def test_scope_conflict_validation_shared_consistency(self) -> None:
        # I4: core validate_registry and the dedicated checker share the same
        # scope/conflict collectors and must flag the same defect set.
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.bad", routes=["no-such-route", 42], phases=["nonsense"],
                   paths=["/abs", "./x"], rules=["no-such-rule", "no-such-rule", 7]),
            _scope("scope.retired", enforcement="retired", routes=["ui.qml"],
                   rules=["git-review"]),
        ]
        self.fx.registry["rules"][0]["conflicts_with"] = ["missing", "missing"]
        self.fx.save_registry()

        # shared collectors are the single source of truth
        scope_categories = {c for c, _, _ in collect_scope_validation(Registry.load(self.fx.root))}
        conflict_categories = {c for c, _, _ in collect_conflict_validation(Registry.load(self.fx.root))}
        self.assertIn("unknown-route", scope_categories)
        self.assertIn("route-non-text", scope_categories)
        self.assertIn("unknown-phase", scope_categories)
        self.assertIn("bad-path-pattern", scope_categories)
        self.assertIn("unknown-rule", scope_categories)
        self.assertIn("duplicate-rule", scope_categories)
        self.assertIn("rules-non-text", scope_categories)
        self.assertIn("duplicate", conflict_categories)
        self.assertIn("unknown", conflict_categories)

        # both entry points must report errors on the same defective fixture
        core_codes = {item.code for item in validate_registry(Registry.load(self.fx.root))}
        checker_codes = self.codes(check_agent_instruction_scopes.check(self.fx.root))
        self.assertTrue(core_codes & {"R069", "R070", "R072", "R073", "R076", "R077", "R078", "R080"})
        self.assertTrue(checker_codes & {"S010", "S009", "S012", "S105", "S017", "S016", "S015", "S023"})

    def test_retired_scope_passes_schema_collector(self) -> None:
        # I1: retired scope with rules/selectors retained as audit facts passes
        # the shared schema collector (no mutual-exclusion error).
        self.fx.registry["instruction_scopes"] = self.fx.registry["instruction_scopes"] + [
            _scope("scope.retired-audit", enforcement="retired", routes=["ui.qml"],
                   phases=["implement"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        categories = {c for c, _, _ in collect_scope_validation(Registry.load(self.fx.root))}
        self.assertNotIn("rules-not-list-empty", categories)
        self.assertEqual(check_agent_instruction_scopes.check(self.fx.root).error_count, 0)

    def test_initial_shadow_completeness(self) -> None:
        # 14. 初始 shadow scopes 完整性（回归）：真实 registry 必须含全部 5 个 shadow scope
        repo_root = ROOT.parents[1]
        registry = Registry.load(repo_root)
        scopes = {s.get("id"): s for s in registry.scopes()}
        required = {
            "scope.governance-assets",
            "scope.qt-qml",
            "scope.formal-docs",
            "scope.review",
            "scope.cpp-core-shadow-gap",
        }
        self.assertEqual(set(scopes), required)
        for sid in required:
            self.assertEqual(scopes[sid].get("enforcement"), "shadow", sid)

    def test_schema_v2_rejected(self) -> None:
        self.fx.registry["schema_version"] = 2
        self.fx.save_registry()
        self.assertIn("S028", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_current_schema_version_passes(self) -> None:
        # Owner 2026-08-06 (Issue #1298 expansion): the version gate derives from
        # SCHEMA_VERSION. The current schema version must NOT trigger S028, while
        # an older version (test_schema_v2_rejected) must still fail closed.
        self.assertEqual(self.fx.registry["schema_version"], SCHEMA_VERSION)
        self.assertNotIn("S028", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_phase_enum_mismatch_rejected(self) -> None:
        self.fx.registry["phase_enum"] = ["intake", "plan"]
        self.fx.save_registry()
        self.assertIn("S029", self.codes(check_agent_instruction_scopes.check(self.fx.root)))

    def test_basename_glob_matches(self) -> None:
        # I3: fixed-directory basename glob only matches direct children
        self.assertTrue(path_pattern_matches(".github/workflows/ai-governance*.yml",
                                             ".github/workflows/ai-governance-smoke.yml"))
        self.assertFalse(path_pattern_matches(".github/workflows/ai-governance*.yml",
                                              ".github/workflows/other.yml"))
        # direct-child PASS
        self.assertTrue(path_pattern_matches(".github/workflows/ai-governance*.yml",
                                             ".github/workflows/ai-governance-check.yml"))
        # nested-child FAIL: subdir must not match the fixed-directory glob
        self.assertFalse(path_pattern_matches(".github/workflows/ai-governance*.yml",
                                              ".github/workflows/subdir/ai-governance-x.yml"))
        self.assertFalse(path_pattern_matches(".github/workflows/ai-governance*.yml",
                                              ".github/workflows/deep/nested/ai-governance-x.yml"))


class F28BranchLifecycleScopeResolutionTest(unittest.TestCase):
    """F28 (#2812): the branch-lifecycle workflow resolves the governance scope.

    Migration check against the REAL registry: the exact F28 workflow path must
    hit ``scope.governance-assets`` and assemble its rules, while a similar but
    ungoverned workflow must NOT be pulled into the governance scope.
    """

    WORKFLOW = ".github/workflows/ai-branch-lifecycle.yml"
    UNRELATED = ".github/workflows/unrelated-product.yml"
    REPO_ROOT = Path(__file__).resolve().parents[1].parents[1]

    def setUp(self) -> None:
        self.registry = Registry.load(self.REPO_ROOT)

    def _resolve(self, changed_path: str):
        return resolve_instruction_scopes(
            self.registry, route_id="governance.agent-assets",
            phase="implement", changed_paths=[changed_path],
            include_shadow=True)

    def test_branch_lifecycle_workflow_hits_the_governance_scope(self) -> None:
        resolution = self._resolve(self.WORKFLOW)
        self.assertFalse(resolution.blocked, resolution.diagnostics)
        self.assertIn("scope.governance-assets", resolution.matched_scope_ids)
        self.assertEqual(["documentation-governance", "git-review"],
                         sorted(resolution.assembled_rule_ids))

    def test_unrelated_product_workflow_is_not_governance_scope(self) -> None:
        resolution = self._resolve(self.UNRELATED)
        self.assertNotIn("scope.governance-assets",
                         resolution.matched_scope_ids)

    def test_governance_workflow_glob_is_not_widened(self) -> None:
        for scope in self.registry.data["instruction_scopes"]:
            if scope.get("id") == "scope.governance-assets":
                paths = scope["selectors"]["paths"]
                self.assertNotIn(".github/workflows/**", paths)
                self.assertNotIn(".github/**", paths)
                self.assertIn(self.WORKFLOW, paths)


if __name__ == "__main__":
    unittest.main()
