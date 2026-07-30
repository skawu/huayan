"""Subprocess execution with a swappable runner for testing.

The orchestrator never builds shell command strings. It always passes
argument arrays to :func:`run`. A :class:`SubprocessRunner` runs for real;
tests inject :class:`FakeRunner` to verify the exact command lines without
touching the host toolchain.

Windows Unicode output is decoded with ``cp65001`` / ``utf-8`` fallbacks so
that compilers emitting Chinese diagnostics do not crash the orchestrator.
"""

from __future__ import annotations

import shutil
import subprocess
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional, Sequence


@dataclass
class CommandResult:
    args: list[str]
    returncode: int
    stdout: str = ""
    stderr: str = ""
    duration_ms: int = 0
    cwd: Optional[str] = None

    @property
    def ok(self) -> bool:
        return self.returncode == 0

    def to_dict(self) -> dict:
        return {
            "command": " ".join(self.args),
            "returncode": self.returncode,
            "durationMs": self.duration_ms,
            "stdout": self.stdout[-4000:] if len(self.stdout) > 4000 else self.stdout,
            "stderr": self.stderr[-4000:] if len(self.stderr) > 4000 else self.stderr,
        }


class Runner:
    """Abstract command runner."""

    def run(
        self,
        args: Sequence[str],
        cwd: Optional[Path] = None,
        env: Optional[dict] = None,
        timeout: Optional[float] = None,
        capture: bool = True,
    ) -> CommandResult:
        raise NotImplementedError

    def find_program(self, name: str) -> Optional[str]:
        """Resolve a program path for tool discovery.

        The default implementation uses ``PATH`` (``shutil.which``). Test
        runners override this so discovery never depends on the host toolchain.
        """
        return shutil.which(name)


class SubprocessRunner(Runner):
    """Real subprocess runner using argument arrays (no shell)."""

    def run(
        self,
        args: Sequence[str],
        cwd: Optional[Path] = None,
        env: Optional[dict] = None,
        timeout: Optional[float] = None,
        capture: bool = True,
    ) -> CommandResult:
        if not args:
            raise ValueError("empty command")
        arg_list = [str(a) for a in args]
        start = time.perf_counter()
        proc = subprocess.run(
            arg_list,
            cwd=str(cwd) if cwd else None,
            env=env,
            stdout=subprocess.PIPE if capture else None,
            stderr=subprocess.PIPE if capture else None,
            timeout=timeout,
            text=True,
            encoding="utf-8",
            errors="replace",
        )
        duration_ms = int((time.perf_counter() - start) * 1000)
        return CommandResult(
            args=arg_list,
            returncode=proc.returncode,
            stdout=proc.stdout or "",
            stderr=proc.stderr or "",
            duration_ms=duration_ms,
            cwd=str(cwd) if cwd else None,
        )


class FakeRunner(Runner):
    """Deterministic runner for unit tests.

    Register canned responses keyed by the first token (program). The fake
    records every invocation so tests can assert on the exact command line.
    """

    def __init__(self) -> None:
        self.calls: list[list[str]] = []
        self.responses: dict[str, CommandResult] = {}
        self.default = CommandResult(args=[], returncode=0, stdout="")

    def respond(self, program: str, result: CommandResult) -> "FakeRunner":
        self.responses[program] = result
        return self

    def run(
        self,
        args: Sequence[str],
        cwd: Optional[Path] = None,
        env: Optional[dict] = None,
        timeout: Optional[float] = None,
        capture: bool = True,
    ) -> CommandResult:
        from pathlib import Path as _Path

        arg_list = [str(a) for a in args]
        self.calls.append(arg_list)
        program = arg_list[0] if arg_list else ""
        result = self.responses.get(program)
        if result is None and program:
            # Allow tests to register responses by program basename.
            result = self.responses.get(_Path(program).name, self.default)
        else:
            result = result or self.default
        return CommandResult(
            args=arg_list,
            returncode=result.returncode,
            stdout=result.stdout,
            stderr=result.stderr,
            duration_ms=result.duration_ms,
            cwd=str(cwd) if cwd else None,
        )

    def find_program(self, name: str) -> Optional[str]:
        """Return a synthesized path when the runner has a canned response.

        This lets ``find_compiler_for_kit`` / ``find_cmake`` / ``find_ninja``
        resolve without any real toolchain on the host: a test that registers
        a ``g++`` / ``cmake`` / ``ninja`` response makes discovery succeed.
        """
        from pathlib import Path as _Path

        if name in self.responses:
            return name
        base = _Path(name).name
        if base in self.responses:
            return base
        return None


def run(
    runner: Runner,
    args: Sequence[str],
    cwd: Optional[Path] = None,
    env: Optional[dict] = None,
    timeout: Optional[float] = None,
    capture: bool = True,
) -> CommandResult:
    """Convenience wrapper delegating to a :class:`Runner`."""
    return runner.run(args, cwd=cwd, env=env, timeout=timeout, capture=capture)
