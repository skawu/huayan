from __future__ import annotations

from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
ROOT_CONTRACT = REPO_ROOT / "AGENTS.md"


def _text() -> str:
    return ROOT_CONTRACT.read_text(encoding="utf-8")


def test_root_contract_contains_exact_huayan_physical_allow_set() -> None:
    text = _text()
    assert r"F:\workspace\scada\workbuddy\huayan" in text
    assert r"F:\workspace\scada\vscode\huayan" in text
    assert "只有且只能有以下两个" in text
    assert "physical workspace allow-set" in text


def test_task_branch_is_ephemeral_and_terminal_recycles_to_main() -> None:
    text = _text()
    assert "不得长期绑定或长期停留在某一任务工作分支" in text
    assert "task/carrier branch 只是一份 exact Local Execution Packet 生命周期内的临时工作上下文" in text
    assert "packet terminal 后必须执行 §2.5 的 recycle-to-main" in text
    assert "HEAD == local main == accepted origin/main" in text
    assert "clean tree/index + no fence + identity valid" in text


def test_owner_cannot_bypass_physical_filesystem_boundary() -> None:
    text = _text()
    assert "Owner 的 Authority 不能绕过本契约的本地文件系统边界" in text
    assert "恢复、验证、隔离、审计、并行、临时执行、取证" in text
    assert "sibling clone" in text
    assert "forensic" in text
    assert "validate/exec" in text


def test_clone_worktree_recovery_and_external_evidence_are_default_denied() -> None:
    text = _text()
    for expected in (
        "git clone",
        "git worktree add",
        "repo copy / temp repo / scratch repo",
        "不得自行 clone/copy/backup/recover 到新目录",
        "在两个授权仓库之外创建普通 ADS",
        "evidence、诊断、恢复、取证文件",
    ):
        assert expected in text


def test_dirty_or_corrupt_workspace_reduces_capacity_instead_of_making_clone() -> None:
    text = _text()
    assert "WORKSPACE_RECYCLE_BLOCKED" in text
    assert "HARD_FAIL_CLOSED / HUMAN_DECISION_REQUIRED" in text
    assert "不得自行 clone/copy/backup/recover 到新目录" in text


def test_existing_extra_paths_require_inventory_then_exact_human_deletion_approval() -> None:
    text = _text()
    assert "ADS_CREATED | HUMAN_PREEXISTING | UNKNOWN" in text
    assert "exact deletion manifest" in text
    assert "不得删除" in text
    assert "不得为了删除前备份再制造一份新副本" in text


def test_old_long_lived_task_branch_rule_is_gone() -> None:
    text = _text()
    assert "Local Agent 可以长期停留在任务工作分支" not in text
    assert "工作分支可以长期保持自己的代码历史" not in text
