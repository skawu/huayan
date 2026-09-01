#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Self-discovery entrypoint (Native-v2 hard cutover, RB-06).

Imported API stays backward-compatible by re-exporting self_discovery_core
read-only helpers.  The ordinary generic Developer request enters the ONE
Native-v2 global queue ONLY: Ready -> exactly-one Work Control v2 ->
Native Queue -> resolver -> execution. Queue empty is a normal terminal for
the run and NEVER a v1 fallback signal. The legacy v1 bootstrap survives only
behind the explicit ``--legacy-audit`` bounded switch (bootstrap_remote_main).
"""
from __future__ import annotations

import sys

import self_discovery_core as _core

# Preserve the import surface used by existing tests/tools, including selected
# underscore helpers. Only module identity/dunder metadata stays local.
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
    # Preserve exact canonical triggers, but also accept the ASCII Ready token so
    # Windows/PowerShell code-page corruption of surrounding Chinese text cannot
    # silently demote a generic Ready request to Explicit mode.
    return ("ready" in lowered
            or any(t.lower() in lowered for t in _core.SELF_DISCOVERY_TRIGGERS))


def _paged_native_v2_gh_json(cmd, context):
    """Native-v2 transport with complete OPEN-Issue inventory pagination.

    The Global Developer Ready Queue is derived from *all* OPEN Issues.  GitHub
    caps a REST page at 100 items, so ordinary self-discovery must never treat a
    single page as the global work pool.  All other live facts delegate to the
    canonical Native-v2 transport unchanged.
    """
    import native_v2 as _nv2

    inventory = "repos/skawu/huayan/issues?state=open&per_page=100"
    if not cmd or cmd[-1] != inventory:
        return _nv2._gh_json(cmd, context)

    out = []
    page = 1
    while True:
        page_cmd = list(cmd)
        page_cmd[-1] = f"{inventory}&page={page}"
        batch = _nv2._gh_json(page_cmd, f"{context} page {page}")
        if not isinstance(batch, list):
            raise _nv2.NativeV2Error(
                f"OPEN Issue inventory page {page} is not a list")
        out.extend(batch)
        if len(batch) < 100:
            return out
        page += 1
        if page > 1000:
            raise _nv2.NativeV2Error(
                "OPEN Issue inventory pagination exceeded safety cap")


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    # RB-06 hard cutover: the ordinary entry is Native-v2 only. The legacy v1
    # control plane is reachable ONLY through the explicit bounded audit
    # switch; it is never an ordinary fallback.
    if "--legacy-audit" in args:
        if _is_generic_ready(args):
            # generic + legacy-audit is still Native-v2 only (zero fallback)
            args = [a for a in args if a != "--legacy-audit"]
        else:
            from bootstrap_remote_main import _legacy_bootstrap_main
            return _legacy_bootstrap_main(args[args.index("--legacy-audit") + 1:]
                                          if args.index("--legacy-audit") + 1
                                          < len(args) else [])
    from bootstrap_remote_main import run_native_v2_session
    forward = []
    profile = _arg_value(args, "--profile")
    if profile:
        forward += ["--profile", profile]
    agent_id = _arg_value(args, "--agent-id")
    issue = _arg_value(args, "--issue-pointer")
    if agent_id:
        forward += ["--agent-id", agent_id]
    if issue:
        forward += ["--issue", issue]
    return run_native_v2_session(forward, gh_json=_paged_native_v2_gh_json)


if __name__ == "__main__":
    raise SystemExit(main())
