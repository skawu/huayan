#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Retired Self-discovery compatibility facade.

R4 retirement rule: this file name may remain temporarily for callers that have
not yet been deleted, but it no longer discovers/selects tasks, exposes queue or
Claim helpers, re-exports ``self_discovery_core``, or provides any legacy/audit
execution path.  Every ordinary invocation terminates at the ONE canonical
``local_execution_adapter``.  With no Owner-prepared packet the adapter fails
closed as ``NO_LOCAL_EXECUTION_PACKET``.
"""
from __future__ import annotations

import sys

_ADAPTER_VALUE_FLAGS = (
    "--repo",
    "--accepted-ref",
    "--packet-file",
    "--stage",
    "--fence-token",
    "--release-fence",
    "--wall-deadline-seconds",
    "--return-evidence",
)
_ADAPTER_BOOL_FLAGS = ("--acquire-fence",)


def _forward_adapter_args(argv):
    """Forward only canonical Local Execution Adapter arguments.

    Historical ``--request`` / ``--ready`` / ``--issue-pointer`` / profile /
    agent-id / legacy-audit arguments are intentionally ignored rather than
    reactivating any task-selection or lifecycle path.
    """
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


def main(argv=None):
    from local_execution_adapter import run_local_execution_adapter

    args = list(sys.argv[1:] if argv is None else argv)
    return run_local_execution_adapter(_forward_adapter_args(args))


if __name__ == "__main__":
    raise SystemExit(main())
