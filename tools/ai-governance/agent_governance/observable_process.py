#!/usr/bin/env python3
"""ONE observable long-running subprocess primitive (V3-RUNTIME #2692).

Current production semantics combine #2692 with the Human Owner 2026-09-15
progress contract absorbed by #2688:

* **START** — emitted immediately, carrying step id, command summary, cwd, wall clock.
* **live stream** — child stdout/stderr are forwarded live (never buffered until
  exit) and flushed, so a long silent-looking run stays observable.
* **HEARTBEAT/LIVENESS** — while a legitimate long-running build/test/validation
  child is silent, a liveness line is emitted every ``heartbeat_interval``
  seconds carrying step id, elapsed, process-alive state and
  ``last_child_output_age``.  It never claims business progress or PASS.
* **END** — emitted on exit with rc, duration and PASS/FAIL/TIMEOUT classification.
* **progress contract** — the default heartbeat is below 3 seconds.  A non-zero
  heartbeat interval at or above 3 seconds is rejected fail-closed.  This
  primitive is for legitimate long-running local build/test/check work; it MUST
  NOT be used to mask a stalled resolver/self-discovery/Claim/Owner-transition
  control-plane stage with synthetic liveness.
* **timeout semantics** — for a child using this long-running primitive, liveness
  heartbeat keeps the execution observable but does not stop or pass the child;
  the explicit wall-time ``timeout`` remains the execution timeout classifier.
* **evidence preservation** — child output is streamed while a bounded tail is
  retained for Result/Validation evidence (no loss of the failure tail).
* **Python child unbuffered** — when the child is detected as a Python
  interpreter, ``PYTHONUNBUFFERED=1`` is injected into the child environment
  only (bounded, cross-platform, caller env untouched, non-Python commands
  unaffected), so real build/test/check output does not sit in stdio buffers.
* **serialized sink** — every write to the shared output sink (child bytes +
  START/HEARTBEAT/END control lines) is serialized, so control lines and child
  output can never interleave mid-line.

Cross-platform, ``shell=False``, UTF-8 safe (``errors="replace"``), no new
runtime dependency: this module deliberately shares nothing with transport
helpers and is the single process primitive consumed by ``validation_runner``.
"""
from __future__ import annotations

import datetime
import math
import os
import subprocess
import sys
import threading
import time
from dataclasses import dataclass
from typing import IO, Sequence

#: Current Human Owner runtime contract requires observable output/heartbeat <3s.
#: 2s leaves scheduling margin while avoiding noisy sub-second liveness output.
DEFAULT_HEARTBEAT_SECONDS = 2.0
MAX_HEARTBEAT_SECONDS = 3.0
#: Bounded evidence tail retained per stream (bytes).
DEFAULT_TAIL_LIMIT = 8192
_POLL_SLICE_SECONDS = 0.05
_READ_CHUNK = 4096

CLASSIFICATION_PASS = "PASS"
CLASSIFICATION_FAIL = "FAIL"
CLASSIFICATION_TIMEOUT = "TIMEOUT"
#: A control-plane child killed *during execution* because real child output
#: stopped advancing past the caller's no-progress budget.  Distinct from
#: TIMEOUT: the wall-time budget was not necessarily exhausted.
CLASSIFICATION_STALLED = "STALLED"
#: A control-plane child killed *during execution* because it produced no first
#: real output inside the caller's bounded provider-response budget (#2770
#: packet-006).  Distinct from STALLED, which measures silence *after* real child
#: output began, and from TIMEOUT, which is wall-time exhaustion.  Liveness
#: heartbeats never satisfy this phase, so a silent child cannot be kept alive by
#: synthetic output.
CLASSIFICATION_FIRST_OUTPUT_TIMEOUT = "FIRST_OUTPUT_TIMEOUT"

#: Interpreter basenames that are treated as Python children.
_PYTHON_BASENAMES = frozenset(
    {"python", "python3", "python.exe", "python3.exe", "py", "py.exe"})
