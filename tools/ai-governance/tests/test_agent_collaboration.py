"""Tests for the Agent collaboration relay/result contract checker (Issue #1497)."""
from __future__ import annotations

import contextlib
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_agent_collaboration as c  # noqa: E402

GOOD_RELAY = """\
# Agent 任务转发信封

## 新任务

任务：Issue #1497
仓库：skawu/huayan

请从仓库根 AGENTS.md 开始处理 Issue #1497。
完整任务目标、范围、验收、Git/PR 要求和 Stop conditions 以 Issue #1497 当前有效内容为准。

完成或阻断后按标准结果格式回复。

## 已有 PR 的整改 / 续作

任务：Issue #1497 / PR #1599
分支：<branch>

请从仓库根 AGENTS.md 开始，读取 Issue、PR 及最新 Review / 评论。
本次处理 PR 最新评审中的 <R1～Rn>。
不得扩大当前授权范围；触发 Stop condition 时停止并回写。
"""

GOOD_RESULT = """\
# Agent 结果回执信封

## completed / partial

任务：Issue #<issue> / PR #<pr，如有>
状态：completed | partial
Head：<sha，如产生提交>

完成：
- <最多数条关键完成项>

验证：
- <核心测试 / checker 摘要>

阻断：无 | <说明>
需要裁决：无 | <说明>

## blocked / needs-decision / failed

任务：Issue #<issue> / PR #<pr，如有>
状态：blocked | needs-decision | failed

阻断：
<一句话说明无法继续的直接原因>

已执行：
- <是否修改仓库、是否已回写 Issue/PR>

需要裁决：
<需要 Owner / PO 决定的具体事项；无则写无>
"""

GOOD_RULE = """\
# 跨 AI 协作红线

能引用，不复制；有增量，只写增量。
GitHub Issue/PR 是完整任务事实源。
标准模板：agent-task-relay.md / agent-result.md。
"""

GOOD_README = """\
# AI Governance

ai-collaboration 使用 GitHub Issue/PR 事实源。
模板：agent-task-relay.md / agent-result.md。
"""

GOOD_REGISTRY = json.dumps(
    {
        "validation_profiles": [
            {
                "id": "governance",
                "required_checks": [c.CHECKER_CMD],
            }
        ]
    },
    ensure_ascii=False,
)

GOOD_WORKFLOW = f"""\
jobs:
  smoke:
    steps:
      - name: Check Agent collaboration relay/result contract
        id: collaboration
        run: {c.CHECKER_CMD}
      - name: Fail closed
        env:
          COLLABORATION: ${{{{ steps.collaboration.outcome }}}}
        run: |
          for item in \\
            "collaboration=$COLLABORATION"; do
            test "${{item#*=}}" = success
          done
"""


def _write_fixture(root: Path) -> None:
    files = {
        ".agents/templates/agent-task-relay.md": GOOD_RELAY,
        ".agents/templates/agent-result.md": GOOD_RESULT,
        ".agents/rules/ai-collaboration.md": GOOD_RULE,
        ".agents/README.md": GOOD_README,
        ".agents/registry.json": GOOD_REGISTRY,
        ".github/workflows/ai-governance-smoke.yml": GOOD_WORKFLOW,
    }
    for rel, content in files.items():
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")


def _snapshot(root: Path) -> dict[str, str]:
    result: dict[str, str] = {}
    for path in sorted(p for p in root.rglob("*") if p.is_file()):
        result[path.relative_to(root).as_posix()] = hashlib.sha256(path.read_bytes()).hexdigest()
    return result


class CollaborationContractTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp_ctx = tempfile.TemporaryDirectory()
        self.tmp = Path(self.tmp_ctx.name)
        _write_fixture(self.tmp)

    def tearDown(self) -> None:
        self.tmp_ctx.cleanup()

    def _run(self) -> tuple[int, str]:
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = c.check(self.tmp)
        return rc, buf.getvalue()

    def _rewrite(self, rel: str, transform) -> None:
        path = self.tmp / rel
        path.write_text(transform(path.read_text(encoding="utf-8")), encoding="utf-8")

    def test_well_formed_passes(self) -> None:
        rc, out = self._run()
        self.assertEqual(rc, 0, out)
        self.assertNotIn("AC0", out)

    def test_missing_asset_fails(self) -> None:
        (self.tmp / ".agents/templates/agent-task-relay.md").unlink()
        rc, out = self._run()
        self.assertNotEqual(rc, 0)
        self.assertIn("AC001", out)

    def test_missing_new_task_form_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-task-relay.md",
            lambda text: text.replace("## 新任务", "## 其它任务"),
        )
        _, out = self._run()
        self.assertIn("AC002", out)

    def test_missing_pr_form_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-task-relay.md",
            lambda text: text.replace("## 已有 PR 的整改 / 续作", "## 其它续作"),
        )
        _, out = self._run()
        self.assertIn("AC002", out)

    def test_pr_form_without_latest_review_comment_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-task-relay.md",
            lambda text: text.replace("最新 Review / 评论", "最新信息"),
        )
        _, out = self._run()
        self.assertIn("AC002", out)

    def test_thick_envelope_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-task-relay.md",
            lambda text: text + "\n## In Scope\n- x\n## 完整验收矩阵\n- y\n",
        )
        _, out = self._run()
        self.assertIn("AC003", out)

    def test_forbidden_fields_and_protocol_fail(self) -> None:
        self._rewrite(
            ".agents/templates/agent-task-relay.md",
            lambda text: text + "\n需人工转发给：X\nMANUAL_RELAY_REQUIRED=true\nhandoff_id=1\nprotocol: 1\n",
        )
        _, out = self._run()
        self.assertIn("AC004", out)

    def test_status_enum_unknown_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-result.md",
            lambda text: text.replace("状态：completed | partial", "状态：completed | wip"),
        )
        _, out = self._run()
        self.assertIn("AC005", out)

    def test_status_enum_missing_member_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-result.md",
            lambda text: text.replace(
                "状态：blocked | needs-decision | failed",
                "状态：blocked | needs-decision",
            ),
        )
        _, out = self._run()
        self.assertIn("AC005", out)

    def test_missing_validation_field_fails_even_if_word_remains(self) -> None:
        self._rewrite(
            ".agents/templates/agent-result.md",
            lambda text: text.replace("验证：\n- <核心测试 / checker 摘要>\n", "验证摘要必须简洁。\n"),
        )
        _, out = self._run()
        self.assertIn("AC006", out)

    def test_missing_decision_field_fails_even_if_word_remains(self) -> None:
        self._rewrite(
            ".agents/templates/agent-result.md",
            lambda text: text.replace(
                "需要裁决：\n<需要 Owner / PO 决定的具体事项；无则写无>\n",
                "需要裁决时应说明唯一事项。\n",
            ),
        )
        _, out = self._run()
        self.assertIn("AC007", out)

    def test_generic_result_heading_fails(self) -> None:
        self._rewrite(
            ".agents/templates/agent-result.md",
            lambda text: text.replace("## completed / partial", "## 结果"),
        )
        _, out = self._run()
        self.assertIn("AC008", out)

    def test_rule_wiring_fails_closed(self) -> None:
        self._rewrite(
            ".agents/rules/ai-collaboration.md",
            lambda _text: "# 跨 AI 协作红线\n显式指令即可。\n",
        )
        _, out = self._run()
        self.assertIn("AC009", out)

    def test_readme_wiring_fails_closed(self) -> None:
        self._rewrite(
            ".agents/README.md",
            lambda text: text.replace("agent-result.md", "result.md"),
        )
        _, out = self._run()
        self.assertIn("AC009", out)

    def test_registry_wiring_fails_closed(self) -> None:
        self._rewrite(
            ".agents/registry.json",
            lambda text: text.replace(c.CHECKER_CMD, "python other.py"),
        )
        _, out = self._run()
        self.assertIn("AC009", out)

    def test_smoke_wiring_fails_closed(self) -> None:
        self._rewrite(
            ".github/workflows/ai-governance-smoke.yml",
            lambda text: text.replace('"collaboration=$COLLABORATION"', '"other=$COLLABORATION"'),
        )
        _, out = self._run()
        self.assertIn("AC009", out)

    def test_root_argument_is_honored(self) -> None:
        (self.tmp / ".agents/templates/agent-result.md").unlink()
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = c.main(["--root", str(self.tmp)])
        self.assertNotEqual(rc, 0)
        self.assertIn("AC001", buf.getvalue())

    def test_deterministic_zero_write_zero_bytecode(self) -> None:
        before = _snapshot(self.tmp)
        script = ROOT / "check_agent_collaboration.py"
        env = {**os.environ, "PYTHONDONTWRITEBYTECODE": "1"}
        cmd = [sys.executable, "-B", str(script), "--root", str(self.tmp)]
        first = subprocess.run(cmd, capture_output=True, text=True, env=env, check=False)
        second = subprocess.run(cmd, capture_output=True, text=True, env=env, check=False)
        after = _snapshot(self.tmp)

        self.assertEqual(first.returncode, 0, first.stdout + first.stderr)
        self.assertEqual(second.returncode, 0, second.stdout + second.stderr)
        self.assertEqual(first.stdout, second.stdout)
        self.assertEqual(first.stderr, second.stderr)
        self.assertEqual(before, after)
        self.assertFalse(any(p.name == "__pycache__" for p in self.tmp.rglob("*")))
        self.assertFalse(any(p.suffix == ".pyc" for p in self.tmp.rglob("*")))


