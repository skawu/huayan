#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Q17 observable validation runner (AI Development System infrastructure).

Streams a child process with visible progress and heartbeat so that no
legitimate long-running validation is silent for more than 30 seconds:

* ``[VALIDATION i/N] START <check-id>`` before each check;
* child stdout/stderr streamed line-by-line (never buffered until exit);
* ``[VALIDATION i/N] PASS|FAIL|BLOCK <check-id> elapsed=<s>`` after each check;
* when the child is silent, a heartbeat at most every *heartbeat_seconds*
  (default 30, must be <= 30): ``HEARTBEAT check=.. elapsed=..s process=running``;
* heartbeat is liveness only -- never a PASS and never Authority;
* no ETA is ever invented;
* a hard timeout exists only when a check explicitly defines one (``timeout``
  parameter); there is no universal kill timeout.

The wrapper executes existing commands unchanged; underlying tests are not
rewritten for progress.

CLI::

    python validation_runner.py --plan plan.json        # [{"id","cmd":[...]}]
    python validation_runner.py -- <cmd> [args...]      # single check
"""
from __future__ import annotations

import argparse
import json
import queue
import subprocess
import sys
import threading
import time
from pathlib import Path

DEFAULT_HEARTBEAT_SECONDS = 30
MAX_HEARTBEAT_SECONDS = 30
OUTCOMES = ("PASS", "FAIL", "BLOCK")


def _pump(stream, sink: "queue.Queue[str]") -> None:
    """Push child output lines into the sink queue (reader thread)."""
    try:
        for line in iter(stream.readline, ""):
            sink.put(line.rstrip("\r\n"))
    finally:
        try:
            stream.close()
        except OSError:
            pass
        sink.put(None)  # sentinel


def run_check(cmd: list[str], *, check_id: str, index: int = 1, total: int = 1,
              cwd: str | Path | None = None, env: dict | None = None,
              heartbeat_seconds: int = DEFAULT_HEARTBEAT_SECONDS,
              timeout: float | None = None, out=None) -> dict:
    """Run one check with streaming output + heartbeat; return its report."""
    if heartbeat_seconds > MAX_HEARTBEAT_SECONDS:
        raise ValueError(
            f"heartbeat_seconds must be <= {MAX_HEARTBEAT_SECONDS} "
            f"(got {heartbeat_seconds})")
    out = out if out is not None else sys.stdout
    started = time.monotonic()

    def emit(line: str) -> None:
        out.write(line + "\n")
        try:
            out.flush()
        except (OSError, ValueError):
            pass

    emit(f"[VALIDATION {index}/{total}] START {check_id}")

    proc = subprocess.Popen(
        cmd, cwd=str(cwd) if cwd else None, env=env,
        stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        encoding="utf-8", errors="replace", bufsize=1)
    sink: "queue.Queue[str]" = queue.Queue()
    reader = threading.Thread(target=_pump, args=(proc.stdout, sink), daemon=True)
    reader.start()

    last_signal = time.monotonic()
    heartbeats = 0
    timed_out = False
    while True:
        if timeout is not None and time.monotonic() - started > timeout:
            timed_out = True
            proc.kill()
        # S2-B5: heartbeat is measured from the last visible signal (child
        # output or process start), so the first heartbeat can only appear
        # after an actual silence interval, and the maximum silence between
        # visible signals is bounded by heartbeat_seconds (<= 30s).
        silence = time.monotonic() - last_signal
        if silence >= heartbeat_seconds:
            elapsed = time.monotonic() - started
            # liveness heartbeat (observability only -- never a PASS, never
            # Authority, never an ETA)
            emit(f"[VALIDATION {index}/{total}] HEARTBEAT check={check_id} "
                 f"elapsed={elapsed:.0f}s process=running silence={silence:.0f}s")
            heartbeats += 1
            last_signal = time.monotonic()
            if timed_out:
                break
            continue
        try:
            line = sink.get(timeout=max(0.05, heartbeat_seconds - silence))
        except queue.Empty:
            continue

        if line is None:
            break
        emit(line)
        last_signal = time.monotonic()

    proc.wait()
    elapsed = time.monotonic() - started

    if timed_out:
        outcome = "BLOCK"
        reason = f"hard timeout after {timeout:.0f}s (check-defined only)"
    elif proc.returncode == 0:
        outcome, reason = "PASS", ""
    else:
        outcome, reason = "FAIL", f"exit code {proc.returncode}"

    emit(f"[VALIDATION {index}/{total}] {outcome} {check_id} "
         f"elapsed={elapsed:.0f}s"
         + (f" ({reason})" if reason else ""))
    return {"check_id": check_id, "cmd": cmd, "outcome": outcome,
            "elapsed": elapsed, "returncode": proc.returncode,
            "timed_out": timed_out, "reason": reason,
            "heartbeats": heartbeats}


def run_plan(checks: list[dict], *, cwd: str | Path | None = None,
             heartbeat_seconds: int = DEFAULT_HEARTBEAT_SECONDS,
             out=None) -> list[dict]:
    """Run an ordered check plan; every check is numbered ``i/N``."""
    total = len(checks)
    reports = []
    for i, check in enumerate(checks, 1):
        cmd = list(check["cmd"])
        check_id = str(check.get("id") or cmd[0])
        timeout = check.get("timeout")  # only when the check defines one
        reports.append(run_check(
            cmd, check_id=check_id, index=i, total=total, cwd=cwd,
            heartbeat_seconds=heartbeat_seconds, timeout=timeout, out=out))
    return reports


def summarize(reports: list[dict]) -> tuple[bool, str]:
    failed = [r for r in reports if r["outcome"] != "PASS"]
    if not failed:
        return True, f"all {len(reports)} checks PASS"
    return False, "FAILED: " + ", ".join(
        f"{r['check_id']}({r['outcome']})" for r in failed)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--plan", help="JSON file: [{\"id\",\"cmd\",\"timeout\"}]")
    parser.add_argument("--heartbeat", type=int,
                        default=DEFAULT_HEARTBEAT_SECONDS,
                        help=f"max silence seconds (<= {MAX_HEARTBEAT_SECONDS})")
    parser.add_argument("cmd", nargs="*", help="single check after `--`")
    args = parser.parse_args(argv)

    if args.plan:
        plan = json.loads(Path(args.plan).read_text(encoding="utf-8"))
        reports = run_plan(plan, heartbeat_seconds=args.heartbeat)
    elif args.cmd:
        reports = [run_check(args.cmd, check_id=args.cmd[0],
                             heartbeat_seconds=args.heartbeat)]
    else:
        parser.error("either --plan or a command after `--` is required")

    ok, summary = summarize(reports)
    print(f"[VALIDATION] {summary}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
