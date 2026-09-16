#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Owner-side pre-publication check for Local Execution bootstrap compatibility.

The check never changes task history, checkout, index or product/governance
source. For the default accepted ref it may refresh only the remote-tracking
``origin/main`` Git ref so classification is against the latest accepted ADS.
It classifies task carriers that predate the stable cross-version bootstrap ABI
before an Owner publishes a Local Execution Packet. Such a carrier must be
migrated once by Owner action; Local Agent self-repair is never authorized.
"""
from __future__ import annotations

import argparse
import ast
import json
from pathlib import Path

import local_execution_bootstrap as bootstrap

BOOTSTRAP_OK = "BOOTSTRAP-OK"
PRE_BOOTSTRAP_CARRIER = "PRE_BOOTSTRAP_CARRIER"
BOOTSTRAP_CARRIER_UNREADABLE = "BOOTSTRAP_CARRIER_UNREADABLE"
ACCEPTED_ADAPTER_UNREADABLE = "ACCEPTED_ADAPTER_UNREADABLE"

EXIT_PRE_BOOTSTRAP_CARRIER = 32
EXIT_BOOTSTRAP_CARRIER_UNREADABLE = 33
EXIT_ACCEPTED_ADAPTER_UNREADABLE = 34

BOOTSTRAP_PATH = "tools/ai-governance/local_execution_bootstrap.py"
REMOTE_ENTRY_PATH = "tools/ai-governance/bootstrap_remote_main.py"
GENERIC_ENTRY_PATH = "tools/ai-governance/self_discovery.py"
ADAPTER_PATH = "tools/ai-governance/local_execution_adapter.py"


def _constant(source: str, name: str):
    tree = ast.parse(source)
    for node in tree.body:
        if isinstance(node, (ast.Assign, ast.AnnAssign)):
            targets = node.targets if isinstance(node, ast.Assign) else [node.target]
            if not any(isinstance(target, ast.Name) and target.id == name for target in targets):
                continue
            value = node.value
            if isinstance(value, ast.Constant):
                return value.value
    return None


def _source(repo: Path, commit: str, path: str) -> str:
    return bootstrap.read_control_source(repo, commit, path)


def _safe_source(repo: Path, commit: str, path: str) -> tuple[str | None, str | None]:
    try:
        return _source(repo, commit, path), None
    except bootstrap.BootstrapStop as exc:
        return None, exc.detail


def classify_carrier(
    repo: Path,
    carrier_ref: str,
    accepted_ref: str = bootstrap.DEFAULT_ACCEPTED_REF,
) -> dict[str, object]:
    """Return deterministic compatibility facts without mutating task source/history."""
    root = bootstrap.resolve_repo(repo)
    try:
        bootstrap.refresh_accepted_ref(root, accepted_ref)
        carrier_commit = bootstrap.resolve_accepted_commit(root, carrier_ref)
    except bootstrap.BootstrapStop as exc:
        return {
            "schema": "huayan.local-execution-bootstrap-check/v1",
            "ok": False,
            "code": BOOTSTRAP_CARRIER_UNREADABLE,
            "detail": exc.detail,
            "carrier_ref": carrier_ref,
            "carrier_commit": "",
            "accepted_ref": accepted_ref,
            "accepted_commit": "",
            "bootstrap_abi": bootstrap.BOOTSTRAP_ABI,
            "mutation_authority": False,
        }

    try:
        accepted_commit = bootstrap.resolve_accepted_commit(root, accepted_ref)
        _source(root, accepted_commit, ADAPTER_PATH)
    except bootstrap.BootstrapStop as exc:
        return {
            "schema": "huayan.local-execution-bootstrap-check/v1",
            "ok": False,
            "code": ACCEPTED_ADAPTER_UNREADABLE,
            "detail": exc.detail,
            "carrier_ref": carrier_ref,
            "carrier_commit": carrier_commit,
            "accepted_ref": accepted_ref,
            "accepted_commit": "",
            "bootstrap_abi": bootstrap.BOOTSTRAP_ABI,
            "mutation_authority": False,
        }

    reasons: list[str] = []
    sources: dict[str, str] = {}
    for path in (BOOTSTRAP_PATH, REMOTE_ENTRY_PATH, GENERIC_ENTRY_PATH):
        source, error = _safe_source(root, carrier_commit, path)
        if source is None:
            reasons.append(f"missing {path}: {error}")
        else:
            sources[path] = source

    if BOOTSTRAP_PATH in sources:
        abi = _constant(sources[BOOTSTRAP_PATH], "BOOTSTRAP_ABI")
        if abi != bootstrap.BOOTSTRAP_ABI:
            reasons.append(
                f"{BOOTSTRAP_PATH} ABI={abi!r}, expected {bootstrap.BOOTSTRAP_ABI!r}"
            )

    for path in (REMOTE_ENTRY_PATH, GENERIC_ENTRY_PATH):
        if path not in sources:
            continue
        source = sources[path]
        abi = _constant(source, "BOOTSTRAP_ABI")
        if abi != bootstrap.BOOTSTRAP_ABI:
            reasons.append(
                f"{path} ABI={abi!r}, expected {bootstrap.BOOTSTRAP_ABI!r}"
            )
        if "run_accepted_local_execution_adapter" not in source:
            reasons.append(f"{path} does not route packet execution to accepted adapter")

    code = PRE_BOOTSTRAP_CARRIER if reasons else BOOTSTRAP_OK
    return {
        "schema": "huayan.local-execution-bootstrap-check/v1",
        "ok": not reasons,
        "code": code,
        "detail": "; ".join(reasons),
        "carrier_ref": carrier_ref,
        "carrier_commit": carrier_commit,
        "accepted_ref": accepted_ref,
        "accepted_commit": accepted_commit,
        "bootstrap_abi": bootstrap.BOOTSTRAP_ABI,
        "worktree_control_plane_stale_allowed": True,
        "owner_migration_required": bool(reasons),
        "mutation_authority": False,
    }


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Owner pre-publication check: classify a task carrier as stable-"
            "bootstrap compatible or PRE_BOOTSTRAP_CARRIER."
        )
    )
    parser.add_argument("--repo", default=".")
    parser.add_argument("--carrier-ref", required=True)
    parser.add_argument("--accepted-ref", default=bootstrap.DEFAULT_ACCEPTED_REF)
    args = parser.parse_args(argv)

    print("START local-execution-bootstrap-check", flush=True)
    facts = classify_carrier(Path(args.repo), args.carrier_ref, args.accepted_ref)
    print(json.dumps(facts, ensure_ascii=False, sort_keys=True), flush=True)
    if facts["code"] == BOOTSTRAP_OK:
        print("DONE local-execution-bootstrap-check", flush=True)
        return 0
    print(f"FAIL {facts['code']} {facts.get('detail', '')}", flush=True)
    return {
        PRE_BOOTSTRAP_CARRIER: EXIT_PRE_BOOTSTRAP_CARRIER,
        BOOTSTRAP_CARRIER_UNREADABLE: EXIT_BOOTSTRAP_CARRIER_UNREADABLE,
        ACCEPTED_ADAPTER_UNREADABLE: EXIT_ACCEPTED_ADAPTER_UNREADABLE,
    }.get(str(facts["code"]), 1)


if __name__ == "__main__":
    raise SystemExit(main())
