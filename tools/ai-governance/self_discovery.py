#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Self-discovery entrypoint (#2688 R3 bounded-adapter cutover).

Imported API stays backward-compatible by re-exporting self_discovery_core
read-only helpers.  The ordinary generic Developer request no longer enters the
Native-v2 global queue or claims project work: it enters the ONE canonical
bounded Local Execution Adapter (one Owner Local Execution Packet, no queue
scan, no Claim, no Result, no next-task selection).

#2768 cross-version rule: when an Owner packet is actually present, the generic
trigger enters the adapter implementation loaded from the latest accepted ADS
control-plane Git object through ``local_execution_bootstrap``.  A no-packet
invocation retains the R3 in-worktree adapter fast-fail only because it has zero
mutation authority.

The autonomous Native-v2 session and the legacy v1 bootstrap survive only
behind the explicit ``--legacy-audit`` bounded switch (audit / R4 retirement),
and are never reachable from generic packet execution.
"""
from __future__ import annotations

import os
import sys

import self_discovery_core as _core

BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"

for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)


def _arg_value(argv, flag):
    try:
        idx = argv.index(flag)
    except ValueError:
        return None
    return argv[idx + 1] if idx + 1 < len(argv) else None


def _is_generic_ready(argv):
    if "--issue-pointer" in argv:
        return False
    if "--ready" in argv:
        return True
    request = _arg_value(argv, "--request")
    if request is None:
        return False
    lowered = request.strip().lower()
    # #2703: consume the canonical detection surface rather than restating the
    # trigger rule here (a second driftable copy); the Developer generic entry
    # must be recognized by the same detection as detect_mode.
    return ("ready" in lowered
            or any(t.lower() in lowered for t in _core.SELF_DISCOVERY_TRIGGERS)
            or _core.is_developer_generic_request(request))


def _paged_native_v2_gh_json(cmd, context):
    """Native-v2 transport with page-bounded OPEN-Issue inventory reads.

    #2687 R2: the inventory endpoint is served by the bootstrap's single bounded
    reader (hard page cap + monotonic-advance proof) instead of a second
    pagination implementation here.  Non-inventory commands pass straight
    through to the Native-v2 transport.
    """
    import native_v2 as _nv2
    from bootstrap_remote_main import _read_open_issue_pages

    inventory = _nv2.open_issue_inventory_endpoint()
    if not cmd or inventory not in str(cmd[-1]):
        return _nv2._gh_json(cmd, context)
    return _read_open_issue_pages(_nv2._gh_json, per_page=100)


#: Adapter flags forwarded from the generic entry (#2688 R3).  The generic
#: Developer entry is allowed to carry ONLY these; anything else (ready-queue
#: selection, Claim, --issue-pointer scoping, ...) stays outside the ordinary
#: path by construction.
_ADAPTER_VALUE_FLAGS = ("--repo", "--accepted-ref", "--packet-file", "--stage",
                        "--writer-id", "--workspace-id", "--lease-id", "--fence-token",
                        "--release-fence", "--wall-deadline-seconds",
                        "--assignment-generation")
_ADAPTER_BOOL_FLAGS = ("--acquire-fence",)


def _forward_bounded_adapter_args(argv):
    """Keep only recognized canonical-adapter flags from a generic request."""
    forward = []
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg == "--run":
            forward.extend(argv[index:])
            break
        if arg in _ADAPTER_VALUE_FLAGS:
            if index + 1 < len(argv):
                forward.extend([arg, argv[index + 1]])
                index += 2
                continue
            index += 1
            continue
        if arg in _ADAPTER_BOOL_FLAGS:
            forward.append(arg)
        index += 1
    return forward


def _recovered_identity_argv(argv):
    """Recover the workspace-bound stable executor identity (#2770 packet-007).

    Returns ``[]`` when an explicit writer/workspace is already present, and also
    when no *valid* local receipt exists: every failure mode (unprovisioned,
    invalid, copied/foreign receipt) is deliberately left to the ONE adapter so it
    stays the single place that classifies it.  No session/cache/chat fallback.
    """
    if _arg_value(argv, "--writer-id") or _arg_value(argv, "--workspace-id"):
        return []
    repo = _arg_value(argv, "--repo") or os.getcwd()
    try:
        from agent_governance import workspace_entry as we

        return we.validate_executor_identity(repo).argv()
    except Exception:
        return []


def _run_bounded_local_execution(argv):
    """Enter the ONE canonical bounded Local Execution Adapter.

    Packet-bearing execution uses accepted control-plane code.  The generic
    Developer trigger never selects a queue candidate, Claims, publishes a
    Result or continues into a second task.
    """
    forward = _forward_bounded_adapter_args(argv)
    from local_execution_bootstrap import (
        executor_assignment_declared,
        packet_source_declared,
        run_accepted_local_execution_adapter,
    )
    # #2770 packet-004: a complete executor identity with no local packet source
    # is a bounded assignment intent and must reach the latest accepted resolver
    # through the cross-version bootstrap instead of this checkout's copy.
    if packet_source_declared(forward) or executor_assignment_declared(forward):
        return run_accepted_local_execution_adapter(forward)
    # #2770 packet-007: with neither an explicit packet source nor an explicit
    # identity, a provisioned workspace-bound capability may supply the stable
    # identity; the accepted resolver is then entered exactly as an explicit
    # identity-only intent would be.  Unprovisioned/invalid/foreign receipts keep
    # the historical routing and are classified by the ONE adapter.
    recovered = _recovered_identity_argv(forward)
    if recovered:
        return run_accepted_local_execution_adapter([*forward, *recovered])
    from local_execution_adapter import run_local_execution_adapter
    return run_local_execution_adapter(forward)


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args:
        if _is_generic_ready(args):
            # Generic Developer execution never enters the autonomous session,
            # even if callers retain a legacy switch in their invocation.
            return _run_bounded_local_execution(
                [a for a in args if a != "--legacy-audit"])
        audit = [a for a in args if a != "--legacy-audit"]
        issue = _arg_value(audit, "--issue-pointer")
        if not issue:
            from bootstrap_remote_main import _legacy_bootstrap_main
            return _legacy_bootstrap_main(audit)
        # Explicit legacy/audit compatibility only: an explicitly named
        # ``--legacy-audit`` plus an explicit Issue pointer.  Never reachable
        # from the generic trigger and never the ordinary production path.
        from native_v2_production_session import run_native_v2_session
        forward = ["--issue", issue]
        profile = _arg_value(audit, "--profile")
        if profile:
            forward += ["--profile", profile]
        agent_id = _arg_value(audit, "--agent-id")
        if agent_id:
            forward += ["--agent-id", agent_id]
        if "--no-claim" in audit:
            forward += ["--no-claim"]
        return run_native_v2_session(forward, gh_json=_paged_native_v2_gh_json)
    return _run_bounded_local_execution(args)


if __name__ == "__main__":
    raise SystemExit(main())
