"""Third-party dependency lock and offline preparation checks.

Dependencies are governed exclusively through ``dependence/`` (git
submodules) and ``cmake/dependencies/``. This module reads
``dependence/dependencies.lock.json`` and verifies each entry is actually
prepared on the host. The build system is offline by default, so a missing
dependency is a hard failure (no silent clone / FetchContent).
"""

from __future__ import annotations

import hashlib
import json
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from .errors import BuildError, BuildErrorCode
from . import repo as repo_mod


@dataclass
class DependencyStatus:
    name: str
    version: str
    required: bool
    present: bool
    local_dir: str
    source_type: str = "submodule"
    license: Optional[str] = None
    scopes: list[str] = field(default_factory=list)
    note: str = ""

    def to_dict(self) -> dict:
        return {
            "name": self.name,
            "version": self.version,
            "required": self.required,
            "present": self.present,
            "localDir": self.local_dir,
            "sourceType": self.source_type,
            "license": self.license,
            "scopes": self.scopes,
            "note": self.note,
        }


def load_dependency_lock(repo: repo_mod.Repository) -> dict:
    path = repo.dependency_lock()
    if not path.exists():
        # No lock file yet: nothing to verify (Phase C introduces it).
        return {"dependencies": []}
    try:
        with path.open("r", encoding="utf-8") as fh:
            return json.load(fh)
    except json.JSONDecodeError as exc:
        raise BuildError(
            BuildErrorCode.DEPENDENCY_INVALID,
            f"依赖锁文件 JSON 解析失败：{path}",
            context={"error": str(exc)},
        ) from exc


def _dir_prepared(local_dir: Path) -> bool:
    """A dependency directory is prepared if it contains source, not just .git."""
    if not local_dir.exists():
        return False
    children = [p for p in local_dir.iterdir() if p.name != ".git"]
    return len(children) > 0


def check_dependencies(repo: repo_mod.Repository, lock: Optional[dict] = None) -> list[DependencyStatus]:
    """Verify each locked dependency is present on the host."""
    lock = lock if lock is not None else load_dependency_lock(repo)
    out: list[DependencyStatus] = []
    for entry in lock.get("dependencies", []):
        local = repo.dependence_dir / entry.get("localDir", entry["name"])
        present = _dir_prepared(local)
        out.append(
            DependencyStatus(
                name=entry["name"],
                version=entry.get("version", ""),
                required=bool(entry.get("required", True)),
                present=present,
                local_dir=str(local),
                source_type=entry.get("sourceType", "submodule"),
                license=entry.get("license"),
                scopes=entry.get("scopes", []),
                note=entry.get("note", ""),
            )
        )
    return out


def assert_required_present(statuses: list[DependencyStatus]) -> None:
    """Raise DEPENDENCY_MISSING if any required dependency is absent."""
    missing = [s for s in statuses if s.required and not s.present]
    if missing:
        raise BuildError(
            BuildErrorCode.DEPENDENCY_MISSING,
            f"存在 {len(missing)} 个未准备的必需依赖。",
            context={"missing": [s.name for s in missing]},
        )


def file_sha256(path: Path) -> Optional[str]:
    if not path.exists() or path.is_dir():
        return None
    digest = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()
