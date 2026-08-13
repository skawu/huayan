#!/usr/bin/env python3
"""Check the Agent collaboration relay/result contract (Issue #1497).

This checker is fail-closed and only inspects **repository-observable assets**:

  * ``.agents/templates/agent-task-relay.md``   - standard task-relay envelope
  * ``.agents/templates/agent-result.md``       - standard result-receipt envelope
  * ``.agents/rules/ai-collaboration.md``       - cross-cutting rule that must
                                                  register the lightweight protocol

It deliberately does **NOT** claim to scan or intercept arbitrary chat messages;
real Agent behaviour is validated by separate regression / adversarial samples
(see Issue #1500). Semantic gates rely on structural fields and forbidden
duplicated-task-body structures, never on fragile byte/line maxima.

Stable error codes (fail-closed):

  AC001 malformed                template missing / unreadable
  AC002 missing-source-ref       relay template does not reference AGENTS.md + Issue/PR
  AC003 thick-envelope           template embeds forbidden heavy second task body
  AC004 forbidden-field          template carries 需人工转发给 / MANUAL_RELAY_REQUIRED /
                                  handoff_id / mandatory protocol field
  AC005 unknown-status           result status enum contains a non-allowed value
  AC006 missing-validation       completed/partial lacks a 验证 section
  AC007 missing-decision         blocked/needs-decision lacks 阻断 / 需要裁决
  AC008 generic-result-heading  uses generic '## 结果' instead of 状态
  AC009 rule-not-wired           ai-collaboration.md does not register the protocol
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter  # noqa: E402

REPO_ROOT = SCRIPT_DIR.parent.parent
TEMPLATES_DIR = REPO_ROOT / ".agents" / "templates"
RULE_PATH = REPO_ROOT / ".agents" / "rules" / "ai-collaboration.md"

RELAY_TEMPLATE = TEMPLATES_DIR / "agent-task-relay.md"
RESULT_TEMPLATE = TEMPLATES_DIR / "agent-result.md"

# Allowed result status enum (closed set).
ALLOWED_STATUS = {"completed", "partial", "blocked", "needs-decision", "failed"}

# Forbidden heavy second-task-body markers (would duplicate Issue/PR content).
FORBIDDEN_HEAVY = (
    "In Scope",
    "Out of Scope",
    "完整验收矩阵",
    "Stop conditions 全文",
    "Stop condition 全文",
)

# Forbidden default fields that indicate the obsolete heavyweight handoff schema.
FORBIDDEN_FIELDS = (
    "需人工转发给",
    "MANUAL_RELAY_REQUIRED",
    "handoff_id",
)


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def _matrix_relay(relay: str, reporter: Reporter) -> None:
    """AC002/AC003/AC004 for the task-relay template."""
    # AC002: must reference AGENTS.md and an Issue/PR form.
    if "AGENTS.md" not in relay:
        reporter.error(
            "AC002",
            "agent-task-relay.md 未引用 AGENTS.md（请从仓库根 AGENTS.md 开始）",
            str(RELAY_TEMPLATE),
        )
    if "Issue #" not in relay and "PR #" not in relay:
        reporter.error(
            "AC002",
            "agent-task-relay.md 未提供 Issue/PR 引用形态",
            str(RELAY_TEMPLATE),
        )
    # PR-remediation form must require reading the latest Review/comment.
    if "PR #" in relay and "Review" not in relay and "评论" not in relay:
        reporter.error(
            "AC002",
            "agent-task-relay.md 的 PR 整改形态未要求读取最新 Review/评论",
            str(RELAY_TEMPLATE),
        )
    # AC003: forbidden heavy second-task-body structure.
    for marker in FORBIDDEN_HEAVY:
        if marker in relay:
            reporter.error(
                "AC003",
                f"agent-task-relay.md 内嵌厚重第二任务正文标记：{marker}",
                str(RELAY_TEMPLATE),
            )
    # AC004: forbidden default fields.
    for field in FORBIDDEN_FIELDS:
        if field in relay:
            reporter.error(
                "AC004",
                f"agent-task-relay.md 默认出现禁止字段：{field}",
                str(RELAY_TEMPLATE),
            )


def _matrix_result(result: str, reporter: Reporter) -> None:
    """AC004/AC005/AC006/AC007/AC008 for the result-receipt template."""
    # AC004: forbidden default fields.
    for field in FORBIDDEN_FIELDS:
        if field in result:
            reporter.error(
                "AC004",
                f"agent-result.md 默认出现禁止字段：{field}",
                str(RESULT_TEMPLATE),
            )
    # AC008: generic '## 结果' heading instead of 状态.
    if re.search(r"^##\s*结果\s*$", result, re.MULTILINE):
        reporter.error(
            "AC008",
            "agent-result.md 使用泛化 '## 结果' 代替 '状态'",
            str(RESULT_TEMPLATE),
        )
    # AC005: status enum must be exactly the allowed closed set.
    # Only flag explicit assignment lines ("状态：<value>") whose leading token is
    # not an allowed value. Descriptive lines such as "状态值限定为：" are ignored.
    for m in re.finditer(r"^状态[:：]\s*(\S+)", result, re.MULTILINE):
        lead = m.group(1).strip().strip("|")
        first = lead.split("|")[0].strip()
        if first and first not in ALLOWED_STATUS:
            reporter.error(
                "AC005",
                f"agent-result.md 含非允许状态枚举：{first}",
                str(RESULT_TEMPLATE),
            )
    # AC006/AC007: structural presence of required sections per status.
    has_validation = "验证" in result
    has_block = "阻断" in result
    has_decision = "需要裁决" in result
    if not has_validation:
        reporter.error(
            "AC006",
            "agent-result.md 缺少 completed/partial 必须的 '验证' 摘要段",
            str(RESULT_TEMPLATE),
        )
    if not (has_block and has_decision):
        reporter.error(
            "AC007",
            "agent-result.md 缺少 blocked/needs-decision 必须的 '阻断' 与 '需要裁决' 段",
            str(RESULT_TEMPLATE),
        )


def _matrix_rule_wired(rule: str, reporter: Reporter) -> None:
    """AC009: ai-collaboration.md must register the lightweight protocol + templates."""
    if "agent-task-relay.md" not in rule or "agent-result.md" not in rule:
        reporter.error(
            "AC009",
            "ai-collaboration.md 未登记标准信封模板（agent-task-relay.md / agent-result.md）",
            str(RULE_PATH),
        )
    if "能引用，不复制" not in rule and "引用事实源" not in rule:
        reporter.error(
            "AC009",
            "ai-collaboration.md 未固化 '事实源与转发职责分离' 轻量协议",
            str(RULE_PATH),
        )


def check(root: Path = REPO_ROOT) -> int:
    reporter = Reporter()
    # AC001: templates must exist and be readable.
    relay_ok = RELAY_TEMPLATE.is_file()
    result_ok = RESULT_TEMPLATE.is_file()
    rule_ok = RULE_PATH.is_file()
    if not relay_ok:
        reporter.error("AC001", "缺失模板：agent-task-relay.md", str(RELAY_TEMPLATE))
    if not result_ok:
        reporter.error("AC001", "缺失模板：agent-result.md", str(RESULT_TEMPLATE))
    if not rule_ok:
        reporter.error("AC001", "缺失规则：ai-collaboration.md", str(RULE_PATH))

    if relay_ok:
        _matrix_relay(_read(RELAY_TEMPLATE), reporter)
    if result_ok:
        _matrix_result(_read(RESULT_TEMPLATE), reporter)
    if rule_ok:
        _matrix_rule_wired(_read(RULE_PATH), reporter)

    reporter.emit()
    return reporter.exit_code()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Check Agent collaboration relay/result contract (Issue #1497)"
    )
    parser.add_argument(
        "--root",
        type=Path,
        default=REPO_ROOT,
        help="repository root (default: auto-detected)",
    )
    args: Any = parser.parse_args(argv)
    return check(args.root)


if __name__ == "__main__":
    raise SystemExit(main())
