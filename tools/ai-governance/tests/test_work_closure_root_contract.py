from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_agent_root_contract as checker

ROOT_WITH_POINTER = """# Huayan AI Agent 唯一根契约

## 1. 项目身份

Huayan 是模型驱动工业应用平台。

## 3. Registry 驱动的启动协议

task_routes 选择。

## 4. Atomic Task Gate、Owner Gate 与 Preflight

Atomic Task Gate 执行。

工作收口是 Atomic Task 硬约束，见 `.agents/rules/autonomous-execution.md` A~D：收敛到单一可验证 Round（Max Rounds<=5），命中 DoD hard-stop 即停；范围漂移/越权须回写并停止。

## 5.1 GitHub 与任务

Owner Gate 执行。

## 7. Definition of Done

Definition of Done 完成。

## 8. 详细资产入口

tools/ai-governance 资产。
"""

RULE_WITH_MECHANISM = """# Autonomous Execution

## A. Work Closure Gate（工作收口门）

Work Closure Gate 是 Atomic Task 硬约束。Max Rounds <= 5。decision 枚举：continue / closure / blocked。

## B. Scope Drift Guard（范围漂移守卫）

Scope Drift 命中即 blocked。

## C. Long-task Convergence Gate（长任务收敛门）

Long-task Convergence Gate 收敛判定，NOT-RUN 记录。

## D. Closure Record（收口记录）

Closure Record 回写证据。
"""

RULE_MISSING_MECHANISM = """# Autonomous Execution

## A. 实现推进

连续推进到实现与自测闭环。
"""

REGISTRY_JSON = (
    '{"task_routes":{},"validation_profiles":{},"scopes":[],"skills":[],"phase_enum":[],'
    '"governance":{"preflight":{"required_fields":[]},"bootstrap_fallback":[]}}'
)


def _build_repo(root_dir: Path, root_text: str, rule_text: str) -> Path:
    (root_dir / "AGENTS.md").write_text(root_text, encoding="utf-8")
    rules_dir = root_dir / ".agents" / "rules"
    rules_dir.mkdir(parents=True, exist_ok=True)
    (rules_dir / "autonomous-execution.md").write_text(rule_text, encoding="utf-8")
    agents = root_dir / ".agents"
    agents.mkdir(parents=True, exist_ok=True)
    (agents / "registry.json").write_text(REGISTRY_JSON, encoding="utf-8")
    return root_dir


class WorkClosureRootContractTest(unittest.TestCase):
    def test_positive_pointer_and_mechanism_pass(self):
        with tempfile.TemporaryDirectory() as td:
            repo = _build_repo(Path(td), ROOT_WITH_POINTER, RULE_WITH_MECHANISM)
            reporter = checker.check(repo)
            codes = [d.code for d in reporter.items if d.severity == "ERROR"]
            self.assertEqual([c for c in codes if c in ("R050", "R051")], [],
                             f"unexpected Work Closure errors: {codes}")

    def test_root_missing_pointer_fails_closed(self):
        with tempfile.TemporaryDirectory() as td:
            root_no_pointer = ROOT_WITH_POINTER.replace("工作收口是", "实现推进是")
            repo = _build_repo(Path(td), root_no_pointer, RULE_WITH_MECHANISM)
            reporter = checker.check(repo)
            codes = [d.code for d in reporter.items if d.severity == "ERROR"]
            self.assertIn("R050", codes)

    def test_rule_missing_mechanism_fails_closed(self):
        with tempfile.TemporaryDirectory() as td:
            repo = _build_repo(Path(td), ROOT_WITH_POINTER, RULE_MISSING_MECHANISM)
            reporter = checker.check(repo)
            codes = [d.code for d in reporter.items if d.severity == "ERROR"]
            self.assertIn("R051", codes)


if __name__ == "__main__":
    unittest.main()
