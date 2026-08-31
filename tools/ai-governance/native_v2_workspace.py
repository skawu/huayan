#!/usr/bin/env python3
"""Materialize/reuse an isolated task worktree after Native-v2 EXECUTE.

Local worktrees are disposable execution state, never control-plane authority.
Restart/resume may reproduce only GitHub-published branch state; unpublished
local commits never authorize or seed recovered execution.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import tempfile
from dataclasses import dataclass
from pathlib import Path
from typing import Sequence

from agent_governance.native_v2_profile import PROFILE
from native_v2_roles import workspace_release_decision

_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class WorkspaceError(Exception):
    pass


@dataclass(frozen=True)
class WorkspaceContext:
    path: str
    branch: str
    head_sha: str
    reused: bool

    def as_dict(self) -> dict[str, object]:
        return {"path": self.path, "branch": self.branch, "head_sha": self.head_sha,
                "reused": self.reused, "authority": False}


def _run(cmd: Sequence[str], *, cwd: str | Path | None = None,
         check: bool = True) -> subprocess.CompletedProcess:
    proc = subprocess.run(
        list(cmd), cwd=(str(cwd) if cwd is not None else None),
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if check and proc.returncode != 0:
        raise WorkspaceError((proc.stderr or proc.stdout or "git failed").strip())
    return proc


def _sha(cwd: str | Path, ref: str = "HEAD") -> str:
    value = _run(["git", "rev-parse", ref], cwd=cwd).stdout.strip().lower()
    if not _SHA_RE.fullmatch(value):
        raise WorkspaceError(f"invalid git SHA for {ref!r}")
    return value


def _clean(path: str | Path) -> bool:
    return not _run(["git", "status", "--porcelain"], cwd=path).stdout.strip()


def _worktrees(control_root: str | Path) -> list[tuple[str, str | None]]:
    raw = _run(["git", "worktree", "list", "--porcelain"], cwd=control_root).stdout
    out: list[tuple[str, str | None]] = []
    path: str | None = None
    branch: str | None = None
    for line in raw.splitlines() + [""]:
        if line.startswith("worktree "):
            if path is not None:
                out.append((path, branch))
            path, branch = line[9:].strip(), None
        elif line.startswith("branch "):
            branch = line[7:].strip()
        elif not line.strip() and path is not None:
            out.append((path, branch))
            path, branch = None, None
    return out


def _branch_ref(branch: str) -> str:
    if not branch or branch.startswith("-") or ".." in branch or " " in branch:
        raise WorkspaceError(f"unsafe canonical branch {branch!r}")
    return f"refs/heads/{branch}"


def remote_branch_exists(control_root: str | Path, branch: str) -> bool:
    _branch_ref(branch)
    proc = _run(["git", "ls-remote", "--heads", "origin", f"refs/heads/{branch}"],
                cwd=control_root, check=False)
    if proc.returncode != 0:
        raise WorkspaceError("cannot read remote branch inventory")
    text = proc.stdout.strip()
    if not text:
        return False
    rows = [line for line in text.splitlines() if line.strip()]
    if len(rows) != 1:
        raise WorkspaceError("remote branch inventory is ambiguous")
    sha = rows[0].split()[0].lower() if rows[0].split() else ""
    if not _SHA_RE.fullmatch(sha):
        raise WorkspaceError("remote branch inventory returned invalid SHA")
    return True


def _fetch(control_root: str | Path, branch: str, branch_exists: bool) -> None:
    _run(["git", "fetch", "origin", PROFILE.default_branch], cwd=control_root)
    if branch_exists:
        _run(["git", "fetch", "origin", f"refs/heads/{branch}:refs/remotes/origin/{branch}"],
             cwd=control_root)


def _sync_registered_to_remote(path: str, branch: str) -> WorkspaceContext:
    if not Path(path).exists() or not _clean(path):
        raise WorkspaceError(f"registered worktree for {branch} is missing or dirty: {path}")
    remote = _sha(path, f"origin/{branch}")
    head = _sha(path)
    if head == remote:
        return WorkspaceContext(path, branch, head, True)
    local_is_ancestor = _run(
        ["git", "merge-base", "--is-ancestor", head, remote], cwd=path, check=False)
    if local_is_ancestor.returncode == 0:
        _run(["git", "merge", "--ff-only", f"origin/{branch}"], cwd=path)
        synced = _sha(path)
        if synced != remote:
            raise WorkspaceError("fast-forward did not reach exact remote branch head")
        return WorkspaceContext(path, branch, synced, True)
    remote_is_ancestor = _run(
        ["git", "merge-base", "--is-ancestor", remote, head], cwd=path, check=False)
    if remote_is_ancestor.returncode == 0:
        raise WorkspaceError(
            f"local canonical branch has unpublished commits; GitHub-only resume required: {branch}")
    raise WorkspaceError(f"local/remote canonical branch diverged: {branch}")


def _sync_unchecked_local_ref(control_root: str | Path, branch: str) -> None:
    """Before attaching an unregistered local branch, make it reproducible from origin.

    Behind-only local refs may be advanced to the published remote ref because no
    worktree currently owns them. Ahead/diverged refs BLOCK before any new
    worktree path is created, so a failed resume leaves no misleading workspace.
    """
    local = _sha(control_root, branch)
    remote = _sha(control_root, f"origin/{branch}")
    if local == remote:
        return
    local_is_ancestor = _run(
        ["git", "merge-base", "--is-ancestor", local, remote],
        cwd=control_root, check=False)
    if local_is_ancestor.returncode == 0:
        _run(["git", "branch", "-f", branch, f"origin/{branch}"], cwd=control_root)
        if _sha(control_root, branch) != remote:
            raise WorkspaceError("local branch ref did not sync to exact remote head")
        return
    remote_is_ancestor = _run(
        ["git", "merge-base", "--is-ancestor", remote, local],
        cwd=control_root, check=False)
    if remote_is_ancestor.returncode == 0:
        raise WorkspaceError(
            f"unregistered local branch has unpublished commits; GitHub-only resume required: {branch}")
    raise WorkspaceError(f"unregistered local/remote branch diverged: {branch}")


def materialize(control_root: str | Path, *, issue: int, branch: str,
                start_sha: str, mode: str, branch_exists: bool) -> WorkspaceContext:
    if issue <= 0 or not _SHA_RE.fullmatch(start_sha.lower()):
        raise WorkspaceError("workspace requires positive Issue and exact start SHA")
    ref = _branch_ref(branch)
    _fetch(control_root, branch, branch_exists)

    for path, registered_ref in _worktrees(control_root):
        if registered_ref == ref:
            if not branch_exists:
                if mode != "fresh":
                    raise WorkspaceError(f"{mode} execution requires existing remote canonical branch")
                if not Path(path).exists() or not _clean(path):
                    raise WorkspaceError(f"fresh registered worktree is missing or dirty: {path}")
                head = _sha(path)
                if head != start_sha.lower():
                    raise WorkspaceError("fresh local-only worktree head does not match Claim start SHA")
                return WorkspaceContext(path, branch, head, True)
            return _sync_registered_to_remote(path, branch)

    target = Path(tempfile.gettempdir()) / f"huayan-task-{issue}"
    if target.exists():
        raise WorkspaceError(f"unregistered task workspace path already exists: {target}")

    local_branch = _run(["git", "show-ref", "--verify", "--quiet", ref],
                        cwd=control_root, check=False).returncode == 0
    if branch_exists:
        if local_branch:
            _sync_unchecked_local_ref(control_root, branch)
            _run(["git", "worktree", "add", str(target), branch], cwd=control_root)
        else:
            _run(["git", "worktree", "add", "-b", branch, str(target), f"origin/{branch}"],
                 cwd=control_root)
        return _sync_registered_to_remote(str(target), branch)

    if mode != "fresh":
        raise WorkspaceError(f"{mode} execution requires existing remote canonical branch")
    if local_branch:
        raise WorkspaceError(
            f"canonical local branch exists without remote/worktree evidence: {branch}")
    _run(["git", "worktree", "add", "-b", branch, str(target), start_sha],
         cwd=control_root)
    if not _clean(target):
        raise WorkspaceError("new task worktree is not clean")
    head = _sha(target)
    if head != start_sha.lower():
        raise WorkspaceError("fresh task worktree head does not match Claim start SHA")
    return WorkspaceContext(str(target), branch, head, False)


def release(control_root: str | Path, *, branch: str,
            result_readback_ok: bool = False) -> dict[str, object]:
    """B7 disposable workspace release.

    Releases the registered task worktree ONLY when it is clean AND its local
    branch/HEAD is proven exactly equal to the published canonical remote branch
    head AND the Result exact read-back succeeded. Dirty / ahead / diverged /
    unpublished state is fail-closed: never deleted, never overwritten.

    The remote canonical branch and PR always remain for Review/correction, so a
    restart can be reconstructed from GitHub + remote SAME branch/SAME PR
    without the original Developer workspace or session.
    """
    ref = _branch_ref(branch)
    path: str | None = None
    for candidate, registered_ref in _worktrees(control_root):
        if registered_ref == ref:
            path = candidate
            break
    if path is None:
        return {"ok": False, "code": "WORKSPACE-V2-RELEASE-BLOCK",
                "reason": f"no registered task worktree for {branch}"}

    clean = _clean(path)
    local_head = _sha(path)
    remote = _run(["git", "ls-remote", "origin", f"refs/heads/{branch}"],
                  cwd=control_root, check=False)
    remote_head = ""
    if remote.returncode == 0 and remote.stdout.strip():
        rows = [ln for ln in remote.stdout.splitlines() if ln.strip()]
        if len(rows) == 1:
            candidate = rows[0].split()[0].lower() if rows[0].split() else ""
            remote_head = candidate if _SHA_RE.fullmatch(candidate) else ""

    decision = workspace_release_decision(
        clean=clean, local_head=local_head, remote_head=remote_head or None,
        result_readback_ok=bool(result_readback_ok))
    if not decision.allowed:
        return {"ok": False, "code": "WORKSPACE-V2-RELEASE-BLOCK",
                "reason": decision.reason, "path": path}

    _run(["git", "worktree", "remove", path], cwd=control_root)
    return {"ok": True, "code": "WORKSPACE-V2-RELEASED", "path": path,
            "branch": branch, "head_sha": local_head, "authority": False}


def main(argv: Sequence[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--release", action="store_true",
                   help="release the registered task worktree (B7 disposable workspace)")
    p.add_argument("--result-readback-ok", action="store_true",
                   help="assert Result v2 exact read-back already succeeded")
    p.add_argument("--issue", type=int)
    p.add_argument("--branch", required=True)
    p.add_argument("--start-sha")
    p.add_argument("--mode", choices=["fresh", "resume", "correction"])
    p.add_argument("--control-root", default=".")
    args = p.parse_args(argv)

    if args.release:
        outcome = release(args.control_root, branch=args.branch,
                          result_readback_ok=args.result_readback_ok)
        print(json.dumps(outcome, ensure_ascii=False, indent=2))
        return 0 if outcome.get("ok") else 2

    if args.issue is None or not args.start_sha or not args.mode:
        p.error("--issue, --start-sha and --mode are required unless --release is used")
    try:
        exists = remote_branch_exists(args.control_root, args.branch)
        ctx = materialize(args.control_root, issue=args.issue, branch=args.branch,
                          start_sha=args.start_sha.lower(), mode=args.mode,
                          branch_exists=exists)
    except WorkspaceError as exc:
        print(json.dumps({"ok": False, "code": "WORKSPACE-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps({"ok": True, "code": "WORKSPACE-V2-READY", "workspace": ctx.as_dict()},
                     ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
