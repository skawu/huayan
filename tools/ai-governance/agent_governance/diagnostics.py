from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Iterable, TextIO
import sys


VALID_SEVERITIES = {"ERROR", "WARNING", "INFO"}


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
    def __init__(self) -> None:
        self._items: list[Diagnostic] = []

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

    def emit(self, stream: TextIO | None = None) -> None:
        output = stream or sys.stdout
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
            print(item.render(), file=output)
        print(
            f"summary: errors={self.error_count} warnings={self.warning_count} diagnostics={len(self._items)}",
            file=output,
        )

    def exit_code(self, *, warnings_as_errors: bool = False) -> int:
        return 1 if self.error_count or (warnings_as_errors and self.warning_count) else 0
