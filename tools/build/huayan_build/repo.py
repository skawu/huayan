"""Repository path model.

The orchestrator is usually launched from the repository root (via the
``build.cmd`` entry) but must also tolerate being invoked from a sub
directory. :func:`find_repository_root` walks upward looking for the
canonical markers so that every derived path is relative to the repo
root rather than the current working directory.
"""

from __future__ import annotations

import os
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional


# Markers that unambiguously identify the Huayan repository root.
_ROOT_MARKERS = ("CMakeLists.txt", ".git", "tools/build/config/build-system.json")


@dataclass
class Repository:
    """Resolved repository paths used across the orchestrator."""

    root: Path
    config_dir: Path = field(init=False)
    schemas_dir: Path = field(init=False)
    scopes_dir: Path = field(init=False)
    pipelines_dir: Path = field(init=False)
    cmake_dir: Path = field(init=False)
    dependence_dir: Path = field(init=False)
    reports_dir: Path = field(init=False)
    work_dir: Path = field(init=False)
    install_dir: Path = field(init=False)
    packages_dir: Path = field(init=False)
    unpacked_dir: Path = field(init=False)
    verify_dir: Path = field(init=False)
    cache_dir: Path = field(init=False)
    logs_dir: Path = field(init=False)
    local_override: Path = field(init=False)

    def __post_init__(self) -> None:
        self.config_dir = self.root / "tools" / "build" / "config"
        self.schemas_dir = self.root / "tools" / "build" / "schemas"
        self.scopes_dir = self.config_dir / "scopes"
        self.pipelines_dir = self.config_dir / "pipelines"
        self.cmake_dir = self.root / "cmake"
        self.dependence_dir = self.root / "dependence"
        self.reports_dir = self.root / "build" / "reports"
        self.work_dir = self.root / "build" / "work"
        self.install_dir = self.root / "build" / "install"
        self.packages_dir = self.root / "build" / "packages"
        self.unpacked_dir = self.root / "build" / "unpacked"
        self.verify_dir = self.root / "build" / "verify"
        self.cache_dir = self.root / "build" / "cache"
        self.logs_dir = self.root / "build" / "logs"
        self.local_override = self.root / ".huayan" / "build.local.json"

    def build_system_config(self) -> Path:
        return self.config_dir / "build-system.json"

    def schema(self, name: str) -> Path:
        return self.schemas_dir / name

    def scope_config(self, name: str) -> Path:
        return self.scopes_dir / f"{name}.json"

    def pipeline_config(self, name: str) -> Path:
        return self.pipelines_dir / f"{name}.json"

    def dependency_lock(self) -> Path:
        return self.dependence_dir / "dependencies.lock.json"

    def cmake_user_presets(self) -> Path:
        return self.root / "CMakeUserPresets.json"

    def recipe_work_dir(self, recipe: str) -> Path:
        return self.work_dir / recipe

    def ensure_runtime_dirs(self) -> None:
        """Create the writable build partition directories."""
        for directory in (
            self.work_dir,
            self.install_dir,
            self.packages_dir,
            self.unpacked_dir,
            self.verify_dir,
            self.cache_dir,
            self.logs_dir,
            self.reports_dir,
        ):
            directory.mkdir(parents=True, exist_ok=True)


def find_repository_root(start: Optional[Path] = None) -> Path:
    """Walk upward from ``start`` (or CWD) to locate the repo root.

    Raises:
        FileNotFoundError: If no root marker is found in any ancestor.
    """
    current = (start or Path(os.getcwd())).resolve()
    # If invoked from inside the package, the repo root is several levels up.
    candidates = [current]
    for parent in current.parents:
        candidates.append(parent)

    for path in candidates:
        if any((path / marker).exists() for marker in _ROOT_MARKERS):
            return path
    raise FileNotFoundError(
        "无法定位 Huayan 仓库根目录：未在上溯路径中找到 " + ", ".join(_ROOT_MARKERS)
    )


def default_entry_python() -> str:
    """Best effort detection of a usable ``python`` command on the host."""
    import shutil

    for candidate in ("python3", "python", "py"):
        if shutil.which(candidate):
            return candidate
    return "python3"
