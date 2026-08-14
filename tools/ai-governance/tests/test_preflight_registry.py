from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.registry import Registry
from check_atomic_issue import check_precheck_evidence, check_text
from tests.test_governance import VALID_ISSUE, valid_registry


class PreflightRegistryTests(unittest.TestCase):
    def setUp(self) -> None:
        self._temp = tempfile.TemporaryDirectory()
        self.root = Path(self._temp.name)
        data = valid_registry()
        data["validation_profiles"].append(
            {
                "id": "governance",
                "canonical_source": "Registry",
                "required_checks": ["governance"],
            }
        )
        data["task_routes"].append(
            {
                "id": "governance.agent-assets",
                "rules": ["git-review"],
                "skills": ["atomic-task-gate"],
                "semantic_sources": ["AGENTS.md"],
                "machine_sources": ["tools/ai-governance/"],
                "validation_profile": "governance",
                "stop_conditions": ["external tool enablement without Owner Gate"],
            }
        )
        registry_path = self.root / ".agents/registry.json"
        registry_path.parent.mkdir(parents=True, exist_ok=True)
        registry_path.write_text(
            json.dumps(data, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        self.registry = Registry.load(self.root)

    def tearDown(self) -> None:
        self._temp.cleanup()

    @staticmethod
    def codes(reporter) -> set[str]:
        return {item.code for item in reporter.items}

    def check(self, text: str):
        return check_text(
            text,
            registry=self.registry,
            open_pr_check="clear",
            source="preflight.md",
        )

    def check_evidence(self, text: str):
        return check_precheck_evidence(text, source="gate-record.md")

    def test_exact_registry_route_and_profile_pass(self) -> None:
        self.assertEqual(self.check(VALID_ISSUE).error_count, 0)
        quoted = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: `review.pr`")
        quoted = quoted.replace("Validation profile: review", "Validation profile: `review`")
        self.assertEqual(self.check(quoted).error_count, 0)

    def test_invented_route_fails(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: ROUTE-CUSTOM")
        self.assertIn("G019", self.codes(self.check(text)))

    def test_unknown_profile_fails(self) -> None:
        text = VALID_ISSUE.replace("Validation profile: review", "Validation profile: custom")
        self.assertIn("G020", self.codes(self.check(text)))

    def test_route_profile_mismatch_fails(self) -> None:
        text = VALID_ISSUE.replace("Validation profile: review", "Validation profile: governance")
        self.assertIn("G021", self.codes(self.check(text)))

    def test_claimable_task_cannot_be_unresolved(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: unresolved")
        text = text.replace("Validation profile: review", "Validation profile: unresolved")
        self.assertIn("G022", self.codes(self.check(text)))

    def test_route_and_profile_must_resolve_together(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: unresolved")
        self.assertIn("G023", self.codes(self.check(text)))

    def test_non_claimable_task_may_be_unresolved(self) -> None:
        text = VALID_ISSUE.replace("Classification: atomic-task", "Classification: blocked")
        text = text.replace("Claimability: claimable", "Claimability: not-claimable")
        text = text.replace("Route ID: review.pr", "Route ID: unresolved")
        text = text.replace("Validation profile: review", "Validation profile: unresolved")
        text = text.replace("Next action: claim", "Next action: await-owner")
        self.assertEqual(self.check(text).error_count, 0)

    def test_gate_only_execution_word_is_not_a_classification(self) -> None:
        text = VALID_ISSUE.replace("Classification: atomic-task", "Classification: gate-only")
        reporter = self.check(text)
        self.assertIn("G003", self.codes(reporter))

    def test_read_only_execution_mode_does_not_change_atomic_classification(self) -> None:
        text = VALID_ISSUE + "\nExecution mode: read-only Gate + Preflight only; no implementation.\n"
        self.assertEqual(self.check(text).error_count, 0)

    def test_precheck_evidence_rejects_script_name_without_result(self) -> None:
        reporter = self.check_evidence(
            "Machine precheck command: python tools/ai-governance/check_atomic_issue.py --file draft.md\n"
        )
        codes = self.codes(reporter)
        self.assertIn("G025", codes)
        self.assertIn("G026", codes)

    def test_precheck_evidence_accepts_pass_shape(self) -> None:
        reporter = self.check_evidence(
            "Machine precheck command: python tools/ai-governance/check_atomic_issue.py --file draft.md --open-pr-check clear\n"
            "Machine precheck result: PASS\n"
            "Machine precheck exit code: 0\n"
            "Machine precheck diagnostics: none\n"
        )
        self.assertEqual(reporter.error_count, 0)

    def test_precheck_evidence_accepts_fail_shape_with_diagnostics(self) -> None:
        reporter = self.check_evidence(
            "Machine precheck command: python tools/ai-governance/check_atomic_issue.py --file draft.md --open-pr-check overlap\n"
            "Machine precheck result: FAIL\n"
            "Machine precheck exit code: 1\n"
            "Machine precheck diagnostics: G018 open PR overlap\n"
        )
        self.assertEqual(reporter.error_count, 0)

    def test_precheck_evidence_rejects_result_exit_code_mismatch(self) -> None:
        reporter = self.check_evidence(
            "Machine precheck command: python tools/ai-governance/check_atomic_issue.py --file draft.md\n"
            "Machine precheck result: PASS\n"
            "Machine precheck exit code: 1\n"
            "Machine precheck diagnostics: none\n"
        )
        self.assertIn("G027", self.codes(reporter))

    def test_failed_precheck_requires_diagnostics(self) -> None:
        reporter = self.check_evidence(
            "Machine precheck command: python tools/ai-governance/check_atomic_issue.py --file draft.md\n"
            "Machine precheck result: FAIL\n"
            "Machine precheck exit code: 1\n"
            "Machine precheck diagnostics: none\n"
        )
        self.assertIn("G028", self.codes(reporter))

    def test_root_preflight_template_splits_route_id_field(self) -> None:
        # 回归守卫：根 AGENTS.md §4 强制 Preflight 模板必须提供独立
        # 「任务类型：」与「Route ID：」，不得再使用组合字段「任务类型 / Route ID：」。
        agents = (ROOT.parent.parent / "AGENTS.md").read_text(encoding="utf-8")
        self.assertNotIn(
            "任务类型 / Route ID：",
            agents,
            "根 AGENTS.md 不得再使用组合字段「任务类型 / Route ID：」",
        )
        self.assertIn("任务类型：", agents)
        self.assertIn("Route ID：", agents)

    def test_root_template_route_id_is_machine_parseable(self) -> None:
        # 用根模板字段风格（独立 Route ID：）构造预检草稿，证明机器解析器
        # 能正确解析独立 Route ID 字段，正向预检不再产生 G005。
        draft = (
            "# Test\n\n"
            "## 目标\nOne goal.\n\n"
            "## 允许修改范围\n- a\n\n"
            "## 禁止修改范围\n- b\n\n"
            "## 验收标准\n- pass\n\n"
            "## 依赖\n- none\n\n"
            "## 停止条件\n- scope drift\n\n"
            "- Classification: atomic-task\n"
            "- Claimability: claimable\n"
            "- 任务类型：feature\n"
            "- Route ID：governance.agent-assets\n"
            "- Validation profile：governance\n"
            "- Owner Gate：not-required\n"
            "- Next action: claim\n"
        )
        reporter = self.check(draft)
        self.assertEqual(reporter.error_count, 0)
        self.assertNotIn("G005", self.codes(reporter))

    def test_combined_route_id_field_is_rejected(self) -> None:
        # 回归守卫：组合字段「任务类型 / Route ID：」必须被 checker 拒绝（G005），
        # 确保拆分是机器解析契约的硬要求，而非偶然。
        draft = VALID_ISSUE.replace("Route ID: review.pr", "任务类型 / Route ID: review.pr")
        self.assertIn("G005", self.codes(self.check(draft)))


if __name__ == "__main__":
    unittest.main()
