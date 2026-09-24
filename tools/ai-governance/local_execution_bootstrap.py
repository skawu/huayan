#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable accepted ADS bootstrap facade with zero-pointer Executor Host entry.

The prior cross-version bootstrap implementation is retained byte-for-byte in
``_local_execution_bootstrap_impl``.  Ordinary packet/assignment bootstrap
semantics remain unchanged.  ``--executor-host`` adds one generic Human entry:
stable writer/workspace identity is recovered from the already-provisioned
Git-metadata receipt; task/lease/generation pointers are refused; the original
accepted selector then loads the exact accepted Host entry from Git objects.
"""
from __future__ import annotations

import json
import os
import sys
from pathlib import Path
from typing import Sequence

import _local_execution_bootstrap_impl as _impl

# Stable cross-version source-level ABI.  check_local_execution_bootstrap.py
# intentionally reads this exact constant from carrier source with AST only.
BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"

_IDENTITY_FILENAME = "huayan-local-executor-identity.json"
_IDENTITY_SCHEMA = "huayan.local-executor-identity/v1"
_HOST_FLAG = "--executor-host"
_FORBIDDEN_HOST_FLAGS = frozenset({
    "--packet-file", "--writer-id", "--workspace-id", "--lease-id",
    "--assignment-generation", "--issue", "--pr", "--branch", "--sha",
    "--dispatch-id", "--generation",
})
_FORBIDDEN_HOST_ENV = (
    _impl.PACKET_ENV_VAR,
    _impl.LEASE_ID_ENV_VAR,
    _impl.ASSIGNMENT_GENERATION_ENV_VAR,
)
_original_run_accepted_local_execution_adapter = _impl.run_accepted_local_execution_adapter


def executor_host_declared(argv: Sequence[str] | None = None) -> bool:
    return _HOST_FLAG in list(argv or ())


def _host_identity(repo: Path) -> tuple[str, str]:
    """Read the existing stable identity receipt without importing task ADS."""
    git_dir = Path(_impl._git(repo, "rev-parse", "--absolute-git-dir").strip()).resolve()
    common_raw = _impl._git(repo, "rev-parse", "--git-common-dir").strip()
    common = Path(common_raw)
    if not common.is_absolute():
        common = (repo / common).resolve()
    else:
        common = common.resolve()
    raw = _impl._git(repo, "rev-parse", "--git-path", _IDENTITY_FILENAME).strip()
    path = Path(raw)
    if not path.is_absolute():
        path = (repo / path).resolve()
    else:
        path = path.resolve()
    if path != (git_dir / _IDENTITY_FILENAME).resolve():
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_REPO_MISMATCH,
            "stable executor identity receipt is not bound to this workspace git-dir",
            _impl.EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    try:
        data = json.loads(path.read_text(encoding="utf-8", errors="strict"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_PACKET_INVALID,
            f"stable executor identity receipt unreadable: {exc}",
            _impl.EXIT_BOOTSTRAP_PACKET_INVALID,
        ) from exc
    if not isinstance(data, dict) or data.get("schema") != _IDENTITY_SCHEMA:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_PACKET_INVALID,
            "stable executor identity receipt schema is missing/unsupported",
            _impl.EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    writer = str(data.get("writer_id") or "").strip()
    workspace = str(data.get("workspace_id") or "").strip()
    repository = str(data.get("repository") or "").strip().lower()
    recorded_root = str(data.get("repo_root") or "").strip()
    recorded_git_dir = str(data.get("git_dir") or "").strip()
    recorded_common = str(data.get("git_common_dir") or "").strip()
    if not writer or not workspace:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_PACKET_INVALID,
            "stable executor identity receipt has no writer_id/workspace_id",
            _impl.EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    if repository != _impl.CANONICAL_REPOSITORY:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_REPO_MISMATCH,
            f"stable executor identity repository {repository!r} is not canonical",
            _impl.EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    actual_root = os.path.normcase(os.path.realpath(str(repo)))
    checks = {
        "repo_root": (recorded_root, actual_root),
        "git_dir": (recorded_git_dir, os.path.normcase(os.path.realpath(str(git_dir)))),
        "git_common_dir": (
            recorded_common, os.path.normcase(os.path.realpath(str(common)))
        ),
    }
    drift = [
        name for name, (recorded, actual) in checks.items()
        if os.path.normcase(os.path.realpath(recorded)) != actual
    ]
    if drift:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_REPO_MISMATCH,
            "stable executor identity belongs to a different physical workspace: "
            + ", ".join(sorted(drift)),
            _impl.EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    return writer, workspace


def run_accepted_local_execution_adapter(
    argv: Sequence[str] | None = None,
    *,
    repo: str | os.PathLike[str] | None = None,
    accepted_ref: str | None = None,
) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    if not executor_host_declared(args):
        return int(_original_run_accepted_local_execution_adapter(
            args, repo=repo, accepted_ref=accepted_ref
        ))

    if any(flag in args for flag in _FORBIDDEN_HOST_FLAGS):
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_PACKET_INVALID,
            "generic Executor Host entry refuses Human task/identity/lease/generation pointers",
            _impl.EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    leaked = [name for name in _FORBIDDEN_HOST_ENV if os.environ.get(name)]
    if leaked:
        raise _impl.BootstrapStop(
            _impl.BOOTSTRAP_PACKET_INVALID,
            "generic Executor Host entry refuses stale per-assignment environment: "
            + ", ".join(leaked),
            _impl.EXIT_BOOTSTRAP_PACKET_INVALID,
        )

    repo_arg = repo or _impl._arg_value(args, "--repo", ".")
    worktree = _impl.resolve_repo(repo_arg)
    _impl.validate_canonical_repository(worktree)
    writer, workspace = _host_identity(worktree)
    # Machine-supplied stable identity is appended only after the Human entry has
    # been proven zero-pointer.  The original selector remains the ONE
    # main->development accepted projection/trust bridge.
    forward = list(args) + [
        "--writer-id", writer,
        "--workspace-id", workspace,
    ]
    return int(_original_run_accepted_local_execution_adapter(
        forward, repo=worktree, accepted_ref=accepted_ref
    ))


def main(argv: Sequence[str] | None = None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    try:
        return run_accepted_local_execution_adapter(args)
    except _impl.BootstrapStop as stop:
        payload = {
            "schema": BOOTSTRAP_ABI,
            "ok": False,
            "code": stop.code,
            "detail": stop.detail,
            "repository": _impl.CANONICAL_REPOSITORY,
            "mutation_authority": False,
            "lifecycle_authority": False,
        }
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print(f"FAIL {stop.code} {stop.detail}", flush=True)
        return stop.exit_code


# Preserve every established helper/test seam on the retained implementation.
_impl.executor_host_declared = executor_host_declared
_impl.run_accepted_local_execution_adapter = run_accepted_local_execution_adapter
_impl.main = main
_impl.BOOTSTRAP_ABI = BOOTSTRAP_ABI
sys.modules[__name__] = _impl

if __name__ == "__main__":
    raise SystemExit(main())
