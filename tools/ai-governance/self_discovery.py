#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Self-discovery entrypoint.

Imported API stays backward-compatible by re-exporting self_discovery_core.
CLI generic Ready requests are bootstrapped from actual remote main so a stale
task checkout can never own control-plane authority.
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


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    if not _is_generic_ready(args):
        return _core.main(args)

    from bootstrap_remote_main import main as bootstrap_main

    bootstrap_args = []
    profile = _arg_value(args, "--profile")
    if profile:
        bootstrap_args += ["--profile", profile]
    if "--no-claim" in args:
        bootstrap_args.append("--no-claim")
    return bootstrap_main(bootstrap_args)


if __name__ == "__main__":
    raise SystemExit(main())
