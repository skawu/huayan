#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable bootstrap facade for the Native-v2 production control plane.

The large historical bootstrap implementation is retained byte-for-byte in
``_bootstrap_remote_main_impl.py`` for compatibility and bounded legacy-audit
support.  This public module re-exports its helper/API surface, but overrides
the ordinary default runner so every documented executable entry uses the same
Native-v2 production session:

OPEN work pool -> pre-Claim -> Claim v2 -> post-Claim -> non-terminal Developer
execution context.

No ordinary v1 fallback exists here.  The legacy actuator path remains reachable
only through the explicit ``--legacy-audit`` switch.
"""
from __future__ import annotations

import sys

import _bootstrap_remote_main_impl as _impl

# Preserve the historical import surface (including underscore helpers used by
# focused tests/tools) without duplicating implementation.  The public ordinary
# entrypoints below deliberately override the copied names.
for _name in dir(_impl):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_impl, _name)


def run_native_v2_session(argv=None, **kwargs):
    """One canonical ordinary Native-v2 production runner."""
    from native_v2_production_session import run_native_v2_session as _run
    return _run(argv, **kwargs)


def main(argv=None):
    args_list = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args_list:
        return _impl._legacy_bootstrap_main(args_list)
    return run_native_v2_session(argv)


if __name__ == "__main__":
    raise SystemExit(main())
