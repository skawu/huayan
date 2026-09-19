#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable bootstrap facade for the Owner-centric ADS local execution plane.

The large historical bootstrap implementation is retained in
``_bootstrap_remote_main_impl.py`` for bounded legacy/audit compatibility only.
The ordinary Local-Agent entry no longer scans the Global Ready Queue, Claims
work or publishes lifecycle Results.  When an Owner Local Execution Packet is
present, execution is delegated through the cross-version bootstrap ABI so the
ONE canonical ``local_execution_adapter`` implementation is loaded from the
latest accepted control-plane Git object rather than from stale task-tree
Python files.

A no-packet invocation has zero mutation authority and retains the R3 in-tree
adapter fast-fail for compatibility.  Explicit legacy audit remains reachable
only through ``--legacy-audit`` and is never the generic packet execution path.
"""
from __future__ import annotations

import sys

import _bootstrap_remote_main_impl as _impl

BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"

# Preserve the historical import/helper surface for tests and R4 retirement.
# The public ordinary main() below deliberately does NOT enter the historical
# autonomous session.
for _name in dir(_impl):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_impl, _name)


def run_native_v2_session(argv=None, **kwargs):
    """Explicit legacy compatibility helper; never the ordinary main() path."""
    from native_v2_production_session import run_native_v2_session as _run
    return _run(argv, **kwargs)


def run_local_execution_adapter(argv=None):
    """Enter the ONE adapter; packet execution always uses accepted ADS code."""
    args_list = list(argv or ())
    from local_execution_bootstrap import (
        packet_source_declared,
        run_accepted_local_execution_adapter,
    )
    if packet_source_declared(args_list):
        return run_accepted_local_execution_adapter(args_list)
    # No packet => zero mutation authority.  Preserve the R3 no-packet fast-fail
    # and its existing tests without granting stale governance write authority.
    from local_execution_adapter import run_local_execution_adapter as _run
    return _run(args_list)


def main(argv=None):
    args_list = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args_list:
        return _impl._legacy_bootstrap_main(args_list)
    return run_local_execution_adapter(args_list)


if __name__ == "__main__":
    raise SystemExit(main())
