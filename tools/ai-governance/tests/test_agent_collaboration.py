"""Tests for the Agent collaboration relay/result contract checker (Issue #1497).

Every negative fixture must fail-closed with a stable AC0xx code; the well-formed
default templates must pass.
"""
from __future__ import annotations

import shutil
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
完整任务目标、范围、验收以 Issue #1497 当前有效内容为准。

完成或阻断后按标准结果格式回复。

## 已有 PR 的整改

任务：Issue #1497 / PR #1310
分支：<branch>

请从仓库根 AGENTS.md 开始，读取 Issue、PR 及最新 Review / 评论。
"""

GOOD_RESULT = """\
# Agent 结果回执信封

## completed / partial

状态：completed
Head：<sha>

完成：
- <item>

验证：
- <core test / checker summary>

阻断：无
需要裁决：无

## blocked / needs-decision / failed

状态：blocked

阻断：
<一句话原因>

已执行：
- <是否修改仓库>

需要裁决：
<需要 Owner / PO 决定的事项；无则写无>
"""

GOOD_RULE = """\
# 跨 AI 协作红线

能引用，不复制；有增量，只写增量。

标准信封模板：.agents/templates/agent-task-relay.md（任务转发）、.agents/templates/agent-result.md（结果回执）。
"""


def _rmtree(p: Path) -> None:
    shutil.rmtree(p, ignore_errors=True)


class CollaborationContractTest(unittest.TestCase):
    def _run(self, relay, result, rule) -> str:
        tmp = Path(tempfile.mkdtemp())
        self.addCleanup(lambda: _rmtree(tmp))
        rly = tmp / "relay.md"
        res = tmp / "result.md"
        rul = tmp / "rule.md"
        rly.write_text(relay if relay is not None else GOOD_RELAY, encoding="utf-8")
        res.write_text(result if result is not None else GOOD_RESULT, encoding="utf-8")
        rul.write_text(rule if rule is not None else GOOD_RULE, encoding="utf-8")
        self._patch(c, "RELAY_TEMPLATE", rly)
        self._patch(c, "RESULT_TEMPLATE", res)
        self._patch(c, "RULE_PATH", rul)
        import contextlib
        import io

        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            c.check(tmp)
        return buf.getvalue()

    def _patch(self, mod, name, val):
        old = getattr(mod, name)
        setattr(mod, name, val)
        self.addCleanup(lambda: setattr(mod, name, old))

    # --- positive: default well-formed assets pass ----------------------
    def test_well_formed_passes(self) -> None:
        out = self._run(None, None, None)
        self.assertNotIn("AC0", out)

    # --- negative: malformed / missing ---------------------------------
    def test_missing_relay_file_fails(self) -> None:
        # Point relay path at a non-existent file.
        tmp = Path(tempfile.mkdtemp())
        self.addCleanup(lambda: _rmtree(tmp))
        missing = tmp / "nope.md"
        self._patch(c, "RELAY_TEMPLATE", missing)
        self._patch(c, "RESULT_TEMPLATE", tmp / "r.md")
        self._patch(c, "RULE_PATH", tmp / "rule.md")
        import contextlib
        import io

        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            c.check(tmp)
        out = buf.getvalue()
        self.assertIn("AC001", out)

    def test_missing_source_ref_fails(self) -> None:
        bad = "# relay\n\n请处理一个任务。\n"
        out = self._run(bad, None, None)
        self.assertIn("AC002", out)

    def test_pr_form_without_review_fails(self) -> None:
        bad = (
            "任务：Issue #1497 / PR #1310\n"
            "分支：<branch>\n"
            "请从仓库根 AGENTS.md 开始处理。\n"
        )
        out = self._run(bad, None, None)
        self.assertIn("AC002", out)

    def test_thick_envelope_fails(self) -> None:
        bad = GOOD_RELAY + "\n\n## In Scope\n- a\n## Out of Scope\n- b\n## 完整验收矩阵\n- c\n"
        out = self._run(bad, None, None)
        self.assertIn("AC003", out)

    def test_forbidden_field_fails(self) -> None:
        bad = GOOD_RELAY + "\n需人工转发给：X\nMANUAL_RELAY_REQUIRED=true\nhandoff_id=1\n"
        out = self._run(bad, None, None)
        self.assertIn("AC004", out)

    # --- negative: result envelope -------------------------------------
    def test_unknown_status_fails(self) -> None:
        bad = GOOD_RESULT.replace("状态：completed", "状态：wip")
        out = self._run(None, bad, None)
        self.assertIn("AC005", out)

    def test_missing_validation_fails(self) -> None:
        bad_lines = [
            ln for ln in GOOD_RESULT.splitlines()
            if not ln.startswith("验证：")
        ]
        out = self._run(None, "\n".join(bad_lines), None)
        self.assertIn("AC006", out)

    def test_missing_decision_fails(self) -> None:
        bad_lines = [
            ln for ln in GOOD_RESULT.splitlines()
            if not ln.startswith("需要裁决：")
        ]
        out = self._run(None, "\n".join(bad_lines), None)
        self.assertIn("AC007", out)

    def test_generic_result_heading_fails(self) -> None:
        bad = GOOD_RESULT.replace("## completed / partial", "## 结果")
        out = self._run(None, bad, None)
        self.assertIn("AC008", out)

    # --- negative: rule wiring -----------------------------------------
    def test_rule_not_wired_fails(self) -> None:
        out = self._run(None, None, "# 跨 AI 协作红线\n\n显式指令即可。\n")
        self.assertIn("AC009", out)


if __name__ == "__main__":
    unittest.main()
