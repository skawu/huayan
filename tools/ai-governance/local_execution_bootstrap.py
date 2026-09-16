#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable cross-version entry into the accepted Local Execution Adapter.

This is a bootstrap ABI, not a second execution adapter. A compatible task
checkout may be stale, but once an Owner packet exists its execution semantics
must come from the latest accepted-control-plane Git object rather than from the
candidate worktree's governance Python files.

Before adapter entry the bootstrap performs only bounded Git control-plane
plumbing. It discovers the advertised remote ``main`` SHA, fetches that exact
object, proves the local accepted ref can move to it only by fast-forward,
re-confirms the remote advertisement, and updates the remote-tracking ref with
compare-and-swap semantics. It then reads the maintained adapter sources from
the accepted Git object. Every Git child has a hard timeout below the root
contract's three-second no-progress limit.

Bootstrap metadata mutation is restricted to Git metadata under ``.git``; it
never changes task history, checkout, index, product source or candidate
governance files. During accepted-adapter execution, candidate governance
Python paths/modules are temporarily isolated so an unmodelled dependency
fails closed rather than leaking in from the stale task tree. No checkout,
merge, rebase, stash, worktree, clone, queue selection, Claim/Result or
lifecycle mutation is permitted here.
"""
from __future__ import annotations

import json
import os
import re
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
ACCEPTED_REF_OVERRIDE_DENIED = "ACCEPTED_REF_OVERRIDE_DENIED"
EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE = 30
EXIT_ACCEPTED_ADAPTER_INVALID = 31
EXIT_ACCEPTED_REF_OVERRIDE_DENIED = 35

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
    """Whether this invocation expresses Owner-packet execution intent.

    The presence of ``--packet-file`` is enough to route through the accepted
    bootstrap even when its value is malformed; malformed packet arguments must
    never fall back to stale task-tree execution. The environment form follows
    the same rule when it contains a non-empty packet source.
    """
    args = list(argv or ())
    if "--packet-file" in args:
        return True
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
            f"git {' '.join(args)} failed: {detail or f'rc={proc.returncode}'}",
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


def resolve_accepted_commit(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> str:
    commit = _git(repo, "rev-parse", "--verify", f"{accepted_ref}^{{commit}}").strip().lower()
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"accepted ref {accepted_ref!r} did not resolve to a commit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return commit


def _advertised_main_commit(repo: Path) -> str:
    text = _git(repo, "ls-remote", "origin", "refs/heads/main").strip()
    rows = [line.split() for line in text.splitlines() if line.strip()]
    if len(rows) != 1 or len(rows[0]) < 2 or rows[0][1] != "refs/heads/main":
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "origin main advertisement is missing or ambiguous",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    commit = rows[0][0].lower()
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"origin main advertised invalid commit {commit!r}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return commit


def refresh_accepted_ref(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> None:
    """Forward-only refresh of canonical accepted ``origin/main``.

    Read-only callers may pass an explicit immutable ref/commit and skip the
    network refresh. Production packet execution is separately fixed to
    ``DEFAULT_ACCEPTED_REF`` by ``run_accepted_local_execution_adapter``.

    For the default ref this function:
    1. requires an already-readable local accepted ref;
    2. reads the server-advertised main SHA;
    3. fetches that exact advertised object into Git object storage/FETCH_HEAD;
    4. proves the previous accepted ref is an ancestor of the advertised SHA;
    5. re-reads the remote advertisement and requires it to be unchanged;
    6. updates the remote-tracking ref using ``update-ref <new> <old>`` CAS.

    Therefore a missing accepted ref, rewind, divergence, concurrent local ref
    move, changing remote advertisement or unreadable remote fails closed before
    accepted Authority changes.
    """
    if accepted_ref != DEFAULT_ACCEPTED_REF:
        return

    local_commit = resolve_accepted_commit(repo, DEFAULT_ACCEPTED_REF)
    print("PROGRESS bootstrap discover accepted origin/main", flush=True)
    remote_commit = _advertised_main_commit(repo)
    if local_commit == remote_commit:
        print("PROGRESS bootstrap accepted origin/main already current", flush=True)
        return

    print(f"PROGRESS bootstrap fetch accepted object {remote_commit[:12]}", flush=True)
    _git(repo, "fetch", "--no-tags", "origin", remote_commit)
    resolved_remote = resolve_accepted_commit(repo, remote_commit)
    if resolved_remote != remote_commit:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "fetched accepted object does not resolve to advertised commit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )

    try:
        _git(repo, "merge-base", "--is-ancestor", local_commit, remote_commit)
    except BootstrapStop as exc:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"accepted origin/main rewind/divergence denied: local={local_commit} "
            f"remote={remote_commit}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        ) from exc

    confirmed_remote = _advertised_main_commit(repo)
    if confirmed_remote != remote_commit:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"origin main changed during bootstrap: first={remote_commit} "
            f"second={confirmed_remote}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )

    _git(repo, "update-ref", DEFAULT_ACCEPTED_REF, remote_commit, local_commit)
    print(f"PROGRESS bootstrap accepted origin/main={remote_commit}", flush=True)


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


def _path_is_under(path_text: str, root: Path) -> bool:
    try:
        candidate = Path(path_text).resolve()
    except (OSError, RuntimeError, ValueError):
        return False
    return candidate == root or root in candidate.parents


def _candidate_module_snapshot(governance_root: Path) -> dict[str, object]:
    """Remove already-imported candidate governance modules for the run window."""
    removed: dict[str, object] = {}
    for name, module in list(sys.modules.items()):
        filename = getattr(module, "__file__", None)
        if filename and _path_is_under(str(filename), governance_root):
            removed[name] = module
            sys.modules.pop(name, None)
    return removed


def _without_candidate_paths(governance_root: Path) -> list[str]:
    original = list(sys.path)
    filtered = []
    for entry in original:
        if entry and _path_is_under(entry, governance_root):
            continue
        filtered.append(entry)
    sys.path[:] = filtered
    return original


def _run_loaded_adapter(
    sources: dict[str, str],
    commit: str,
    argv: Sequence[str],
    repo: Path,
) -> int:
    """Execute accepted adapter with candidate-governance Python state isolated."""
    governance_root = (repo / "tools" / "ai-governance").resolve()
    names = (
        "agent_governance",
        "agent_governance.observable_process",
        "control_plane_guard",
        "local_execution_adapter",
    )
    missing = object()
    previous_targets = {name: sys.modules.get(name, missing) for name in names}
    removed_candidate_modules = _candidate_module_snapshot(governance_root)
    original_path = _without_candidate_paths(governance_root)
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
    except BootstrapStop:
        raise
    except Exception as exc:  # noqa: BLE001 - unknown accepted dependency => fail closed
        raise BootstrapStop(
            ACCEPTED_ADAPTER_INVALID,
            f"accepted adapter load/execute failed: {type(exc).__name__}: {exc}",
            EXIT_ACCEPTED_ADAPTER_INVALID,
        ) from exc
    finally:
        for name in reversed(names):
            old = previous_targets[name]
            if old is missing:
                sys.modules.pop(name, None)
            else:
                sys.modules[name] = old
        for name, module in removed_candidate_modules.items():
            sys.modules[name] = module
        sys.path[:] = original_path


def _runtime_accepted_ref(argv: Sequence[str], explicit_ref: str | None) -> str:
    """Production packet execution cannot redirect runtime Authority."""
    requested = str(explicit_ref or _arg_value(argv, "--accepted-ref", DEFAULT_ACCEPTED_REF))
    if requested != DEFAULT_ACCEPTED_REF:
        raise BootstrapStop(
            ACCEPTED_REF_OVERRIDE_DENIED,
            f"packet execution accepted_ref override denied: {requested!r}; "
            f"Authority is {DEFAULT_ACCEPTED_REF!r}",
            EXIT_ACCEPTED_REF_OVERRIDE_DENIED,
        )
    return DEFAULT_ACCEPTED_REF


def run_accepted_local_execution_adapter(
    argv: Sequence[str] | None = None,
    *,
    repo: str | os.PathLike[str] | None = None,
    accepted_ref: str | None = None,
) -> int:
    """Load and execute the ONE adapter implementation from accepted Git objects."""
    args = list(sys.argv[1:] if argv is None else argv)
    repo_arg = repo or _arg_value(args, "--repo", ".")
    payload = {
        "schema": BOOTSTRAP_ABI,
        "ok": False,
        "code": "",
        "accepted_ref": DEFAULT_ACCEPTED_REF,
        "accepted_commit": "",
        "mutation_authority": False,
        "lifecycle_authority": False,
    }
    print("START local-execution-bootstrap", flush=True)
    try:
        ref = _runtime_accepted_ref(args, accepted_ref)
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
