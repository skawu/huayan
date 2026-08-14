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

POLICY_MARKER = "**私有仓库 CI 状态冻结**"
EVIDENCE_TEXT = "CI status not inspected by private-repository policy"


class PrivateRepoCiStatusPolicyTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.text = ROOT.read_text(encoding="utf-8")

    def test_every_agent_reads_root_contract_first(self) -> None:
        self.assertIn("1. 读取 `AGENTS.md`；", self.text)
        self.assertIn("本文件是 Huayan 项目所有 AI Agent 的唯一根入口和最高项目执行契约", self.text)

    def test_private_repo_ci_status_freeze_is_present(self) -> None:
        self.assertIn(POLICY_MARKER, self.text)
        self.assertIn("`skawu/huayan` 为 `private` 时", self.text)
        self.assertIn("所有 Agent 禁止读取、查询、轮询、判断或汇报 CI/Actions/Checks 运行状态", self.text)

    def test_execution_status_interfaces_are_explicitly_forbidden(self) -> None:
        for token in (
            "run/job/step/log/artifact/check-run/commit status",
            "Validation", "Review", "Ready", "Merge",
        ):
            self.assertIn(token, self.text, f"missing frozen CI boundary: {token}")
        self.assertIn("不得借其它工具/Agent 绕过", self.text)

    def test_static_workflow_review_and_local_validation_remain_allowed(self) -> None:
        self.assertIn("仅允许静态审查 workflow 文件和执行本地验证", self.text)

    def test_public_transition_and_lower_instructions_are_explicit(self) -> None:
        self.assertIn(EVIDENCE_TEXT, self.text)
        self.assertIn("仅确认 visibility=`public` 后恢复", self.text)
        self.assertIn("private 期间下位 CI 检查指令无效", self.text)


if __name__ == "__main__":
    unittest.main()
