#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable cross-version entry into the accepted Local Execution Adapter.

This is a bootstrap ABI, not a second execution adapter. A compatible task
checkout may be stale, but once an Owner packet exists its execution semantics
must come from the latest accepted control-plane Git object rather than from the
candidate worktree's governance Python files.

Before adapter entry the bootstrap performs only bounded Git control-plane
plumbing: it refreshes the default remote-tracking accepted ref, resolves the
accepted commit, and reads maintained sources with ``git show``. Every Git child
has a hard timeout below the root contract's three-second no-progress limit.
The refresh changes only Git metadata under ``.git``; it never changes task
history, checkout, index, product source or candidate governance files. No
checkout, merge, rebase, stash, worktree, clone, queue selection, Claim/Result
or lifecycle mutation is permitted here.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys
import types
from pathlib import Path
from typing import Sequence

BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"
DEFAULT_ACCEPTED_REF = "refs/remotes/origin/main"
PACKET_ENV_VAR = "HUAYAN_LOCAL_EXECUTION_PACKET_FILE"
GIT_PLUMBING_TIMEOUT_SECONDS = 2.5

ACCEPTED_BOOTSTRAP_UNREADABLE = "ACCEPTED_BOOTSTRAP_UNREADABLE"
ACCEPTED_ADAPTER_INVALID = "ACCEPTED_ADAPTER_INVALID"
EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE = 30
EXIT_ACCEPTED_ADAPTER_INVALID = 31

_REQUIRED_ACCEPTED_SOURCES = (
    "tools/ai-governance/agent_governance/observable_process.py",
    "tools/ai-governance/control_plane_guard.py",
    "tools/ai-governance/local_execution_adapter.py",
)


class BootstrapStop(RuntimeError):
    def __init__(self, code: str, detail: str, exit_code: int) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail
        self.exit_code = exit_code


def packet_source_declared(argv: Sequence[str] | None = None) -> bool:
    """Whether this invocation names the unique Owner packet source.

    A no-packet invocation has no mutation authority and may fail closed through
    the in-worktree adapter for compatibility. Any invocation that can mutate
    must enter the accepted adapter through this bootstrap first.
    """
    args = list(argv or ())
    if "--packet-file" in args:
        index = args.index("--packet-file")
        return index + 1 < len(args) and bool(args[index + 1])
    return bool(os.environ.get(PACKET_ENV_VAR))


def _arg_value(argv: Sequence[str], flag: str, default: str | None = None) -> str | None:
    try:
        index = list(argv).index(flag)
    except ValueError:
        return default
    return argv[index + 1] if index + 1 < len(argv) else default


def _git(repo: Path, *args: str) -> str:
    try:
        proc = subprocess.run(
            ["git", "-C", str(repo), *args],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            timeout=GIT_PLUMBING_TIMEOUT_SECONDS,
            check=False,
        )
    except subprocess.TimeoutExpired as exc:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"git {' '.join(args)} exceeded {GIT_PLUMBING_TIMEOUT_SECONDS}s bootstrap limit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        ) from exc
    if proc.returncode != 0:
        detail = (proc.stderr or proc.stdout).strip()
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"git {' '.join(args)} failed: {detail}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return proc.stdout


def resolve_repo(repo: str | os.PathLike[str] | None = None) -> Path:
    hint = Path(repo or ".").resolve()
    root = _git(hint, "rev-parse", "--show-toplevel").strip()
    if not root:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "repository root is unreadable",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return Path(root).resolve()


