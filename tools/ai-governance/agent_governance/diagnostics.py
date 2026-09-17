from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, TextIO
import sys


VALID_SEVERITIES = {"ERROR", "WARNING", "INFO"}
VALID_EVENTS = {"START", "PHASE", "PROGRESS", "DONE", "FAIL"}


@dataclass(frozen=True)
class Diagnostic:
    code: str
    severity: str
    message: str
    path: str = ""
    line: int | None = None

    def __post_init__(self) -> None:
        if self.severity not in VALID_SEVERITIES:
            raise ValueError(f"invalid diagnostic severity: {self.severity}")
        if not self.code or not self.code[0].isalpha():
            raise ValueError(f"invalid diagnostic code: {self.code!r}")

    def render(self) -> str:
        location = self.path
        if self.line is not None:
            location = f"{location}:{self.line}" if location else f"line {self.line}"
        prefix = f"[{self.severity}] {self.code}"
        return f"{prefix} {location}: {self.message}" if location else f"{prefix}: {self.message}"


class Reporter:
    """Deterministic diagnostics with opt-in observable execution events.

    begin, phase, progress and finish are explicit. Callers must report real
    semantic progress; synthetic heartbeats may not hide a stalled phase.
    Existing emit output and exit semantics remain unchanged unless callers
    opt into the event stream.
    """

    def __init__(self) -> None:
        self._items: list[Diagnostic] = []
        self._event_stream: TextIO | None = None
        self._started = False
        self._finished = False

    @property
    def items(self) -> tuple[Diagnostic, ...]:
        return tuple(self._items)

    @property
    def error_count(self) -> int:
        return sum(item.severity == "ERROR" for item in self._items)

    @property
    def warning_count(self) -> int:
        return sum(item.severity == "WARNING" for item in self._items)

    def add(
        self,
        code: str,
        severity: str,
        message: str,
        path: str | Path = "",
        line: int | None = None,
    ) -> None:
        self._items.append(
            Diagnostic(
                code,
                severity,
                message,
                str(path).replace("\\", "/") if path else "",
                line,
            )
        )

    def error(self, code: str, message: str, path: str | Path = "", line: int | None = None) -> None:
        self.add(code, "ERROR", message, path, line)

    def warning(self, code: str, message: str, path: str | Path = "", line: int | None = None) -> None:
        self.add(code, "WARNING", message, path, line)

    def info(self, code: str, message: str, path: str | Path = "", line: int | None = None) -> None:
        self.add(code, "INFO", message, path, line)

    def extend(self, diagnostics: Iterable[Diagnostic]) -> None:
        self._items.extend(diagnostics)

    def _event(self, event: str, message: str, stream: TextIO | None = None) -> None:
        if event not in VALID_EVENTS:
            raise ValueError(f"invalid reporter event: {event!r}")
        output = stream or self._event_stream or sys.stdout
        print(f"event: {event} message={message}", file=output, flush=True)

    def begin(self, message: str = "diagnostics started", stream: TextIO | None = None) -> None:
        if self._started:
            raise RuntimeError("reporter already started")
        if self._finished:
            raise RuntimeError("reporter already finished")
        self._event_stream = stream or sys.stdout
        self._started = True
        self._event("START", message)

    def phase(self, message: str) -> None:
        if not self._started or self._finished:
            raise RuntimeError("phase requires an active reporter")
        if not message.strip():
            raise ValueError("phase message is required")
        self._event("PHASE", message)

    def progress(self, message: str) -> None:
        if not self._started or self._finished:
            raise RuntimeError("progress requires an active reporter")
        if not message.strip():
            raise ValueError("progress message is required")
        self._event("PROGRESS", message)

    def emit(self, stream: TextIO | None = None, *, observable: bool = False) -> None:
        output = stream or self._event_stream or sys.stdout
        if observable and not self._started:
            self.begin(stream=output)
        ordered = sorted(
            self._items,
            key=lambda item: (
                item.code,
                item.severity,
                item.path,
                -1 if item.line is None else item.line,
                item.message,
            ),
        )
        for item in ordered:
            print(item.render(), file=output, flush=True)
        print(
            f"summary: errors={self.error_count} warnings={self.warning_count} diagnostics={len(self._items)}",
            file=output,
        )
        if observable:
            self._finished = True
            self._event("FAIL" if self.error_count else "DONE",
                        "diagnostics completed", output)

    def finish(self, stream: TextIO | None = None) -> None:
        """Finish an explicitly observable run without changing diagnostics."""
        if not self._started:
            self.begin(stream=stream)
        self.emit(stream, observable=True)

    def exit_code(self, *, warnings_as_errors: bool = False) -> int:
        return 1 if self.error_count or (warnings_as_errors and self.warning_count) else 0
