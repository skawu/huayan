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


def _binding(root: str = "/private/local/workspace-a") -> object:
    return mod.WorkspaceBinding(
        repository="skawu/huayan",
        repo_root=root,
        git_dir=root + "/.git",
        git_common_dir=root + "/.git",
    )


def _receipt(binding: object) -> object:
    return mod.WorkspaceAuthorityReceipt(
        repository=binding.repository,
        repo_root=binding.repo_root,
        git_dir=binding.git_dir,
        git_common_dir=binding.git_common_dir,
        provisioned_at="2026-09-18T00:00:00+00:00",
    )


def test_unprovisioned_workspace_fails_closed_without_tracked_allowset() -> None:
    binding = _binding()
    result = mod.evaluate_workspace_authority(binding, None)
    assert result.ok is False
    assert result.code == mod.CODE_UNPROVISIONED
    assert not hasattr(mod, "AUTHORIZED_HUAYAN_WORKSPACE_ROOTS")


def test_matching_local_receipt_authorizes_role_neutral_workspace() -> None:
    binding = _binding()
    result = mod.evaluate_workspace_authority(binding, _receipt(binding))
    assert result.ok is True
    assert result.code == mod.CODE_OK
    assert result.repository == "skawu/huayan"
    assert result.binding_digest is None


def test_copied_receipt_to_another_physical_workspace_is_denied() -> None:
    original = _binding("/private/local/workspace-a")
    copied_to = _binding("/private/local/workspace-b")
    result = mod.evaluate_workspace_authority(copied_to, _receipt(original))
    assert result.ok is False
    assert result.code == mod.CODE_MISMATCH
    assert "do not clone/copy/worktree/recover" in result.detail


def test_worktree_replay_is_denied_even_when_repository_slug_matches() -> None:
    original = _binding("/private/local/workspace-a")
    worktree = mod.WorkspaceBinding(
        repository="skawu/huayan",
        repo_root="/private/local/worktree-a",
        git_dir="/private/local/workspace-a/.git/worktrees/worktree-a",
        git_common_dir="/private/local/workspace-a/.git",
    )
    result = mod.evaluate_workspace_authority(worktree, _receipt(original))
    assert result.ok is False
    assert result.code == mod.CODE_MISMATCH


def test_result_is_path_private_for_canonical_evidence() -> None:
    binding = _binding("/private/secret/workspace")
    result = mod.evaluate_workspace_authority(binding, _receipt(binding))
    payload = result.as_dict()
    text = repr(payload)
    assert "/private/secret/workspace" not in text
    assert "repo_root" not in payload
    assert "git_dir" not in payload
    assert "git_common_dir" not in payload
    assert "binding_digest" not in payload


def test_role_model_client_and_packet_are_not_authority_inputs() -> None:
    params = set(__import__("inspect").signature(mod.evaluate_workspace_authority).parameters)
    assert params == {"binding", "receipt"}
    forbidden = {"role", "model", "provider", "client", "packet", "lease", "generation"}
    assert params.isdisjoint(forbidden)


def test_receipt_schema_validation_fails_closed() -> None:
    try:
        mod._receipt_from_mapping({"schema": "wrong"})
    except mod.LocalWorkspaceAuthorityError as exc:
        assert exc.code == mod.CODE_INVALID
    else:
        raise AssertionError("invalid authority receipt must fail closed")


def test_ordinary_tool_has_no_workspace_authority_self_provisioning() -> None:
    assert not hasattr(mod, "provision_workspace_authority")
    source = MODULE.read_text(encoding="utf-8")
    assert "--provision-human-authority" not in source
