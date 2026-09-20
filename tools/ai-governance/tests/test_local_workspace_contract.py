"""F27 (#2805) workspace-contract ownership test.

The F27 correction stops treating the root ``AGENTS.md`` as the detailed
workspace contract and proves the contract through the three layers that
actually own it:

1. root ``AGENTS.md`` - minimal canonical pointer only (identity + execution
   priority + startup protocol + red lines), with pointers to the canonical
   Rules and no private workstation path;
2. canonical Rule owners - detailed workspace / Role / receipt policy lives in
   ``.agents/rules/owner-execution-delegation.md`` and Git / workspace
   lifecycle, single-writer, recycle and exact-Human-approval boundaries live
   in ``.agents/rules/git-review-rules.md``;
3. machine guard - ``tools/ai-governance/check_local_workspace_authority.py``
   plus its focused tests
   (``tools/ai-governance/tests/test_local_workspace_authority.py``).

Safety strength is retained, not reduced: every privacy / fail-closed /
default-deny / inventory / exact-Human-approval negative below is asserted
against the layer that now owns it.  No physical absolute path, binding digest
or local nonce is read, rebuilt or asserted into evidence here.
"""
from __future__ import annotations

from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
ROOT_CONTRACT = REPO_ROOT / "AGENTS.md"
DELEGATION_RULE = REPO_ROOT / ".agents/rules/owner-execution-delegation.md"
GIT_REVIEW_RULE = REPO_ROOT / ".agents/rules/git-review-rules.md"
AUTHORITY_GUARD = REPO_ROOT / "tools/ai-governance/check_local_workspace_authority.py"
AUTHORITY_TESTS = (
    REPO_ROOT / "tools/ai-governance/tests/test_local_workspace_authority.py"
)

# Drive-path prefix probe only ("<letter>:\").  The check stays pattern-based on
# purpose: no workstation path fragment is ever embedded in tracked source.
DRIVE_PATH_PREFIX = ":\\"


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


# --- Layer 1: the root contract is a minimal canonical pointer -------------


def test_root_contract_is_minimal_pointer_and_not_a_second_policy_store() -> None:
    text = _read(ROOT_CONTRACT)
    assert "唯一根指针" in text
    assert ".agents/rules/owner-execution-delegation.md" in text
    assert ".agents/rules/git-review-rules.md" in text
    # F27: the detailed model sections must stay in their canonical Rule owners.
    assert "## 2. 核心角色模型" not in text
    assert "## 8. Git / workspace 边界" not in text


def test_root_contract_keeps_exact_physical_paths_local_and_private() -> None:
    text = _read(ROOT_CONTRACT)
    assert DRIVE_PATH_PREFIX not in text
    # the historical large root prose must not be restored
    assert "具体绝对路径属于本机私密执行事实" not in text


# --- Layer 2a: the delegation Rule owns workspace / Role / receipt policy --


def test_delegation_rule_owns_path_private_workspace_authority() -> None:
    text = _read(DELEGATION_RULE)
    assert "路径私密" in text
    assert "不承载任何 Human 工作站路径" in text
    assert "huayan-local-workspace-authority.json" in text
    assert "huayan.local-workspace-authority/v2" in text
    assert "LOCAL_WORKSPACE_UNPROVISIONED" in text
    assert "fail-closed" in text
    assert "LOCAL_ONLY_HUMAN_AUTHORIZED_WORKSPACE" in text
    assert DRIVE_PATH_PREFIX not in text


def test_role_and_workspace_authority_are_separate() -> None:
    text = _read(DELEGATION_RULE)
    assert "Role 是唯一 Authority 身份" in text
    assert "workspace 属于执行资源" in text
    assert "physical workspace allow-set" in text
    assert "不是角色系统" in text
    assert "HR-DEV-01" in text


def test_task_branch_is_ephemeral_and_terminal_recycles_to_main() -> None:
    text = _read(DELEGATION_RULE)
    assert "不得长期" in text and "任务工作分支" in text
    assert "task/carrier branch" in text
    assert "recycle-to-main" in text
    assert "HEAD == local main == accepted origin/main" in text
    assert "clean tree/index + no fence" in text


def test_owner_cannot_bypass_physical_filesystem_boundary() -> None:
    text = _read(DELEGATION_RULE)
    assert "Owner 的 Authority 不能绕过本契约的本地文件系统边界" in text
    assert "恢复、验证、隔离、审计、并行、临时执行、取证" in text
    assert "sibling clone" in text
    assert "forensic" in text
    assert "validate/exec" in text


def test_clone_worktree_recovery_and_external_evidence_are_default_denied() -> None:
    text = _read(DELEGATION_RULE)
    for expected in (
        "git clone",
        "git worktree add",
        "repo copy / temp repo / scratch repo",
        "不得自行 clone/copy/backup/recover 到新目录",
        "evidence、诊断、恢复、取证文件",
    ):
        assert expected in text


def test_dirty_or_corrupt_workspace_reduces_capacity_instead_of_making_clone() -> None:
    text = _read(DELEGATION_RULE)
    assert "WORKSPACE_RECYCLE_BLOCKED" in text
    assert "HARD_FAIL_CLOSED / HUMAN_DECISION_REQUIRED" in text
    assert "不得自行 clone/copy/backup/recover 到新目录" in text
    git_text = _read(GIT_REVIEW_RULE)
    assert (
        "禁止 Agent/Owner 普通路径创建 worktree / secondary clone / repo copy "
        "/ stash-as-isolation / recovery clone"
    ) in git_text
    assert (
        "unknown dirty state / wrong branch / divergent history / corrupt repo "
        "=> fail-closed"
    ) in git_text


def test_existing_extra_paths_require_inventory_then_exact_human_deletion_approval() -> None:
    text = _read(DELEGATION_RULE)
    assert "ADS_CREATED | HUMAN_PREEXISTING | UNKNOWN" in text
    assert "exact deletion manifest" in text
    assert "不得删除" in text
    assert "不得为了删除前备份再制造一份新副本" in text
    git_text = _read(GIT_REVIEW_RULE)
    assert (
        "本地不可逆删除、重命名、覆盖 Human/UNKNOWN 文件必须有 exact Human approval"
    ) in git_text


# --- Layer 2b: the git-review Rule owns the Git/workspace lifecycle --------


def test_git_review_rule_owns_single_writer_and_terminal_workspace_boundary() -> None:
    text = _read(GIT_REVIEW_RULE)
    assert (
        "每个 mutable workspace/checkout/index/HEAD 同时只允许一个 source writer"
    ) in text
    assert (
        "terminal 后必须回到 local main 并 FF-only 对齐 accepted origin/main"
    ) in text
    assert "不得为了获取新规范 merge/rebase/cherry-pick main 到任务分支" in text


# --- Layer 3: the machine guard is read-only, path-private, fail-closed ----


def test_workspace_authority_guard_is_read_only_path_private_and_fail_closed() -> None:
    assert AUTHORITY_GUARD.is_file()
    assert AUTHORITY_TESTS.is_file()
    text = _read(AUTHORITY_GUARD)
    assert "huayan.local-workspace-authority/v2" in text
    assert "LOCAL_WORKSPACE_UNPROVISIONED" in text
    assert "The ordinary validation path is read-only" in text
    # the ordinary validator must not grow a provisioning CLI/API
    assert "--provision" not in text
    assert text.count("add_argument") == 1


def test_old_long_lived_task_branch_rule_is_gone() -> None:
    text = _read(ROOT_CONTRACT)
    assert "Local Agent 可以长期停留在任务工作分支" not in text
    assert "工作分支可以长期保持自己的代码历史" not in text
