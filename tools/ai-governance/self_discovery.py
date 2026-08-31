#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Huayan Agent entrypoint.

The import surface remains backward-compatible for legacy tests/migration tools,
but ordinary writable execution requests are hard-routed through the remote-main
Native-v2 launcher. Legacy ``self_discovery_core`` is not an ordinary execution
fallback after the V3.1 cutover.
"""
from __future__ import annotations

import re
import sys

import self_discovery_core as _core

# Preserve non-production import compatibility used by existing tests/tools.
for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)


def _arg_value(argv, flag):
    try:
        idx = argv.index(flag)
    except ValueError:
        return None
    return argv[idx + 1] if idx + 1 < len(argv) else None


def _issue_number(value):
    if value is None:
        return None
    match = re.search(r"(?:^|#)([1-9][0-9]*)$", value.strip())
    if not match:
        raise ValueError("--issue-pointer must resolve to one positive Issue number")
    return int(match.group(1))


def _is_generic_ready(argv):
    if "--ready" in argv:
        return True
    request = _arg_value(argv, "--request")
    if request is None:
        return False
    lowered = request.strip().lower()
    return ("ready" in lowered
            or any(t.lower() in lowered for t in _core.SELF_DISCOVERY_TRIGGERS))


def _is_ordinary_execution(argv):
    # Explicit task execution and generic Ready execution both use Native-v2.
    return "--issue-pointer" in argv or _is_generic_ready(argv)


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    if not _is_ordinary_execution(args):
        # Intake/non-writable compatibility only. This path must never select or
        # execute ordinary Ready work; writable execution requires Ready/Issue.
        return _core.main(args)

    from bootstrap_remote_main import main as bootstrap_main

    bootstrap_args = []
    profile = _arg_value(args, "--profile")
    if profile:
        bootstrap_args += ["--profile", profile]
    agent_id = _arg_value(args, "--agent-id")
    if agent_id:
        bootstrap_args += ["--agent-id", agent_id]
    if "--no-claim" in args:
        bootstrap_args.append("--no-claim")

    if "--issue-pointer" in args:
        try:
            issue = _issue_number(_arg_value(args, "--issue-pointer"))
        except ValueError as exc:
            print(f"ENTRY BLOCK: {exc}", file=sys.stderr)
            return 2
        bootstrap_args += ["--issue", str(issue)]

    return bootstrap_main(bootstrap_args)


if __name__ == "__main__":
    raise SystemExit(main())
