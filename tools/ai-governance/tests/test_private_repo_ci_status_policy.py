"""Fail-closed contract tests for Owner decision #2087.

While skawu/huayan is private, every Agent must treat CI/Actions execution
status as out of bounds. The root contract is the universal startup authority,
so these tests freeze the required wording without querying any CI service.
"""
from __future__ import annotations

import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
ROOT = REPO_ROOT / "AGENTS.md"

HEADING = "#### 5.1.1 私有仓库阶段禁止检测 CI/Actions 状态"
EVIDENCE_TEXT = "CI status not inspected by private-repository policy"


class PrivateRepoCiStatusPolicyTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.text = ROOT.read_text(encoding="utf-8")

    def test_every_agent_reads_root_contract_first(self) -> None:
        self.assertIn("1. 读取 `AGENTS.md`；", self.text)
        self.assertIn("本文件是 Huayan 项目所有 AI Agent 的唯一根入口和最高项目执行契约", self.text)

    def test_private_repo_ci_status_freeze_is_present(self) -> None:
        self.assertIn(HEADING, self.text)
        self.assertIn("仓库 visibility 由 `private` 变为 `public` 之前", self.text)
        self.assertIn("**禁止检测 CI 状态**", self.text)

    def test_execution_status_interfaces_are_explicitly_forbidden(self) -> None:
        for token in (
            "workflow run", "job", "step", "log", "artifact", "check-run",
            "commit combined status",
        ):
            self.assertIn(token, self.text, f"missing forbidden CI status surface: {token}")
        self.assertIn("不得以其他工具或 Agent 绕过本限制", self.text)

    def test_static_workflow_review_and_local_validation_remain_allowed(self) -> None:
        self.assertIn("`.github/workflows/**` 的**静态仓库内容**", self.text)
        self.assertIn("本地 deterministic checker、单元测试、构建、静态分析", self.text)

    def test_no_fake_runtime_classification_and_lower_rules_cannot_override(self) -> None:
        self.assertIn(EVIDENCE_TEXT, self.text)
        self.assertIn("下位旧指令均无效", self.text)
        for runtime_state in (
            "`CONTENT_PASS`", "`CONTENT_FAIL`", "`NOT_RUN`", "`INFRA_FAIL_BEFORE_STEP`",
        ):
            self.assertIn(runtime_state, self.text)


if __name__ == "__main__":
    unittest.main()
