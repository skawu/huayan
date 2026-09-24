#!/usr/bin/env python3
"""Accepted Local Execution Adapter facade with generic Executor Host entry.

The historical packet adapter implementation is retained byte-for-byte in
``_local_execution_adapter_impl``.  ``--executor-host`` is the only new route:
it enters the accepted generic Host launcher.  All ordinary packet/legacy calls
continue through the existing implementation unchanged.
"""
from __future__ import annotations

import sys
from typing import Sequence

import _local_execution_adapter_impl as _impl

_original_run_local_execution_adapter = _impl.run_local_execution_adapter


def run_local_execution_adapter(argv=None, *, repo=None) -> int:
    args = list(sys.argv[1:] if argv is None else argv)
    if "--executor-host" not in args:
        return int(_original_run_local_execution_adapter(args, repo=repo))

    # The accepted bootstrap owns identity/projection trust.  The adapter only
    # selects the new bounded Host entry and removes its route token.  Enter via
    # launcher.main so fail-closed Host errors remain stable machine output/rc
    # instead of escaping as an uncaught RuntimeError through the bootstrap ABI.
    forward = [arg for arg in args if arg != "--executor-host"]
    if repo is not None and "--repo" not in forward:
        forward = ["--repo", str(repo), *forward]
    from executor_host_launcher import main as run_host_main
    return int(run_host_main(forward))


def main(argv: Sequence[str] | None = None) -> int:
    return run_local_execution_adapter(sys.argv[1:] if argv is None else argv)


# Preserve the complete historical public/test surface by making the retained
# implementation module the imported object, with only its entry functions
# replaced.  Existing monkeypatches therefore still affect the implementation's
# own globals rather than a shallow copied facade namespace.
_impl.run_local_execution_adapter = run_local_execution_adapter
_impl.main = main
sys.modules[__name__] = _impl

if __name__ == "__main__":
    raise SystemExit(main())
