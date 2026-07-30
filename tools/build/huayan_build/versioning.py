"""Semantic-ish version comparison helpers."""

from __future__ import annotations

from typing import Sequence


def _normalize(version: str) -> list[int]:
    parts: list[int] = []
    for token in version.split("."):
        digits = "".join(ch for ch in token if ch.isdigit())
        parts.append(int(digits) if digits else 0)
    while len(parts) < 3:
        parts.append(0)
    return parts[:3]


def version_at_least(version: str, minimum: str) -> bool:
    """Return True when ``version >= minimum`` (lexicographic on int tuples)."""
    a = _normalize(version)
    b = _normalize(minimum)
    return tuple(a) >= tuple(b)


def version_match(version: str, required_prefix: str) -> bool:
    """Return True when ``version`` starts with the required dotted prefix."""
    a = _normalize(version)
    b = _normalize(required_prefix)
    return tuple(a[: len(b)]) == tuple(b)
