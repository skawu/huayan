#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Canonical Owner-centric ADS local-execution bootstrap.

R4 retirement rule: this executable has exactly one production purpose — enter
``local_execution_adapter``.  It does not expose Native-v2 autonomous session
helpers, v1 actuators, queue/Claim/Result orchestration, or ``--legacy-audit``.
Historical implementation files, if still retained temporarily for R4 audit,
are not imported and are therefore not executable through this facade.
"""
from __future__ import annotations

import sys


def run_local_execution_adapter(argv=None):
    """Enter the one canonical bounded Local Execution Adapter."""
    from local_execution_adapter import run_local_execution_adapter as _run
    return _run(argv)


def main(argv=None):
    return run_local_execution_adapter(
        list(sys.argv[1:] if argv is None else argv))


if __name__ == "__main__":
    raise SystemExit(main())
