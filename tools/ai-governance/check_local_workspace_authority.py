#!/usr/bin/env python3
"""ADS V4.0 F25 — Huayan fixed Local workspace authority guard.

Human/Project Owner has authorized exactly two reusable Huayan physical
repositories.  This maintained guard is intentionally small and read-only:
it resolves the actual git top-level of the requested workspace and rejects
anything outside the exact allow-set before a packet may acquire a writer
fence, start a mutation-capable child, provision an executor identity, or
write tracked source.

This module does NOT create, repair, clone, copy, delete, switch or mutate a
workspace.  An unavailable/corrupt/unauthorized workspace is a fail-closed
capacity loss, never authority to manufacture a replacement checkout.
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import json
import ntpath
import os
import subprocess
import sys
from dataclasses import dataclass
from pathlib import PureWindowsPath
from typing import Sequence

SCHEMA = "huayan.local-workspace-authority/v1"
CODE_OK = "LOCAL_WORKSPACE_AUTHORIZED"
CODE_UNAUTHORIZED = "LOCAL_WORKSPACE_UNAUTHORIZED"
CODE_UNREADABLE = "LOCAL_WORKSPACE_UNREADABLE"

# Human/Project Owner authority — 2026-09-18, ADS V4.0 F25 / #2796.
# Do not widen this set from a packet, Issue comment, lease, generation or
# convenience recovery flow.  A new physical root requires a new explicit
# Human decision and an accepted ADS control-plane change.
AUTHORIZED_HUAYAN_WORKSPACE_ROOTS = (
    r"F:\workspace\scada\workbuddy\huayan",
    r"F:\workspace\scada\vscode\huayan",
)


class LocalWorkspaceAuthorityError(RuntimeError):
    def __init__(self, code: str, detail: str) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class WorkspaceAuthorityResult:
    ok: bool
    code: str
    requested_path: str
    resolved_repo_root: str | None
    authorized_roots: tuple[str, ...]
    detail: str

    def as_dict(self) -> dict[str, object]:
        return {
            "schema": SCHEMA,
            "ok": self.ok,
            "code": self.code,
            "requested_path": self.requested_path,
            "resolved_repo_root": self.resolved_repo_root,
            "authorized_roots": list(self.authorized_roots),
            "detail": self.detail,
        }


def _norm_windows(path: str) -> str:
    """Normalize a Windows physical path without requiring it to exist here."""
    value = str(path or "").strip().replace("/", "\\")
    if not value:
        return ""
    # ntpath gives Windows semantics even when governance tests run elsewhere.
    value = ntpath.normpath(value)
    drive, tail = ntpath.splitdrive(value)
    drive = drive.upper()
    # Windows path comparison is case-insensitive.
    return (drive + tail).casefold()


def is_authorized_huayan_root(path: str) -> bool:
    candidate = _norm_windows(path)
    return bool(candidate) and candidate in {
        _norm_windows(root) for root in AUTHORIZED_HUAYAN_WORKSPACE_ROOTS
    }


def _git_top_level(repo: str, *, timeout: float = 10.0) -> str:
    try:
        proc = subprocess.run(
            ["git", "-C", repo, "rev-parse", "--show-toplevel"],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE, f"cannot resolve git top-level: {exc}") from exc
    if proc.returncode != 0:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE,
            "workspace is not a readable git repository: "
            + (proc.stderr or proc.stdout or "").strip()[:240],
        )
    root = (proc.stdout or "").strip().splitlines()
    if not root:
        raise LocalWorkspaceAuthorityError(
            CODE_UNREADABLE, "git rev-parse returned an empty repository root")
    return root[-1].strip()


def evaluate_workspace_authority(
    requested_path: str,
    *,
    resolved_repo_root: str | None = None,
) -> WorkspaceAuthorityResult:
    """Pure authorization verdict once the mechanical git root is known."""
    requested = str(requested_path or "").strip()
    resolved = str(resolved_repo_root or "").strip() or None
    if not resolved:
        return WorkspaceAuthorityResult(
            False,
            CODE_UNREADABLE,
            requested,
            None,
            AUTHORIZED_HUAYAN_WORKSPACE_ROOTS,
            "canonical git top-level is unreadable; fail closed",
        )
    if not is_authorized_huayan_root(resolved):
        return WorkspaceAuthorityResult(
            False,
            CODE_UNAUTHORIZED,
            requested,
            resolved,
            AUTHORIZED_HUAYAN_WORKSPACE_ROOTS,
            "resolved repository root is outside the Human-authorized Huayan allow-set; "
            "do not clone/copy/worktree/recover a replacement",
        )
    return WorkspaceAuthorityResult(
        True,
        CODE_OK,
        requested,
        resolved,
        AUTHORIZED_HUAYAN_WORKSPACE_ROOTS,
        "resolved repository root is Human-authorized",
    )


def validate_workspace_authority(repo: str) -> WorkspaceAuthorityResult:
    requested = str(repo or "").strip()
    try:
        resolved = _git_top_level(requested)
    except LocalWorkspaceAuthorityError as exc:
        return WorkspaceAuthorityResult(
            False,
            exc.code,
            requested,
            None,
            AUTHORIZED_HUAYAN_WORKSPACE_ROOTS,
            exc.detail,
        )
    return evaluate_workspace_authority(requested, resolved_repo_root=resolved)


def require_workspace_authority(repo: str) -> WorkspaceAuthorityResult:
    result = validate_workspace_authority(repo)
    if not result.ok:
        raise LocalWorkspaceAuthorityError(result.code, result.detail)
    return result


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repo-root", required=True)
    parser.add_argument(
        "--resolved-repo-root",
        help="test/readback seam: provide mechanically resolved top-level instead of invoking git",
    )
    args = parser.parse_args(argv)
    if args.resolved_repo_root is not None:
        result = evaluate_workspace_authority(
            args.repo_root, resolved_repo_root=args.resolved_repo_root)
    else:
        result = validate_workspace_authority(args.repo_root)
    print(json.dumps(result.as_dict(), ensure_ascii=False, sort_keys=True))
    return 0 if result.ok else 42


if __name__ == "__main__":
    raise SystemExit(main())
