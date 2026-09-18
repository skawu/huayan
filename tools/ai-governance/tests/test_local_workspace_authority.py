from __future__ import annotations

import importlib.util
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODULE = ROOT / "check_local_workspace_authority.py"
spec = importlib.util.spec_from_file_location("check_local_workspace_authority", MODULE)
assert spec and spec.loader
mod = importlib.util.module_from_spec(spec)
sys.modules[spec.name] = mod
spec.loader.exec_module(mod)


def test_exact_two_human_authorized_roots_are_allowed() -> None:
    assert mod.AUTHORIZED_HUAYAN_WORKSPACE_ROOTS == (
        r"F:\workspace\scada\workbuddy\huayan",
        r"F:\workspace\scada\vscode\huayan",
    )
    for root in mod.AUTHORIZED_HUAYAN_WORKSPACE_ROOTS:
        result = mod.evaluate_workspace_authority(root, resolved_repo_root=root)
        assert result.ok is True
        assert result.code == mod.CODE_OK


def test_case_and_separator_normalization_do_not_create_new_capacity() -> None:
    result = mod.evaluate_workspace_authority(
        r"f:/workspace/scada/vscode/huayan",
        resolved_repo_root=r"f:/WORKSPACE/scada/vscode/huayan",
    )
    assert result.ok is True
    assert result.code == mod.CODE_OK


def test_historical_task_execution_clone_is_denied() -> None:
    result = mod.evaluate_workspace_authority(
        r"F:\workspace\scada\vscode\huayan-r2-p1-exec-13",
        resolved_repo_root=r"F:\workspace\scada\vscode\huayan-r2-p1-exec-13",
    )
    assert result.ok is False
    assert result.code == mod.CODE_UNAUTHORIZED
    assert "do not clone/copy/worktree/recover" in result.detail


def test_historical_recovery_and_validation_siblings_are_denied() -> None:
    denied = (
        r"F:\workspace\scada\workbuddy\huayan-clean-20260916-095042",
        r"F:\workspace\scada\workbuddy\huayan-corrupt-20260916-095042",
        r"F:\workspace\scada\workbuddy\huayan-forensic-20260916-095042",
        r"F:\workspace\scada\workbuddy\huayan-rescue-20260916",
        r"F:\workspace\scada\vscode\huayan-validate-2769",
        r"F:\workspace\scada\vscode\huayan-r2-audit-exec-7bc2e9f4",
    )
    for root in denied:
        result = mod.evaluate_workspace_authority(root, resolved_repo_root=root)
        assert result.ok is False, root
        assert result.code == mod.CODE_UNAUTHORIZED, root


def test_subdirectory_is_not_a_distinct_authorized_physical_root() -> None:
    result = mod.evaluate_workspace_authority(
        r"F:\workspace\scada\vscode\huayan\tools",
        resolved_repo_root=r"F:\workspace\scada\vscode\huayan\tools",
    )
    assert result.ok is False
    assert result.code == mod.CODE_UNAUTHORIZED


def test_unreadable_git_root_fails_closed() -> None:
    result = mod.evaluate_workspace_authority(
        r"F:\workspace\scada\vscode\huayan", resolved_repo_root=None)
    assert result.ok is False
    assert result.code == mod.CODE_UNREADABLE


def test_packet_like_request_cannot_widen_physical_root_authority() -> None:
    requested = r"F:\workspace\scada\vscode\huayan-new-exec"
    result = mod.evaluate_workspace_authority(requested, resolved_repo_root=requested)
    assert result.ok is False
    assert set(result.authorized_roots) == set(mod.AUTHORIZED_HUAYAN_WORKSPACE_ROOTS)
