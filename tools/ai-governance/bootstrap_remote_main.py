#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable bootstrap facade for the Owner-centric ADS local execution plane.

The large historical bootstrap implementation is retained in
``_bootstrap_remote_main_impl.py`` for bounded legacy/audit compatibility only.
The ordinary Local-Agent entry no longer scans the Global Ready Queue, Claims
work or publishes lifecycle Results. It enters the ONE canonical
``local_execution_adapter`` instead.

Explicit legacy audit remains reachable only through ``--legacy-audit`` and is
not the generic Developer execution path.
"""
from __future__ import annotations

import sys

import _bootstrap_remote_main_impl as _impl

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
    """Enter the one canonical bounded Local Execution Adapter."""
    from local_execution_adapter import run_local_execution_adapter as _run
    return _run(argv)


def main(argv=None):
    args_list = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args_list:
        return _impl._legacy_bootstrap_main(args_list)
    return run_local_execution_adapter(args_list)


if __name__ == "__main__":
    raise SystemExit(main())
