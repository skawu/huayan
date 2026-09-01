#!/usr/bin/env python3
"""Disposable isolated workspace materialization/recovery (RB-03).

Every git action is injected (``runner``); all state derives from REMOTE
canonical facts passed by the caller — local state authority=false. Process or
workspace loss is recoverable by re-deriving everything from GitHub + remote
branch facts.
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path
from typing import Callable

Runner = Callable[[list[str]], tuple[int, str, str]]

GIT_ENV_TZ = ("-c", "user.email=huayan-agent@local", "-c", "user.name=Huayan Agent")


def _default_runner(cmd: list[str]) -> tuple[int, str, str]:
    proc = subprocess.run(cmd, capture_output=True, text=True,
                          encoding="utf-8", errors="replace", timeout=300)
    return proc.returncode, proc.stdout, proc.stderr


class WorkspaceError(RuntimeError):
    """Fail-closed workspace materialization/recovery failure."""


def is_clean(workspace: str | Path, runner: Runner | None = None) -> bool:
    runner = runner or _default_runner
    rc, out, _err = runner(["git", "-C", str(workspace), "status", "--porcelain"])
    if rc != 0:
        raise WorkspaceError("git status unreadable (fail-closed)")
    return not out.strip()


def materialize(workspace: str | Path, *, start_sha: str, branch: str,
                runner: Runner | None = None) -> dict:
    """Prepare an isolated workspace branch at exact start_sha.

    Requires a clean workspace; creates (or reuses at the exact start_sha) the
    delivery branch. Never trusts local-only claims: the caller passes the
    remote-proven start_sha.
    """
    runner = runner or _default_runner
    ws = Path(workspace)

    def git(*args: str) -> str:
        rc, out, err = runner(["git", "-C", str(ws)] + list(args))
        if rc != 0:
            raise WorkspaceError(f"git {' '.join(args[:3])} failed: {err[:200]}")
        return out

    if not is_clean(ws, runner):
        raise WorkspaceError("workspace not clean; refusing to materialize")
    # best-effort remote sync of the exact start object; the enforcement is
    # the checkout below, so an absent remote in tests is not fatal.
    runner(["git", "-C", str(ws), "fetch", "--no-tags", "origin", start_sha])
    head = git("rev-parse", "HEAD").strip()
    if head != start_sha:
        git("checkout", "--detach", start_sha)
    branches = git("branch", "--list", branch).strip()
    if branches:
        current = git("rev-parse", "--abbrev-ref", "HEAD").strip()
        if current != branch:
            git("checkout", branch)
    else:
        git("switch", "-c", branch)
    return {"workspace": str(ws), "branch": branch, "start_sha": start_sha,
            "head": git("rev-parse", "HEAD").strip()}


def recover_from_remote(workspace: str | Path, *, branch: str,
                        remote_reader: Callable[[str], str | None] | None = None,
                        runner: Runner | None = None) -> dict:
    """Reconstruct workspace facts from the remote branch only.

    ``remote_reader(branch)`` returns the remote canonical SHA (or None). The
    local checkout is verified against it; local-only divergence is discarded,
    never authoritative.
    """
    runner = runner or _default_runner
    ws = Path(workspace)
    if remote_reader is None:
        raise WorkspaceError("remote_reader required (no local authority)")

    def git(*args: str) -> str:
        rc, out, err = runner(["git", "-C", str(ws)] + list(args))
        if rc != 0:
            raise WorkspaceError(f"git {' '.join(args[:3])} failed: {err[:200]}")
        return out

    remote_sha = remote_reader(branch)
    if not remote_sha:
        return {"branch": branch, "remote_head": None, "recoverable": False}
    rc, _out, _err = runner(["git", "-C", str(ws), "fetch", "--no-tags",
                             "origin", branch])
    if rc != 0:
        # remote unreadable from this workspace: nothing local may be invented
        return {"branch": branch, "remote_head": remote_sha,
                "recoverable": False, "reason": "remote branch fetch failed"}
    local_head = git("rev-parse", "HEAD").strip()
    return {"branch": branch, "remote_head": remote_sha,
            "local_head": local_head,
            "recoverable": True,
            "local_matches_remote": local_head == remote_sha}


def commit_and_push(workspace: str | Path, *, message: str, branch: str,
                    files: list[str] | None = None,
                    runner: Callable[..., tuple[int, str, str]] | None = None,
                    push_fn: Callable[[str, str], tuple[int, str]] | None = None,
                    ) -> dict:
    """Bounded commit (explicit files only) + non-force push via push_fn."""
    runner = runner or _default_runner
    ws = Path(workspace)

    def git(*args: str) -> str:
        rc, out, err = runner(["git", "-C", str(ws)] + list(args))
        if rc != 0:
            raise WorkspaceError(f"git {' '.join(args[:3])} failed: {err[:200]}")
        return out

    if files:
        git("add", "--", *files)
    staged = git("diff", "--cached", "--name-only").strip()
    if not staged:
        raise WorkspaceError("empty implementation: nothing staged (BLOCK)")
    git(*GIT_ENV_TZ, "commit", "-m", message)
    head = git("rev-parse", "HEAD").strip()
    if push_fn is None:
        raise WorkspaceError("push_fn required (no implicit network)")
    rc, info = push_fn(branch, head)
    if rc != 0:
        raise WorkspaceError(f"push failed: {info[:200]}")
    return {"branch": branch, "head": head, "files": sorted(staged.split())}


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--workspace", required=True)
    args = p.parse_args(argv)
    try:
        report = {"clean": is_clean(args.workspace)}
    except WorkspaceError as exc:
        print(f"{{\"ok\": false, \"error\": {exc!r}}}")
        return 2
    print(json.dumps({"ok": True, **report}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
