#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Remote-main launcher for the Huayan Native-v2 production control plane.

The current checkout is workspace state, never control-plane authority. Ordinary
Developer execution is resolved from the actual remote ``main`` in a disposable
external worktree and enters ``native_v2.py`` only.

Hard-cutover invariant: this launcher has no ordinary legacy Ready queue,
``huayan-execution:v1`` authority, admission actuator, Claim-v1, machine-state
or v1 fallback path. One-time legacy migration is an Owner operation outside
this Developer launcher.
"""
from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SHA_RE = re.compile(r"^[0-9a-f]{40}$")
AGENT_ID_ENV = "HUAYAN_AGENT_ID"


class BootstrapError(RuntimeError):
    """Session-global control-plane failure."""


def _run(cmd: list[str], *, cwd: Path, capture: bool = True,
         check: bool = True) -> subprocess.CompletedProcess:
    try:
        proc = subprocess.run(
            cmd, cwd=str(cwd), capture_output=capture, text=True,
            encoding="utf-8", errors="replace")
    except OSError as exc:
        raise BootstrapError(f"cannot execute {cmd[0]!r}: {exc}") from exc
    if check and proc.returncode != 0:
        detail = (proc.stderr or proc.stdout or "").strip()
        raise BootstrapError(
            f"command failed rc={proc.returncode}: {' '.join(cmd)}"
            + (f" :: {detail}" if detail else ""))
    return proc


def repo_root() -> Path:
    proc = _run(["git", "rev-parse", "--show-toplevel"], cwd=Path.cwd())
    root = Path(proc.stdout.strip()).resolve()
    if not root.exists():
        raise BootstrapError("repository root is not readable")
    return root


def remote_main_sha(root: Path) -> str:
    proc = _run(["git", "ls-remote", "origin", "refs/heads/main"], cwd=root)
    parts = proc.stdout.strip().split()
    sha = parts[0].lower() if parts else ""
    if not SHA_RE.fullmatch(sha):
        raise BootstrapError("cannot resolve actual origin/main SHA")
    return sha


def fetch_remote_main(root: Path, sha: str) -> None:
    _run(["git", "fetch", "--prune", "origin", "main"], cwd=root, capture=False)
    probe = _run(["git", "cat-file", "-e", f"{sha}^{{commit}}"], cwd=root,
                 check=False)
    if probe.returncode != 0:
        raise BootstrapError(
            f"fetched origin/main does not contain expected commit {sha}")
    reread = remote_main_sha(root)
    if reread != sha:
        raise BootstrapError(
            f"origin/main moved during bootstrap: expected {sha}, live {reread}")


def resolve_agent_id(explicit: str | None = None) -> str:
    value = (explicit or os.environ.get(AGENT_ID_ENV) or "").strip()
    if not value:
        raise BootstrapError(
            f"Agent-instance identity missing: pass --agent-id or set {AGENT_ID_ENV}")
    if any(ch.isspace() for ch in value):
        raise BootstrapError("Agent-instance identity must not contain whitespace")
    return value


def run_native(control_root: Path, *, agent_id: str, profile: str | None,
               issue: int | None, no_claim: bool) -> int:
    entry = control_root / "tools/ai-governance/native_v2.py"
    if not entry.is_file():
        raise BootstrapError(
            "remote main does not contain Native-v2 production entry; fail-closed")
    cmd = [sys.executable, str(entry), "--agent-id", agent_id]
    if profile:
        cmd += ["--profile", profile]
    if issue is not None:
        cmd += ["--issue", str(issue)]
    if no_claim:
        cmd.append("--no-claim")
    proc = _run(cmd, cwd=control_root, capture=False, check=False)
    return proc.returncode


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Run Native-v2 Huayan control plane from actual remote main")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--issue", type=int, default=None)
    parser.add_argument("--agent-id", default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    try:
        agent_id = resolve_agent_id(args.agent_id)
        root = repo_root()
        sha = remote_main_sha(root)
        fetch_remote_main(root, sha)

        parent = Path(tempfile.mkdtemp(prefix="huayan-native-v2-")).resolve()
        control_root = parent / "main"
        added = False
        try:
            _run(["git", "worktree", "add", "--detach", "--force",
                  str(control_root), sha], cwd=root, capture=False)
            added = True
            print(f"control-plane: native-v2 remote-main@{sha}")
            return run_native(
                control_root, agent_id=agent_id, profile=args.profile,
                issue=args.issue, no_claim=args.no_claim)
        finally:
            if added:
                subprocess.run(
                    ["git", "worktree", "remove", "--force", str(control_root)],
                    cwd=str(root), capture_output=True, text=True,
                    encoding="utf-8", errors="replace")
            shutil.rmtree(parent, ignore_errors=True)
    except BootstrapError as exc:
        print(f"BOOTSTRAP BLOCK: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
