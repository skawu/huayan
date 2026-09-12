#!/usr/bin/env python3
"""ONE observable long-running subprocess primitive (V3-RUNTIME #2692).

Frozen semantics (see Issue #2692 §3/§5):

* **START** — emitted immediately, carrying step id, command summary, cwd, wall clock.
* **live stream** — child stdout/stderr are forwarded live (never buffered until
  exit) and flushed, so a long silent-looking run stays observable.
* **HEARTBEAT/LIVENESS** — while the child is silent, a liveness line is emitted
  every ``heartbeat_interval`` seconds carrying step id, elapsed, process-alive
  state and ``last_child_output_age``.  It never claims business progress.
* **END** — emitted on exit with rc, duration and PASS/FAIL/TIMEOUT classification.
* **silence semantics** — silence is NEVER a hang/failure/auto-skip signal; only
  the explicit wall-time ``timeout`` may classify TIMEOUT (no heartbeat-driven
  infinite run either).
* **evidence preservation** — child output is streamed while a bounded tail is
  retained for Result/Validation evidence (no loss of the failure tail).

Cross-platform, ``shell=False``, UTF-8 safe (``errors="replace"``), no new
runtime dependency: this module deliberately shares nothing with the transport
helpers and is the single process primitive consumed by ``validation_runner``.
"""
from __future__ import annotations

import datetime
import os
import subprocess
import sys
import threading
import time
from dataclasses import dataclass
from typing import IO, Sequence

#: Frozen default heartbeat period (Issue #2692 §3.3: every 15 seconds).
DEFAULT_HEARTBEAT_SECONDS = 15.0
#: Bounded evidence tail retained per stream (bytes).
DEFAULT_TAIL_LIMIT = 8192
_POLL_SLICE_SECONDS = 0.05
_READ_CHUNK = 4096

CLASSIFICATION_PASS = "PASS"
CLASSIFICATION_FAIL = "FAIL"
CLASSIFICATION_TIMEOUT = "TIMEOUT"


@dataclass
class ObservableResult:
    """Outcome of one observable child execution."""

    rc: int
    classification: str
    stdout: str
    stderr: str
    output_tail: str
    elapsed: float
    timed_out: bool
    heartbeat_count: int


def _utcnow_iso() -> str:
    return datetime.datetime.now(datetime.timezone.utc).isoformat()


def _bounded_append(buffer: bytearray, chunk: bytes, limit: int) -> None:
    buffer.extend(chunk)
    if len(buffer) > limit:
        del buffer[: len(buffer) - limit]


class _LineWriter:
    """Stream writer that keeps heartbeat lines from gluing onto child output."""

    def __init__(self, stream: IO[str]) -> None:
        self._stream = stream
        self._at_line_start = True

    def write_child(self, text: str) -> None:
        if not text:
            return
        self._stream.write(text)
        self._at_line_start = text.endswith("\n")
        self.flush()

    def write_line(self, line: str) -> None:
        prefix = "" if self._at_line_start else "\n"
        self._stream.write(prefix + line + "\n")
        self._at_line_start = True
        self.flush()

    def flush(self) -> None:
        try:
            self._stream.flush()
        except Exception:  # pragma: no cover - stream without flush support
            pass


