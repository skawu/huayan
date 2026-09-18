#!/usr/bin/env python3
"""ADS V4.0 F25/F27 — role-neutral, path-private Local workspace authority.

Tracked ADS source owns the rule, never a Human workstation path.  Exact
physical workspace authorization lives only in a receipt stored in that
workspace's Git metadata directory.  The receipt is mechanically bound to the
repository root, git dir and git common dir, so copying it to another clone or
worktree does not transfer Authority.

The ordinary validation path is read-only.  Explicit provisioning is a bounded
Human/Owner setup operation; execution packets, leases, generations, roles,
models, clients and Issue/PR text cannot widen physical workspace Authority.
An unreadable/unprovisioned/mismatched workspace fails closed and never grants
permission to clone/copy/worktree/recover a replacement.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
import subprocess
from dataclasses import dataclass
from typing import Mapping, Sequence

SCHEMA = "huayan.local-workspace-authority/v2"
RECEIPT_FILENAME = "huayan-local-workspace-authority.json"

CODE_OK = "LOCAL_WORKSPACE_AUTHORIZED"
CODE_UNPROVISIONED = "LOCAL_WORKSPACE_UNPROVISIONED"
CODE_INVALID = "LOCAL_WORKSPACE_AUTHORITY_INVALID"
CODE_MISMATCH = "LOCAL_WORKSPACE_AUTHORITY_MISMATCH"
CODE_UNREADABLE = "LOCAL_WORKSPACE_UNREADABLE"


class LocalWorkspaceAuthorityError(RuntimeError):
    def __init__(self, code: str, detail: str) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class WorkspaceBinding:
    repository: str
    repo_root: str
    git_dir: str
    git_common_dir: str

    def canonical(self) -> dict[str, str]:
        return {
            "repository": self.repository,
            "repo_root": _norm(self.repo_root),
            "git_dir": _norm(self.git_dir),
            "git_common_dir": _norm(self.git_common_dir),
        }

    def digest(self) -> str:
        payload = json.dumps(
            self.canonical(), ensure_ascii=False, sort_keys=True,
            separators=(",", ":"),
        ).encode("utf-8")
        return hashlib.sha256(payload).hexdigest()[:24]


@dataclass(frozen=True)
class WorkspaceAuthorityReceipt:
    repository: str
    repo_root: str
    git_dir: str
    git_common_dir: str
    provisioned_at: str

    def binding(self) -> WorkspaceBinding:
        return WorkspaceBinding(
            repository=self.repository,
            repo_root=self.repo_root,
            git_dir=self.git_dir,
            git_common_dir=self.git_common_dir,
        )


@dataclass(frozen=True)
class WorkspaceAuthorityResult:
    ok: bool
    code: str
    repository: str | None
    binding_digest: str | None
    detail: str

    def as_dict(self) -> dict[str, object]:
        # Intentionally path-private: this output is safe to cite in canonical
        # Issue/PR evidence without publishing Human workstation paths.
        return {
            "schema": SCHEMA,
            "ok": self.ok,
            "code": self.code,
            "repository": self.repository,
            "binding_digest": self.binding_digest,
            "detail": self.detail,
        }


def _norm(path: str) -> str:
    return os.path.normcase(os.path.realpath(str(path or "").strip()))


def _run_git(repo: str, *args: str, timeout: float = 10.0) -> str:
    try:
        proc = subprocess.run(
            ["git", "-C", repo, *args], capture_output=True, text=True,
            encoding="utf-8", errors="replace", timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE, f"git workspace fact read failed: {exc}") from exc
    if proc.returncode != 0:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE,
            "git workspace fact read failed: "
            + (proc.stderr or proc.stdout or "").strip()[:240],
        )
    return (proc.stdout or "").strip()


def _repository_slug(repo: str) -> str:
    text = _run_git(repo, "remote", "get-url", "origin").removesuffix(".git")
    head = text.split("/", 1)[0]
    if ":" in head:
        text = text.split(":", 1)[1]
    parts = [part for part in text.replace("\\", "/").split("/") if part]
    if len(parts) < 2:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE, "canonical origin repository is unresolvable")
    return f"{parts[-2]}/{parts[-1]}"


def collect_workspace_binding(repo: str) -> WorkspaceBinding:
    root = _run_git(repo, "rev-parse", "--show-toplevel")
    if not root:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE, "git top-level is empty")
    git_dir = _run_git(root, "rev-parse", "--absolute-git-dir")
    common = _run_git(root, "rev-parse", "--git-common-dir")
    if not os.path.isabs(common):
        common = os.path.join(root, common)
    return WorkspaceBinding(
        repository=_repository_slug(root),
        repo_root=_norm(root),
        git_dir=_norm(git_dir),
        git_common_dir=_norm(common),
    )


def authority_receipt_path(repo: str) -> str:
    raw = _run_git(repo, "rev-parse", "--git-path", RECEIPT_FILENAME)
    if not os.path.isabs(raw):
        raw = os.path.join(_run_git(repo, "rev-parse", "--show-toplevel"), raw)
    return os.path.realpath(raw)


def _receipt_from_mapping(record: Mapping[str, object]) -> WorkspaceAuthorityReceipt:
    if record.get("schema") != SCHEMA:
        raise LocalWorkspaceAuthorityError(
            CODE_INVALID, "workspace authority receipt schema is invalid")
    values: dict[str, str] = {}
    for field in ("repository", "repo_root", "git_dir", "git_common_dir", "provisioned_at"):
        value = record.get(field)
        if not isinstance(value, str) or not value.strip():
            raise LocalWorkspaceAuthorityError(
                CODE_INVALID, f"workspace authority receipt field {field!r} is missing")
        values[field] = value.strip()
    return WorkspaceAuthorityReceipt(**values)


def read_workspace_authority(repo: str) -> WorkspaceAuthorityReceipt | None:
    path = authority_receipt_path(repo)
    if not os.path.isfile(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            raw = json.load(handle)
    except (OSError, json.JSONDecodeError) as exc:
        raise LocalWorkspaceAuthorityError(
            CODE_INVALID, f"workspace authority receipt is unreadable: {exc}") from exc
    if not isinstance(raw, dict):
        raise LocalWorkspaceAuthorityError(
            CODE_INVALID, "workspace authority receipt must be an object")
    return _receipt_from_mapping(raw)


def evaluate_workspace_authority(
    binding: WorkspaceBinding,
    receipt: WorkspaceAuthorityReceipt | None,
) -> WorkspaceAuthorityResult:
    if receipt is None:
        return WorkspaceAuthorityResult(
            False, CODE_UNPROVISIONED, binding.repository, binding.digest(),
            "no local Human-authorized workspace receipt exists; fail closed",
        )
    live = binding.canonical()
    recorded = receipt.binding().canonical()
    mismatched = [name for name in live if live[name] != recorded[name]]
    if mismatched:
        return WorkspaceAuthorityResult(
            False, CODE_MISMATCH, binding.repository, binding.digest(),
            "workspace authority receipt belongs to another physical "
            "workspace/repository; do not clone/copy/worktree/recover a replacement",
        )
    return WorkspaceAuthorityResult(
        True, CODE_OK, binding.repository, binding.digest(),
        "physical workspace matches its local Human-authorized authority receipt",
    )


def validate_workspace_authority(repo: str) -> WorkspaceAuthorityResult:
    try:
        binding = collect_workspace_binding(repo)
        receipt = read_workspace_authority(repo)
    except LocalWorkspaceAuthorityError as exc:
        return WorkspaceAuthorityResult(False, exc.code, None, None, exc.detail)
    return evaluate_workspace_authority(binding, receipt)


def require_workspace_authority(repo: str) -> WorkspaceAuthorityResult:
    result = validate_workspace_authority(repo)
    if not result.ok:
        raise LocalWorkspaceAuthorityError(result.code, result.detail)
    return result


def provision_workspace_authority(repo: str, *, replace: bool = False) -> WorkspaceAuthorityResult:
    """Explicit Human/Owner setup; never an ordinary task self-repair primitive."""
    binding = collect_workspace_binding(repo)
    path = authority_receipt_path(repo)
    if os.path.exists(path) and not replace:
        raise LocalWorkspaceAuthorityError(
            CODE_INVALID,
            "workspace authority receipt already exists; replace requires explicit setup Authority",
        )
    record = {
        "schema": SCHEMA,
        **binding.canonical(),
        "provisioned_at": datetime.datetime.now(
            datetime.timezone.utc).replace(microsecond=0).isoformat(),
    }
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(record, handle, ensure_ascii=False, indent=2, sort_keys=True)
        handle.write("\n")
    return require_workspace_authority(repo)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo-root", required=True)
    parser.add_argument(
        "--provision-human-authority", action="store_true",
        help="explicit bounded Human/Owner setup; writes only the local .git receipt",
    )
    parser.add_argument(
        "--replace", action="store_true",
        help="explicitly replace an existing local authority receipt during approved setup",
    )
    args = parser.parse_args(argv)
    try:
        if args.provision_human_authority:
            result = provision_workspace_authority(args.repo_root, replace=args.replace)
        else:
            result = validate_workspace_authority(args.repo_root)
    except LocalWorkspaceAuthorityError as exc:
        result = WorkspaceAuthorityResult(False, exc.code, None, None, exc.detail)
    print(json.dumps(result.as_dict(), ensure_ascii=False, sort_keys=True))
    return 0 if result.ok else 42


if __name__ == "__main__":
    raise SystemExit(main())
