#!/usr/bin/env python3
"""Q17 — deterministic focused validation runner (RB-03).

Runs a validation plan (JSON: ``{"checks": [{"id", "cmd", "cwd"?}]}``) where
each ``cmd`` is an argv LIST (no shell), and reports per-check pass/fail with
exact exit codes.  Plans are injected; nothing is discovered implicitly.

#2692 provides the ONE observable long-running process primitive.  The current
Human Owner runtime contract absorbed by #2688 tightens its production use:
legitimate long build/test/check steps must remain observable at <3s intervals.
The frozen default is therefore 2s.  ``--heartbeat`` may override it only with
a positive finite value below 3s; heartbeat is liveness only and never business
PASS.  An injected ``runner`` keeps the historical two-argument contract
untouched.
"""
from __future__ import annotations

import json
import math
import sys
from pathlib import Path
from typing import Any, Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.observable_process import (  # noqa: E402
    DEFAULT_HEARTBEAT_SECONDS,
    MAX_HEARTBEAT_SECONDS,
    run_observable,
)

Runner = Callable[[list[str], str], tuple[int, str, str]]

#: Explicit wall-time limit for a single validation check (unchanged from V0.x).
CHECK_TIMEOUT_SECONDS = 1800


def _default_runner(cmd: list[str], cwd: str, *,
                    heartbeat_interval: float = DEFAULT_HEARTBEAT_SECONDS,
                    stream=None) -> tuple[int, str, str]:
    """Execute one check through the single observable primitive."""
    step_id = Path(str(cmd[0])).name or "check"
    try:
        result = run_observable(
            cmd, step_id=step_id, cwd=cwd, timeout=CHECK_TIMEOUT_SECONDS,
            heartbeat_interval=heartbeat_interval, stream=stream,
        )
    except (OSError, ValueError) as exc:
        return 1, "", str(exc)
    if result.timed_out:
        detail = "TIMEOUT after %.1fs (explicit wall-time limit)\n%s" % (
            result.elapsed, result.output_tail)
        return 1, result.stdout, (result.stderr + "\n" if result.stderr else "") + detail
    return result.rc, result.stdout, result.stderr


def load_plan(plan_path: str | Path) -> dict[str, Any]:
    data = json.loads(Path(plan_path).read_text(encoding="utf-8"))
    checks = data.get("checks")
    if not isinstance(checks, list) or not checks:
        raise ValueError("plan.checks must be a non-empty list")
    for check in checks:
        if not isinstance(check.get("id"), str) or not check["id"].strip():
            raise ValueError("plan check id required")
        cmd = check.get("cmd")
        if not isinstance(cmd, list) or not cmd:
            raise ValueError(f"plan check {check['id']!r} cmd must be an argv list")
    return data


def run_plan(plan: dict[str, Any], workspace: str | Path,
             runner: Runner | None = None, *,
             heartbeat_interval: float = DEFAULT_HEARTBEAT_SECONDS,
             stream=None) -> dict[str, Any]:
    """Execute every check; returns {"ok", "checks":[{id,ok,rc}], "summary"}."""
    if runner is None:
        def runner(cmd: list[str], cwd: str) -> tuple[int, str, str]:  # noqa: F811
            return _default_runner(cmd, cwd, heartbeat_interval=heartbeat_interval,
                                   stream=stream)
    ws = str(workspace)
    for check in plan.get("checks", []):
        cmd = check.get("cmd")
        if not isinstance(cmd, list) or not cmd:
            raise ValueError(
                f"plan check {check.get('id')!r} cmd must be an argv list")
    results = []
    ok = True
    for check in plan.get("checks", []):
        cwd = str(Path(ws) / (check.get("cwd") or "."))
        argv = [str(c) for c in check["cmd"]]
        rc, out, err = runner(argv, cwd)
        passed = rc == 0
        ok = ok and passed
        # #2686: record the ACTUALLY EXECUTED argv as provenance, so evidence
        # consumers never have to reconstruct what was (or was not) run.
        results.append({"id": check["id"], "ok": passed, "rc": rc,
                        "command": argv,
                        "output_tail": (out or err)[-400:] if not passed else ""})
    return {"ok": ok,
            "checks": results,
            "summary": (f"{sum(1 for r in results if r['ok'])}/"
                        f"{len(results)} passed")}


def main(argv: list[str] | None = None) -> int:
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--plan", required=True)
    p.add_argument("--workspace", required=True)
    p.add_argument(
        "--heartbeat", type=float, default=0.0,
        help=("seconds between heartbeat lines; 0 uses the frozen default "
              f"{DEFAULT_HEARTBEAT_SECONDS:g}s; explicit value must be finite, >0 and <3s"),
    )
    args = p.parse_args(argv)
    if (not math.isfinite(args.heartbeat)
            or args.heartbeat < 0
            or args.heartbeat >= MAX_HEARTBEAT_SECONDS):
        p.error("--heartbeat must be 0 (default) or a finite positive value <3 seconds")
    plan = load_plan(args.plan)
    interval = float(args.heartbeat) if args.heartbeat > 0 else DEFAULT_HEARTBEAT_SECONDS
    report = run_plan(plan, args.workspace, heartbeat_interval=interval)
    print(json.dumps({k: v for k, v in report.items() if k != "checks"},
                     ensure_ascii=False))
    for check in report["checks"]:
        line = f"CHECK {check['id']} {'PASS' if check['ok'] else 'FAIL'} rc={check['rc']}"
        print(line)
        if not check["ok"] and check["output_tail"]:
            print(check["output_tail"])
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