def run_observable(
    argv: Sequence[str],
    *,
    step_id: str,
    cwd: str | os.PathLike[str] | None = None,
    timeout: float | None = None,
    heartbeat_interval: float = DEFAULT_HEARTBEAT_SECONDS,
    stream: IO[str] | None = None,
    env: dict | None = None,
    tail_limit: int = DEFAULT_TAIL_LIMIT,
    command_summary: str | None = None,
) -> ObservableResult:
    """Run one child process observably and return its bounded outcome.

    ``timeout`` is the ONLY mechanism that may stop a child; ``None`` means the
    child runs to completion while still emitting liveness heartbeats.
    """
    cmd = [str(part) for part in argv]
    if not cmd:
        raise ValueError("argv must be a non-empty sequence")
    heartbeat_interval = float(heartbeat_interval or 0.0)
    hard_limit = float(timeout) if timeout else None
    writer = _LineWriter(stream if stream is not None else sys.stdout)

    started = time.monotonic()
    writer.write_line(
        "START step=%s cmd=%s cwd=%s at=%s"
        % (step_id, command_summary or " ".join(cmd), cwd or os.getcwd(), _utcnow_iso())
    )

    stdout_tail, stderr_tail = bytearray(), bytearray()
    stdout_all, stderr_all = bytearray(), bytearray()
    last_child_output = [started]
    lock = threading.Lock()

    proc = subprocess.Popen(
        cmd,
        cwd=cwd,
        env=env,
        stdin=subprocess.DEVNULL,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        shell=False,
    )

    def _pump(pipe: IO[bytes], tail: bytearray, whole: bytearray) -> None:
        fd = pipe.fileno()
        while True:
            try:
                chunk = os.read(fd, _READ_CHUNK)
            except OSError:  # pragma: no cover - closed pipe
                break
            if not chunk:
                break
            with lock:
                last_child_output[0] = time.monotonic()
                _bounded_append(tail, chunk, tail_limit)
                whole.extend(chunk)
            writer.write_child(chunk.decode("utf-8", "replace"))

    readers = [
        threading.Thread(target=_pump, args=(proc.stdout, stdout_tail, stdout_all), daemon=True),
        threading.Thread(target=_pump, args=(proc.stderr, stderr_tail, stderr_all), daemon=True),
    ]
    for reader in readers:
        reader.start()

    heartbeats = 0
    next_heartbeat = started + heartbeat_interval if heartbeat_interval > 0 else None
    timed_out = False
    while True:
        rc = proc.poll()
        if rc is not None:
            break
        now = time.monotonic()
        if hard_limit is not None and (now - started) >= hard_limit:
            timed_out = True
            proc.kill()
            break
        if next_heartbeat is not None and now >= next_heartbeat:
            heartbeats += 1
            with lock:
                age = now - last_child_output[0]
            writer.write_line(
                "HEARTBEAT/LIVENESS step=%s elapsed=%.1fs alive=%s last_child_output_age=%.1fs"
                % (step_id, now - started, proc.poll() is None, age)
            )
            next_heartbeat = now + heartbeat_interval
        time.sleep(_POLL_SLICE_SECONDS)

    try:
        rc = proc.wait()
    except Exception:  # pragma: no cover - wait after kill
        rc = proc.returncode if proc.returncode is not None else 1
    for reader in readers:
        reader.join(timeout=5)
    for pipe in (proc.stdout, proc.stderr):
        try:
            pipe.close()
        except Exception:  # pragma: no cover
            pass

    elapsed = time.monotonic() - started
    if timed_out:
        classification = CLASSIFICATION_TIMEOUT
    else:
        classification = CLASSIFICATION_PASS if rc == 0 else CLASSIFICATION_FAIL
    writer.write_line(
        "END step=%s rc=%s duration=%.1fs classification=%s"
        % (step_id, rc, elapsed, classification)
    )

    stdout_text = stdout_all.decode("utf-8", "replace")
    stderr_text = stderr_all.decode("utf-8", "replace")
    tail_text = (stdout_tail + (b"\n" if stdout_tail and stderr_tail else b"") + stderr_tail)
    return ObservableResult(
        rc=int(rc),
        classification=classification,
        stdout=stdout_text,
        stderr=stderr_text,
        output_tail=tail_text.decode("utf-8", "replace"),
        elapsed=elapsed,
        timed_out=timed_out,
        heartbeat_count=heartbeats,
    )


__all__ = [
    "CLASSIFICATION_FAIL",
    "CLASSIFICATION_PASS",
    "CLASSIFICATION_TIMEOUT",
    "DEFAULT_HEARTBEAT_SECONDS",
    "DEFAULT_TAIL_LIMIT",
    "ObservableResult",
    "run_observable",
]
