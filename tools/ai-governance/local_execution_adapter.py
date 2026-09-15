#!/usr/bin/env python3
"""Canonical Local Execution Adapter entry for Owner-centric ADS.

R3 starts fail-closed: until the exact Owner-prepared packet parser, writer
fence, command classifier and observable runner are fully implemented and
validated on this carrier, the adapter releases no mutation authority.

This module is the ONE ordinary Local-Agent execution-control adapter. It is
not a task queue, scheduler, Claim/Result actor or Owner replacement.
"""
from __future__ import annotations

import json

NO_LOCAL_EXECUTION_PACKET = "NO_LOCAL_EXECUTION_PACKET"
EXIT_NO_PACKET = 20


def run_local_execution_adapter(argv=None) -> int:
    """Fail closed until R3 packet validation/fencing is implemented."""
    del argv
    print("START local-execution-adapter", flush=True)
    print("PROGRESS no validated Owner packet has been released by the adapter", flush=True)
    print(json.dumps({
        "ok": False,
        "code": NO_LOCAL_EXECUTION_PACKET,
        "mutation_authority": False,
        "lifecycle_authority": False,
    }, ensure_ascii=False, sort_keys=True), flush=True)
    print("DONE local-execution-adapter", flush=True)
    return EXIT_NO_PACKET


def main(argv=None) -> int:
    return run_local_execution_adapter(argv)


if __name__ == "__main__":
    raise SystemExit(main())
