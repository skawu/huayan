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
import subprocess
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
    locked_commit: Optional[str] = None
    actual_commit: Optional[str] = None
    commit_match: Optional[bool] = None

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
            "lockedCommit": self.locked_commit,
            "actualCommit": self.actual_commit,
            "commitMatch": self.commit_match,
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


def _submodule_commit(repo: repo_mod.Repository, local_dir: Path) -> Optional[str]:
    """Return the currently checked-out commit of the submodule, if any."""
    try:
        out = subprocess.run(
            ["git", "-C", str(repo.root), "submodule", "status", "--", str(local_dir)],
            capture_output=True, text=True, timeout=30,
        )
    except (subprocess.SubprocessError, OSError):
        return None
    if out.returncode != 0:
        return None
    line = out.stdout.strip().splitlines()[0] if out.stdout.strip() else ""
    # The first whitespace-separated token is the commit, whether or not git
    # prints a leading status char (behaviour differs for absolute paths).
    if not line:
        return None
    return line.split()[0]


def check_dependencies(repo: repo_mod.Repository, lock: Optional[dict] = None) -> list[DependencyStatus]:
    """Verify each locked dependency is present and at the locked commit.

    Offline policy: a required dependency must be prepared AND its checked-out
    commit must match the lock. A mismatch (or missing submodule) is a hard
    failure — no silent clone / FetchContent fallback.
    """
    lock = lock if lock is not None else load_dependency_lock(repo)
    out: list[DependencyStatus] = []
    for entry in lock.get("dependencies", []):
        local = repo.dependence_dir / entry.get("localDir", entry["name"])
        present = _dir_prepared(local)
        locked = entry.get("commit")
        actual = _submodule_commit(repo, local) if present else None
        if locked and actual:
            match = actual.startswith(locked) or locked.startswith(actual)
        else:
            match = None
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
                locked_commit=locked,
                actual_commit=actual,
                commit_match=match,
            )
        )
    return out


def assert_required_present(statuses: list[DependencyStatus]) -> None:
    """Raise if any required dependency is absent or not at the locked commit.

    Offline policy: a required dependency must be both prepared and match the
    locked commit. A mismatch is reported as DEPENDENCY_INVALID (version/commit
    drift), an absence as DEPENDENCY_MISSING.
    """
    missing = [s for s in statuses if s.required and not s.present]
    if missing:
        raise BuildError(
            BuildErrorCode.DEPENDENCY_MISSING,
            f"存在 {len(missing)} 个未准备的必需依赖。",
            context={"missing": [s.name for s in missing]},
        )
    mismatched = [
        s for s in statuses
        if s.required and s.present and s.commit_match is False
    ]
    if mismatched:
        details = [
            {"name": s.name, "locked": s.locked_commit, "actual": s.actual_commit}
            for s in mismatched
        ]
        raise BuildError(
            BuildErrorCode.DEPENDENCY_INVALID,
            f"存在 {len(mismatched)} 个依赖的当前提交与依赖锁不一致。",
            context={"mismatched": details},
        )


def write_dependency_report(repo: repo_mod.Repository, statuses: list[DependencyStatus]) -> Path:
    """Persist the dependency verification report to build/reports/dependency-report.json."""
    repo.reports_dir.mkdir(parents=True, exist_ok=True)
    out = repo.reports_dir / "dependency-report.json"
    ok = all(
        (not s.required) or (s.present and s.commit_match is not False)
        for s in statuses
    )
    payload = {
        "schemaVersion": "1.0",
        "command": "dependency",
        "ok": ok,
        "policy": "offline",
        "dependencies": [s.to_dict() for s in statuses],
    }
    out.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    return out


def file_sha256(path: Path) -> Optional[str]:
    if not path.exists() or path.is_dir():
        return None
    digest = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()
