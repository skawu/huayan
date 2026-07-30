"""Stage state tracking for a pipeline run.

Each pipeline stage has a stable name, lifecycle status, timings, an
optional error category and artifact references. Stages are serialised into
the JSON report so CI and humans can see exactly where a run stopped.
"""

from __future__ import annotations

from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Optional

STATUS_PENDING = "pending"
STATUS_RUNNING = "running"
STATUS_SUCCESS = "success"
STATUS_FAILED = "failed"
STATUS_SKIPPED = "skipped"

_FORMAT = "%Y-%m-%dT%H:%M:%S.%fZ"


def _now() -> str:
    # ``%f`` (microseconds) is only supported by ``datetime.strftime``, not by
    # ``time.strftime`` (which raises ValueError). Use UTC to stay host-independent.
    return datetime.now(timezone.utc).strftime(_FORMAT)


def _elapsed(started: Optional[str], ended: Optional[str]) -> int:
    if not started or not ended:
        return 0
    try:
        s = datetime.strptime(started, _FORMAT)
        e = datetime.strptime(ended, _FORMAT)
        return int((e - s).total_seconds() * 1000)
    except Exception:
        return 0


@dataclass
class Stage:
    name: str
    status: str = STATUS_PENDING
    started_at: Optional[str] = None
    ended_at: Optional[str] = None
    duration_ms: int = 0
    error: Optional[dict] = None
    log: Optional[str] = None
    artifacts: list[str] = field(default_factory=list)

    def begin(self) -> None:
        self.status = STATUS_RUNNING
        self.started_at = _now()

    def succeed(self, log: Optional[str] = None, artifacts: Optional[list[str]] = None) -> None:
        self.status = STATUS_SUCCESS
        self.ended_at = _now()
        self.duration_ms = _elapsed(self.started_at, self.ended_at)
        if log:
            self.log = log
        if artifacts:
            self.artifacts.extend(artifacts)

    def fail(self, error: Optional[dict] = None, log: Optional[str] = None) -> None:
        self.status = STATUS_FAILED
        self.ended_at = _now()
        self.duration_ms = _elapsed(self.started_at, self.ended_at)
        self.error = error
        if log:
            self.log = log

    def skip(self, reason: Optional[str] = None) -> None:
        self.status = STATUS_SKIPPED
        self.ended_at = _now()
        if reason:
            self.log = reason

    def to_dict(self) -> dict:
        return {
            "name": self.name,
            "status": self.status,
            "startedAt": self.started_at,
            "endedAt": self.ended_at,
            "durationMs": self.duration_ms,
            "error": self.error,
            "log": self.log,
            "artifacts": list(self.artifacts),
        }
