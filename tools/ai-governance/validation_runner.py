#!/usr/bin/env python3
"""Q17 — deterministic focused validation runner (RB-03).

Runs a validation plan (JSON: ``{"checks": [{"id", "cmd", "cwd"?}]}``) where
each ``cmd`` is an argv LIST (no shell), and reports per-check pass/fail with
exact exit codes.  Plans are injected; nothing is discovered implicitly.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path
from typing import Any, Callable

Runner = Callable[[list[str], str], tuple[int, str, str]]


def _default_runner(cmd: list[str], cwd: str) -> tuple[int, str, str]:
    try:
        proc = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True,
                              encoding="utf-8", errors="replace", timeout=1800)
        return proc.returncode, proc.stdout, proc.stderr
    except (OSError, subprocess.TimeoutExpired) as exc:
        return 1, "", str(exc)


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
             runner: Runner | None = None) -> dict[str, Any]:
    """Execute every check; returns {"ok", "checks":[{id,ok,rc}], "summary"}."""
    runner = runner or _default_runner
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
        rc, out, err = runner([str(c) for c in check["cmd"]], cwd)
        passed = rc == 0
        ok = ok and passed
        results.append({"id": check["id"], "ok": passed, "rc": rc,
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
    p.add_argument("--heartbeat", type=int, default=0,
                   help="seconds between heartbeat lines (observability)")
    args = p.parse_args(argv)
    plan = load_plan(args.plan)
    report = run_plan(plan, args.workspace)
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
