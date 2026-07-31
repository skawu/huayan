"""Logging helpers that separate human facing logs from machine reports.

The orchestrator keeps two streams: a friendly console log (``log``)
and the structured JSON report (handled by :mod:`huayan_build.report`).
This module provides a small configured logger plus a ``Style`` helper so
that coloured, human readable output never leaks into the JSON report.
"""

from __future__ import annotations

import logging
import sys
from typing import Optional


class _Colour:
    """Minimal ANSI colour palette used only for the console stream."""

    RESET = "\033[0m"
    BOLD = "\033[1m"
    DIM = "\033[2m"
    RED = "\033[31m"
    GREEN = "\033[32m"
    YELLOW = "\033[33m"
    BLUE = "\033[34m"
    CYAN = "\033[36m"


def _supports_colour() -> bool:
    if not sys.stdout.isatty():
        return False
    return sys.platform != "win32" or "ANSICON" in __import__("os").environ


def style(text: str, colour: str) -> str:
    if not _supports_colour():
        return text
    code = getattr(_Colour, colour.upper(), "")
    if not code:
        return text
    return f"{code}{text}{_Colour.RESET}"


def configure_logging(verbose: bool = False, quiet: bool = False) -> logging.Logger:
    """Configure and return the orchestrator logger.

    Args:
        verbose: Enable DEBUG level output.
        quiet: Suppress INFO, keep WARNING/ERROR only.

    Returns:
        The configured ``huayan_build`` logger instance.
    """
    logger = logging.getLogger("huayan_build")
    logger.handlers.clear()
    logger.propagate = False

    # Windows GBK 等非 UTF-8 控制台无法编码 ✓/✗ 等标记时，logging 会对每一行
    # 抛出 "--- Logging error ---" 刷屏。以 errors="replace" 兜底，保证日志流
    # 永不因编码失败中断（报告 JSON 不受影响，始终 UTF-8 落盘）。
    try:
        sys.stdout.reconfigure(errors="replace")
    except (AttributeError, ValueError, OSError):  # pragma: no cover - 非 TextIO 场景
        pass

    handler = logging.StreamHandler(stream=sys.stdout)
    if quiet:
        level = logging.WARNING
    elif verbose:
        level = logging.DEBUG
    else:
        level = logging.INFO

    formatter = logging.Formatter(fmt="%(message)s")
    handler.setFormatter(formatter)
    logger.addHandler(handler)
    logger.setLevel(level)
    return logger


def get_logger() -> logging.Logger:
    return logging.getLogger("huayan_build")


def section(title: str) -> None:
    get_logger().info(style(f"== {title} ==", "bold"))


def ok(message: str) -> None:
    get_logger().info(style(f"[OK]   {message}", "green"))


def warn(message: str) -> None:
    get_logger().warning(style(f"[WARN] {message}", "yellow"))


def fail(message: str) -> None:
    get_logger().error(style(f"[FAIL] {message}", "red"))


def info(message: str) -> None:
    get_logger().info(message)


def debug(message: str) -> None:
    get_logger().debug(style(message, "dim"))


def _console_can_encode(text: str) -> bool:
    encoding = getattr(sys.stdout, "encoding", None) or "ascii"
    try:
        text.encode(encoding)
    except (UnicodeEncodeError, LookupError):
        return False
    return True


def echo_env(key: str, value: str, ok_state: Optional[bool] = None) -> None:
    """Print one machine/human env line with an optional status marker."""
    unicode_ok = _console_can_encode("✓✗•")
    if ok_state is True:
        marker = style("✓" if unicode_ok else "[OK]", "green")
    elif ok_state is False:
        marker = style("✗" if unicode_ok else "[XX]", "red")
    else:
        marker = style("•" if unicode_ok else "[--]", "cyan")
    get_logger().info(f"  {marker} {key:<22} {value}")