class ResultTextValidationTest(unittest.TestCase):
    """Issue #2222: deterministic validation of arbitrary result-envelope text."""

    @staticmethod
    def _has_error(rep, code: str) -> bool:
        return any(it.code == code and it.severity == "ERROR" for it in rep.items)

    def _valid_completed(self) -> str:
        return (
            "任务：Issue #2222\n"
            "状态：completed\n"
            "Head：abc123\n\n"
            "完成：\n- 实现 validate-result\n\n"
            "验证：\n- 新增 targeted tests 通过\n\n"
            "阻断：无\n"
            "需要裁决：无\n"
        )

    def _valid_blocked(self) -> str:
        return (
            "任务：Issue #2222\n"
            "状态：blocked\n\n"
            "阻断：\n依赖未满足\n\n"
            "已执行：\n- 未修改仓库\n\n"
            "需要裁决：\n是否授权新周期\n"
        )

    def test_valid_completed_accepted(self) -> None:
        accepted, _ = c.validate_result_text(self._valid_completed())
        self.assertTrue(accepted)
        rc = c.main(["--validate-result", self._valid_completed()])
        self.assertEqual(rc, 0)

    def test_valid_blocked_accepted(self) -> None:
        accepted, _ = c.validate_result_text(self._valid_blocked())
        self.assertTrue(accepted)
        rc = c.main(["--validate-result", self._valid_blocked()])
        self.assertEqual(rc, 0)

    def test_generic_heading_rejected(self) -> None:
        text = "## 结果\n任务做完了，一切顺利，详见长报告...\n"
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC008"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_missing_status_rejected(self) -> None:
        text = "任务：Issue #2222\n完成：\n- x\n验证：\n- y\n"
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC005"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_invalid_status_rejected(self) -> None:
        text = "任务：Issue #2222\n状态：wip\n完成：\n- x\n验证：\n- y\n"
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC005"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_completed_missing_validation_rejected(self) -> None:
        text = (
            "任务：Issue #2222\n状态：completed\nHead：abc\n\n"
            "完成：\n- x\n\n阻断：无\n需要裁决：无\n"
        )
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC006"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_completed_missing_blocked_and_decision_rejected(self) -> None:
        text = (
            "任务：Issue #2222\n状态：completed\nHead：abc\n\n"
            "完成：\n- x\n\n验证：\n- y\n"
        )
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC006"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_blocked_missing_executed_rejected(self) -> None:
        text = (
            "任务：Issue #2222\n状态：blocked\n\n"
            "阻断：\n依赖未满足\n\n需要裁决：\n是否授权\n"
        )
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC007"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_forbidden_field_handoff_id_rejected(self) -> None:
        text = (
            "任务：Issue #2222\n状态：completed\nHead：abc\n"
            "handoff_id：xyz\n\n完成：\n- x\n\n验证：\n- y\n"
            "阻断：无\n需要裁决：无\n"
        )
        accepted, rep = c.validate_result_text(text)
        self.assertFalse(accepted)
        self.assertTrue(self._has_error(rep, "AC004"))
        self.assertNotEqual(c.main(["--validate-result", text]), 0)

    def test_reject_cli_emits_diagnostics(self) -> None:
        import io
        import contextlib

        text = "## 结果\n任务做完了\n"
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rc = c.main(["--validate-result", text])
        self.assertNotEqual(rc, 0)
        self.assertIn("AC008", buf.getvalue())


if __name__ == "__main__":
    unittest.main()
