"""Lightweight model for a discovered host tool."""

from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
from typing import Optional


@dataclass
class Tool:
    """A discovered toolchain program."""

    path: str
    version: Optional[str] = None

    @property
    def exists(self) -> bool:
        return Path(self.path).exists()

    def to_dict(self) -> dict:
        return {"path": self.path, "version": self.version}


def parse_version(text: str) -> Optional[str]:
    """Extract the first dotted version triple (or longer) from arbitrary text."""
    import re

    match = re.search(r"(\d+\.\d+(?:\.\d+)?(?:\.\d+)?)", text)
    return match.group(1) if match else None