def refresh_accepted_ref(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> None:
    """Refresh the canonical remote-tracking accepted ref without touching worktree.

    Explicit immutable commit/ref inputs are left untouched. The Huayan default
    ``refs/remotes/origin/main`` is refreshed by an explicit non-forced refspec,
    so a remote rewind/non-fast-forward update fails closed instead of silently
    replacing the local accepted reference. Candidate branch history is never
    merged/rebased/checked out as a side effect.
    """
    if accepted_ref != DEFAULT_ACCEPTED_REF:
        return
    print("PROGRESS bootstrap refresh accepted origin/main", flush=True)
    _git(
        repo,
        "fetch",
        "--no-tags",
        "origin",
        "refs/heads/main:refs/remotes/origin/main",
    )


def resolve_accepted_commit(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> str:
    commit = _git(repo, "rev-parse", "--verify", f"{accepted_ref}^{{commit}}").strip().lower()
    if len(commit) != 40:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"accepted ref {accepted_ref!r} did not resolve to a commit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return commit


def read_control_source(repo: Path, commit: str, path: str) -> str:
    print(f"PROGRESS bootstrap read accepted {path}", flush=True)
    return _git(repo, "show", f"{commit}:{path}")


def _install_module(name: str, source: str, pseudo_file: str, *, package: bool = False):
    module = types.ModuleType(name)
    module.__file__ = pseudo_file
    module.__package__ = name if package else name.rpartition(".")[0]
    if package:
        module.__path__ = []
    sys.modules[name] = module
    exec(compile(source, pseudo_file, "exec"), module.__dict__)
    return module


def _accepted_module_sources(repo: Path, commit: str) -> dict[str, str]:
    sources: dict[str, str] = {}
    for path in _REQUIRED_ACCEPTED_SOURCES:
        sources[path] = read_control_source(repo, commit, path)
    return sources


def _run_loaded_adapter(
    sources: dict[str, str],
    commit: str,
    argv: Sequence[str],
    repo: Path,
) -> int:
    names = (
        "agent_governance",
        "agent_governance.observable_process",
        "control_plane_guard",
        "local_execution_adapter",
    )
    missing = object()
    previous = {name: sys.modules.get(name, missing) for name in names}
    try:
        package = types.ModuleType("agent_governance")
        package.__package__ = "agent_governance"
        package.__path__ = []
        package.__file__ = f"<git:{commit}:tools/ai-governance/agent_governance/__init__.py>"
        sys.modules["agent_governance"] = package

        obs = _install_module(
            "agent_governance.observable_process",
            sources["tools/ai-governance/agent_governance/observable_process.py"],
            f"<git:{commit}:tools/ai-governance/agent_governance/observable_process.py>",
        )
        package.observable_process = obs
        _install_module(
            "control_plane_guard",
            sources["tools/ai-governance/control_plane_guard.py"],
            f"<git:{commit}:tools/ai-governance/control_plane_guard.py>",
        )
        adapter = _install_module(
            "local_execution_adapter",
            sources["tools/ai-governance/local_execution_adapter.py"],
            f"<git:{commit}:tools/ai-governance/local_execution_adapter.py>",
        )
        entry = getattr(adapter, "run_local_execution_adapter", None)
        if not callable(entry):
            raise BootstrapStop(
                ACCEPTED_ADAPTER_INVALID,
                "accepted local_execution_adapter has no callable run_local_execution_adapter",
                EXIT_ACCEPTED_ADAPTER_INVALID,
            )
        return int(entry(list(argv), repo=repo))
    finally:
        for name in reversed(names):
            old = previous[name]
            if old is missing:
                sys.modules.pop(name, None)
            else:
                sys.modules[name] = old


def run_accepted_local_execution_adapter(
    argv: Sequence[str] | None = None,
    *,
    repo: str | os.PathLike[str] | None = None,
    accepted_ref: str | None = None,
) -> int:
    """Load and execute the ONE adapter implementation from accepted Git objects."""
    args = list(sys.argv[1:] if argv is None else argv)
    repo_arg = repo or _arg_value(args, "--repo", ".")
    ref = str(accepted_ref or _arg_value(args, "--accepted-ref", DEFAULT_ACCEPTED_REF))
    payload = {
        "schema": BOOTSTRAP_ABI,
        "ok": False,
        "code": "",
        "accepted_ref": ref,
        "accepted_commit": "",
        "mutation_authority": False,
        "lifecycle_authority": False,
    }
    print("START local-execution-bootstrap", flush=True)
    try:
        worktree = resolve_repo(repo_arg)
        print(f"PROGRESS bootstrap repo={worktree}", flush=True)
        refresh_accepted_ref(worktree, ref)
        commit = resolve_accepted_commit(worktree, ref)
        payload["accepted_commit"] = commit
        print(f"PROGRESS bootstrap accepted_commit={commit}", flush=True)
        sources = _accepted_module_sources(worktree, commit)
        payload["ok"] = True
        payload["code"] = "BOOTSTRAP-OK"
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print("PROGRESS enter accepted local-execution-adapter", flush=True)
        return _run_loaded_adapter(sources, commit, args, worktree)
    except BootstrapStop as stop:
        payload["code"] = stop.code
        payload["detail"] = stop.detail
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print(f"FAIL {stop.code} {stop.detail}", flush=True)
        return stop.exit_code
    except (OSError, SyntaxError, ValueError) as exc:
        payload["code"] = ACCEPTED_ADAPTER_INVALID
        payload["detail"] = str(exc)
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print(f"FAIL {ACCEPTED_ADAPTER_INVALID} {exc}", flush=True)
        return EXIT_ACCEPTED_ADAPTER_INVALID


def main(argv: Sequence[str] | None = None) -> int:
    return run_accepted_local_execution_adapter(
        sys.argv[1:] if argv is None else argv
    )


if __name__ == "__main__":
    raise SystemExit(main())