#: Environment variable used to request unbuffered Python child stdio.
PYTHON_UNBUFFERED_ENV = "PYTHONUNBUFFERED"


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
    unbuffered_injected: bool = False
    #: True when the child was killed during execution for exceeding the
    #: caller's no-progress budget (see ``no_progress_limit``).
    stalled: bool = False
    #: Observed real-child-output age at the moment of the stall kill.
    stall_seconds: float = 0.0
    #: True when the child was killed during execution for producing no first
    #: real output inside ``first_output_limit`` (see that parameter).
    first_output_timed_out: bool = False
    #: Observed wait with no first real output at the moment of that kill.
    first_output_seconds: float = 0.0


def _utcnow_iso() -> str:
    return datetime.datetime.now(datetime.timezone.utc).isoformat()


def _bounded_append(buffer: bytearray, chunk: bytes, limit: int) -> None:
    buffer.extend(chunk)
    if len(buffer) > limit:
        del buffer[: len(buffer) - limit]


def is_python_interpreter(executable: str | os.PathLike[str]) -> bool:
    """True only for Python interpreter executables."""
    text = os.fspath(executable)
    if not text:
        return False
    if os.path.basename(text).lower() in _PYTHON_BASENAMES:
        return True
    try:
        return (os.path.normcase(os.path.abspath(text))
                == os.path.normcase(os.path.abspath(sys.executable)))
    except (OSError, ValueError):  # pragma: no cover - exotic argv[0]
        return False


def child_environment(cmd: Sequence[str], env: dict | None) -> tuple[dict | None, bool]:
    """Return ``(env_for_child, unbuffered_injected)`` for one command.

    Non-Python commands keep the caller's ``env`` object unchanged (``None``
    means "inherit"), so their semantics are untouched.  For Python children a
    private copy is used and ``PYTHONUNBUFFERED=1`` is set unless the caller
    already requested unbuffered behaviour.
    """
    if not cmd or not is_python_interpreter(cmd[0]):
        return env, False
    base = dict(os.environ if env is None else env)
    current = base.get(PYTHON_UNBUFFERED_ENV)
    if current not in (None, "", "0"):
        return base, False
    base[PYTHON_UNBUFFERED_ENV] = "1"
    return base, True


