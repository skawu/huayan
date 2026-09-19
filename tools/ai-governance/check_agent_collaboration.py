#!/usr/bin/env python3
"""Check the Agent collaboration relay/result contract (Issue #1497).

The checker is deliberately limited to repository-observable assets. It validates
the Rule, the two standard templates, README registration, governance profile
wiring, and AI-governance Smoke wiring. It does not claim to inspect arbitrary
chat messages; real Agent behaviour remains an AT-10 adversarial-test concern.

Stable error codes:
  AC001 malformed-or-missing asset
  AC002 relay source/form contract drift
  AC003 thick relay envelope
  AC004 obsolete/forbidden relay field
  AC005 result status enum drift
  AC006 completed/partial result structure drift
  AC007 blocked/needs-decision result structure drift
  AC008 generic result heading
  AC009 repository wiring drift
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter  # noqa: E402

REPO_ROOT = SCRIPT_DIR.parent.parent
CHECKER_CMD = "python -B tools/ai-governance/check_agent_collaboration.py"
ALLOWED_STATUS = {"completed", "partial", "blocked", "needs-decision", "failed"}

FORBIDDEN_HEAVY = (
    "In Scope",
    "Out of Scope",
    "完整验收矩阵",
    "Stop conditions 全文",
    "Stop condition 全文",
)
FORBIDDEN_FIELDS = (
    "需人工转发给",
    "MANUAL_RELAY_REQUIRED",
    "handoff_id",
)


def _asset_paths(root: Path) -> dict[str, Path]:
    root = Path(root).resolve()
    return {
        "relay": root / ".agents" / "templates" / "agent-task-relay.md",
        "result": root / ".agents" / "templates" / "agent-result.md",
        "rule": root / ".agents" / "rules" / "ai-collaboration.md",
        "readme": root / ".agents" / "README.md",
        "registry": root / ".agents" / "registry.json",
        "workflow": root / ".github" / "workflows" / "ai-governance-smoke.yml",
    }


def _read(path: Path, label: str, reporter: Reporter) -> str | None:
    try:
        if not path.is_file():
            reporter.error("AC001", f"缺失资产：{label}", str(path))
            return None
        return path.read_text(encoding="utf-8")
    except (OSError, UnicodeError) as exc:
        reporter.error("AC001", f"无法读取 {label}: {exc}", str(path))
        return None


def _sections(text: str) -> dict[str, str]:
    matches = list(re.finditer(r"^##\s+(.+?)\s*$", text, re.MULTILINE))
    result: dict[str, str] = {}
    for idx, match in enumerate(matches):
        start = match.end()
        end = matches[idx + 1].start() if idx + 1 < len(matches) else len(text)
        result[match.group(1).strip()] = text[start:end]
    return result


def _find_section(sections: dict[str, str], prefix: str) -> str | None:
    for title, body in sections.items():
        if title == prefix or title.startswith(prefix):
            return body
    return None


def _has_field(text: str, name: str) -> bool:
    return re.search(rf"^{re.escape(name)}[:：]", text, re.MULTILINE) is not None


def _matrix_relay(relay: str, path: Path, reporter: Reporter) -> None:
    sections = _sections(relay)
    new_task = _find_section(sections, "新任务")
    pr_task = _find_section(sections, "已有 PR 的整改")

    if new_task is None:
        reporter.error("AC002", "agent-task-relay.md 缺少独立的‘新任务’形态", str(path))
    else:
        if re.search(r"^任务[:：]\s*Issue\s+#", new_task, re.MULTILINE) is None:
            reporter.error("AC002", "新任务形态缺少 Issue 引用字段", str(path))
        if re.search(r"^仓库[:：]\s*skawu/huayan\s*$", new_task, re.MULTILINE) is None:
            reporter.error("AC002", "新任务形态缺少仓库字段 skawu/huayan", str(path))
        if "AGENTS.md" not in new_task or "当前有效内容" not in new_task:
            reporter.error("AC002", "新任务形态必须从 AGENTS.md 开始并引用 Issue 当前有效内容", str(path))

    if pr_task is None:
        reporter.error("AC002", "agent-task-relay.md 缺少独立的‘已有 PR 整改/续作’形态", str(path))
    else:
        task_line = re.search(r"^任务[:：](.+)$", pr_task, re.MULTILINE)
        task_value = task_line.group(1) if task_line else ""
        if "Issue #" not in task_value or "PR #" not in task_value:
            reporter.error("AC002", "PR 整改形态的任务字段必须同时引用 Issue 与 PR", str(path))
        if not _has_field(pr_task, "分支"):
            reporter.error("AC002", "PR 整改形态缺少分支字段", str(path))
        if "AGENTS.md" not in pr_task:
            reporter.error("AC002", "PR 整改形态未要求从 AGENTS.md 开始", str(path))
        if "Review" not in pr_task or "评论" not in pr_task:
            reporter.error("AC002", "PR 整改形态必须要求读取最新 Review/评论", str(path))

    for marker in FORBIDDEN_HEAVY:
        if marker in relay:
            reporter.error("AC003", f"转发模板内嵌厚重第二任务正文标记：{marker}", str(path))

    for field in FORBIDDEN_FIELDS:
        if field in relay:
            reporter.error("AC004", f"转发模板默认出现禁止字段：{field}", str(path))
    if re.search(r"^\s*protocol\s*[:=]", relay, re.MULTILINE | re.IGNORECASE):
        reporter.error("AC004", "转发模板不得要求 protocol 版本字段", str(path))


def _status_tokens(result: str) -> list[str]:
    tokens: list[str] = []
    for match in re.finditer(r"^状态[:：]\s*(.+?)\s*$", result, re.MULTILINE):
        for token in match.group(1).split("|"):
            value = token.strip().strip("`")
            if value:
                tokens.append(value)
    return tokens


def _require_fields(
    body: str,
    fields: tuple[str, ...],
    code: str,
    label: str,
    path: Path,
    reporter: Reporter,
) -> None:
    missing = [field for field in fields if not _has_field(body, field)]
    if missing:
        reporter.error(code, f"{label} 缺少字段：{', '.join(missing)}", str(path))


def _matrix_result(result: str, path: Path, reporter: Reporter) -> None:
    for field in FORBIDDEN_FIELDS:
        if field in result:
            reporter.error("AC004", f"结果模板默认出现禁止字段：{field}", str(path))
    if re.search(r"^\s*protocol\s*[:=]", result, re.MULTILINE | re.IGNORECASE):
        reporter.error("AC004", "结果模板不得要求 protocol 版本字段", str(path))

    if re.search(r"^##\s*结果\s*$", result, re.MULTILINE):
        reporter.error("AC008", "agent-result.md 使用泛化 '## 结果' 代替状态信封", str(path))

    tokens = _status_tokens(result)
    if len(tokens) != len(ALLOWED_STATUS) or set(tokens) != ALLOWED_STATUS:
        reporter.error(
            "AC005",
            "agent-result.md 状态枚举必须且只能为 completed/partial/blocked/needs-decision/failed",
            str(path),
        )

    sections = _sections(result)
    completed = _find_section(sections, "completed / partial")
    blocked = _find_section(sections, "blocked / needs-decision / failed")

    if completed is None:
        reporter.error("AC006", "agent-result.md 缺少 completed / partial 状态信封", str(path))
    else:
        _require_fields(
            completed,
            ("任务", "状态", "完成", "验证", "阻断", "需要裁决"),
            "AC006",
            "completed/partial 状态信封",
            path,
            reporter,
        )
        if _status_tokens(completed) != ["completed", "partial"]:
            reporter.error("AC006", "completed/partial 状态字段必须精确为 completed | partial", str(path))

    if blocked is None:
        reporter.error("AC007", "agent-result.md 缺少 blocked / needs-decision / failed 状态信封", str(path))
    else:
        _require_fields(
            blocked,
            ("任务", "状态", "阻断", "已执行", "需要裁决"),
            "AC007",
            "blocked/needs-decision/failed 状态信封",
            path,
            reporter,
        )
        if _status_tokens(blocked) != ["blocked", "needs-decision", "failed"]:
            reporter.error(
                "AC007",
                "blocked/needs-decision/failed 状态字段必须精确为 blocked | needs-decision | failed",
                str(path),
            )


def validate_result_text(text: str, reporter: Reporter | None = None) -> tuple[bool, Reporter]:
    """Deterministic validation of an arbitrary result-envelope text (Issue #2222).

    Reuses the parsing semantics of the repository template checker so there is
    exactly one source of truth for result-envelope structure. This validates a
    *single* canonical result comment (e.g. posted to an Issue/PR), not the
    static template asset.

    Returns (accepted, reporter). Does not read any repository asset.
    """
    own = reporter is None
    rep = reporter if reporter is not None else Reporter()
    ok = True

    # Forbidden collaboration fields / protocol markers (matches _matrix_result).
    for field in FORBIDDEN_FIELDS:
        if field in text:
            rep.error("AC004", f"result envelope 包含禁止字段：{field}", "<result-text>")
            ok = False
    if re.search(r"^\s*protocol\s*[:=]", text, re.MULTILINE | re.IGNORECASE):
        rep.error("AC004", "result envelope 不得包含 protocol 版本字段", "<result-text>")
        ok = False

    if re.search(r"^##\s*结果\s*$", text, re.MULTILINE):
        rep.error("AC008", "result envelope 使用泛化 '## 结果' 代替状态信封", "<result-text>")
        ok = False

    status_tokens = _status_tokens(text)
    if not status_tokens:
        rep.error("AC005", "result envelope 缺失 '状态：' 字段", "<result-text>")
        ok = False
    elif len(status_tokens) != 1 or status_tokens[0] not in ALLOWED_STATUS:
        rep.error(
            "AC005",
            "result status 必须且只能为 completed/partial/blocked/needs-decision/failed",
            "<result-text>",
        )
        ok = False

    if ok:
        status = status_tokens[0]
        if status in {"completed", "partial"}:
            required = ("任务", "状态", "完成", "验证", "阻断", "需要裁决")
            code = "AC006"
        else:  # blocked / needs-decision / failed
            required = ("任务", "状态", "阻断", "已执行", "需要裁决")
            code = "AC007"
        missing = [f for f in required if not _has_field(text, f)]
        if missing:
            rep.error(code, f"{status} envelope 缺少字段：{', '.join(missing)}", "<result-text>")
            ok = False

    if own:
        rep.emit()
    return ok, rep


def _matrix_rule_wired(rule: str, path: Path, reporter: Reporter) -> None:
    if "agent-task-relay.md" not in rule or "agent-result.md" not in rule:
        reporter.error("AC009", "ai-collaboration.md 未登记两个标准信封模板", str(path))
    if "能引用，不复制" not in rule or "有增量，只写增量" not in rule:
        reporter.error("AC009", "ai-collaboration.md 未固化轻量引用式协作原则", str(path))
    if "Issue / PR" not in rule and "Issue/PR" not in rule:
        reporter.error("AC009", "ai-collaboration.md 未声明 GitHub Issue/PR 为完整任务事实源", str(path))


def _matrix_readme(readme: str, path: Path, reporter: Reporter) -> None:
    required = ("ai-collaboration", "agent-task-relay.md", "agent-result.md", "Issue/PR")
    missing = [value for value in required if value not in readme]
    if missing:
        reporter.error("AC009", f".agents/README.md 协作协议登记不完整：{', '.join(missing)}", str(path))


def _matrix_registry(registry_text: str, path: Path, reporter: Reporter) -> None:
    try:
        data = json.loads(registry_text)
    except json.JSONDecodeError as exc:
        reporter.error("AC001", f"registry.json JSON 无效：{exc}", str(path))
        return
    profiles = data.get("validation_profiles")
    if not isinstance(profiles, list):
        reporter.error("AC009", "Registry 缺少 validation_profiles", str(path))
        return
    governance = next(
        (item for item in profiles if isinstance(item, dict) and item.get("id") == "governance"),
        None,
    )
    if governance is None:
        reporter.error("AC009", "Registry 缺少 governance validation profile", str(path))
        return
    checks = governance.get("required_checks")
    if not isinstance(checks, list) or checks.count(CHECKER_CMD) != 1:
        reporter.error("AC009", "governance required_checks 必须且只能接线一次 collaboration checker", str(path))


def _matrix_workflow(workflow: str, path: Path, reporter: Reporter) -> None:
    required = (
        "id: collaboration",
        f"run: {CHECKER_CMD}",
        "COLLABORATION: ${{ steps.collaboration.outcome }}",
        '"collaboration=$COLLABORATION"',
    )
    missing = [value for value in required if value not in workflow]
    if missing:
        reporter.error("AC009", f"AI governance smoke 接线/Fail-closed 聚合不完整：{', '.join(missing)}", str(path))


def check(root: Path = REPO_ROOT) -> int:
    reporter = Reporter()
    paths = _asset_paths(root)
    assets = {name: _read(path, name, reporter) for name, path in paths.items()}

    if assets["relay"] is not None:
        _matrix_relay(assets["relay"], paths["relay"], reporter)
    if assets["result"] is not None:
        _matrix_result(assets["result"], paths["result"], reporter)
    if assets["rule"] is not None:
        _matrix_rule_wired(assets["rule"], paths["rule"], reporter)
    if assets["readme"] is not None:
        _matrix_readme(assets["readme"], paths["readme"], reporter)
    if assets["registry"] is not None:
        _matrix_registry(assets["registry"], paths["registry"], reporter)
    if assets["workflow"] is not None:
        _matrix_workflow(assets["workflow"], paths["workflow"], reporter)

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
    parser.add_argument(
        "--validate-result",
        dest="validate_result_text",
        metavar="TEXT",
        default=None,
        help="deterministic validation of a single result-envelope text (Issue #2222)",
    )
    args: Any = parser.parse_args(argv)

    if args.validate_result_text is not None:
        accepted, _ = validate_result_text(args.validate_result_text)
        return 0 if accepted else 1

    return check(args.root)


if __name__ == "__main__":
    raise SystemExit(main())