class _LineWriter:
    """Serialized writer: child bytes and control lines never interleave."""

    def __init__(self, stream: IO[str]) -> None:
        self._stream = stream
        self._at_line_start = True
        self._lock = threading.Lock()

    def write_child(self, text: str) -> None:
        if not text:
            return
        with self._lock:
            self._stream.write(text)
            self._at_line_start = text.endswith("\n")
            self._flush_locked()

    def write_line(self, line: str) -> None:
        with self._lock:
            prefix = "" if self._at_line_start else "\n"
            self._stream.write(prefix + line + "\n")
            self._at_line_start = True
            self._flush_locked()

    def _flush_locked(self) -> None:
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
    no_progress_limit: float | None = None,
    first_output_limit: float | None = None,
) -> ObservableResult:
    """Run one legitimate long-running child observably.

    ``timeout`` remains the wall-time execution timeout.  ``heartbeat_interval``
    may be zero only when a caller deliberately disables heartbeat for a short
    or continuously-outputting child; any non-zero interval must be finite and
    below 3s.

    ``no_progress_limit`` is a **runtime stop predicate** owned by this
    primitive: when the age of real child output (not synthetic heartbeat text)
    reaches the limit, the child is killed *during execution* and the result is
    classified as a stall.  It is deliberately evaluated in the supervision
    loop rather than after the child exits, so synthetic heartbeats can never
    keep a silent child alive past its real-progress budget.  ``None`` disables
    it (the historical behaviour, used by non-control-plane callers).

    ``first_output_limit`` is an **opt-in** bounded provider-response wait
    (#2770 packet-006).  Atomic/end-buffered callers (for example ``gh ... --json``
    reads) legitimately produce no stdout until the provider response completes,
    so measuring them with the post-output budget alone misclassifies cold
    latency as a semantic stall.  When supplied, the supervision loop runs in two
    phases: before the first real child byte it applies only this bounded budget
    (heartbeats stay liveness-only and are never treated as progress, and the
    kill is classified ``FIRST_OUTPUT_TIMEOUT``); once any real child output is
    observed the strict ``no_progress_limit`` applies exactly as before.  Callers
    that omit it keep the historical single-phase behaviour.
    """
    cmd = [str(part) for part in argv]
    if not cmd:
        raise ValueError("argv must be a non-empty sequence")
    heartbeat_interval = float(heartbeat_interval or 0.0)
    if not math.isfinite(heartbeat_interval):
        raise ValueError("heartbeat_interval must be finite")
    if heartbeat_interval < 0:
        raise ValueError("heartbeat_interval must be >= 0")
    if heartbeat_interval >= MAX_HEARTBEAT_SECONDS:
        raise ValueError("heartbeat_interval must be < 3 seconds")
    first_limit = (float(first_output_limit)
                   if first_output_limit is not None else None)
    if first_limit is not None and (not math.isfinite(first_limit)
                                    or first_limit <= 0):
        raise ValueError(
            "first_output_limit must be finite and > 0 when provided")
    hard_limit = float(timeout) if timeout else None
    writer = _LineWriter(stream if stream is not None else sys.stdout)
    child_env, unbuffered_injected = child_environment(cmd, env)

    started = time.monotonic()
    writer.write_line(
        "START step=%s cmd=%s cwd=%s at=%s"
        % (step_id, command_summary or " ".join(cmd), cwd or os.getcwd(), _utcnow_iso())
    )

    stdout_tail, stderr_tail = bytearray(), bytearray()
    stdout_all, stderr_all = bytearray(), bytearray()
    last_child_output = [started]
    first_output_seen = [False]
    lock = threading.Lock()

    proc = subprocess.Popen(
        cmd,
        cwd=cwd,
        env=child_env,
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
                first_output_seen[0] = True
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
    stalled = False
    stall_age = 0.0
    first_output_timed_out = False
    first_output_age = 0.0
    progress_limit = (float(no_progress_limit)
                      if no_progress_limit is not None else None)
    if progress_limit is not None and progress_limit <= 0:
        raise ValueError("no_progress_limit must be > 0 when provided")
    while True:
        rc = proc.poll()
        if rc is not None:
            break
        now = time.monotonic()
        if hard_limit is not None and (now - started) >= hard_limit:
            timed_out = True
            proc.kill()
            break
        # Runtime stop predicates: real child output age, never heartbeat text.
        with lock:
            age = now - last_child_output[0]
            saw_output = first_output_seen[0]
        if not saw_output:
            # Pre-first-output phase (#2770 packet-006): a healthy atomic
            # provider response may stay silent while the provider completes, so
            # this phase is bounded by the caller's explicit first-output budget
            # instead of the post-output stall budget.  Heartbeats emitted here
            # remain liveness-only and never satisfy this phase.
            if first_limit is not None:
                if age >= first_limit:
                    first_output_timed_out = True
                    first_output_age = age
                    proc.kill()
                    break
            elif progress_limit is not None and age >= progress_limit:
                stalled = True
                stall_age = age
                proc.kill()
                break
        elif progress_limit is not None and age >= progress_limit:
            # Post-output phase: the strict no-progress budget applies unchanged.
            stalled = True
            stall_age = age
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
    if stalled:
        classification = CLASSIFICATION_STALLED
    elif first_output_timed_out:
        classification = CLASSIFICATION_FIRST_OUTPUT_TIMEOUT
    elif timed_out:
        classification = CLASSIFICATION_TIMEOUT
    else:
        classification = CLASSIFICATION_PASS if rc == 0 else CLASSIFICATION_FAIL
    writer.write_line(
        "END step=%s rc=%s duration=%.1fs classification=%s stalled=%s"
        % (step_id, rc, elapsed, classification, stalled)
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
        unbuffered_injected=unbuffered_injected,
        stalled=stalled,
        stall_seconds=stall_age,
        first_output_timed_out=first_output_timed_out,
        first_output_seconds=first_output_age,
    )


__all__ = [
    "CLASSIFICATION_FAIL",
    "CLASSIFICATION_FIRST_OUTPUT_TIMEOUT",
    "CLASSIFICATION_PASS",
    "CLASSIFICATION_STALLED",
    "CLASSIFICATION_TIMEOUT",
    "DEFAULT_HEARTBEAT_SECONDS",
    "MAX_HEARTBEAT_SECONDS",
    "DEFAULT_TAIL_LIMIT",
    "PYTHON_UNBUFFERED_ENV",
    "ObservableResult",
    "child_environment",
    "is_python_interpreter",
    "run_observable",
]
