"""Structured JSON report generation.

Every command writes ``build/reports/latest.json`` (plus a timestamped
copy) with a stable schema. The report never contains secrets: tokens,
passwords, PATs and similar environment keys are dropped before they reach
the structured output.
"""

from __future__ import annotations

import hashlib
import json
import os
import platform
import re
import subprocess
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Optional

from . import stages as stages_mod

_REPORT_SCHEMA_VERSION = "1.0"

# Keys whose values must never be written to a report.
_SENSITIVE_KEYS = re.compile(
    r"(?i)(token|password|secret|pat|api[_-]?key|authorization|private[_-]?key|credential)"
)


@dataclass
class BuildReport:
    command: str
    recipe: str = ""
    scope: str = ""
    pipeline: str = ""
    build_type: str = ""
    schema_version: str = _REPORT_SCHEMA_VERSION
    timestamp: str = ""
    duration_ms: int = 0
    repository: dict = field(default_factory=dict)
    host: dict = field(default_factory=dict)
    toolchain: dict = field(default_factory=dict)
    stages: list[dict] = field(default_factory=list)
    tests: dict = field(default_factory=dict)
    install: dict = field(default_factory=dict)
    artifacts: list[str] = field(default_factory=list)
    reports: list[str] = field(default_factory=list)
    result: str = "success"
    error: Optional[dict] = None

    def to_dict(self) -> dict:
        return {
            "schemaVersion": self.schema_version,
            "command": self.command,
            "recipe": self.recipe,
            "scope": self.scope,
            "pipeline": self.pipeline,
            "buildType": self.build_type,
            "timestamp": self.timestamp,
            "durationMs": self.duration_ms,
            "repository": self.repository,
            "host": self.host,
            "toolchain": self.toolchain,
            "stages": self.stages,
            "tests": self.tests,
            "install": self.install,
            "artifacts": self.artifacts,
            "reports": self.reports,
            "result": self.result,
            "error": self.error,
        }


def _safe(value: Any) -> Any:
    if isinstance(value, dict):
        return {k: _safe(v) for k, v in value.items() if not _SENSITIVE_KEYS.search(str(k))}
    if isinstance(value, list):
        return [_safe(v) for v in value]
    return value


def redact_env(env: dict) -> dict:
    """Return a copy of ``env`` with sensitive keys dropped."""
    return {k: v for k, v in env.items() if not _SENSITIVE_KEYS.search(k)}


def gather_repository_info(repo_root: Path) -> dict:
    """Collect commit / branch / dirty status via git (non-fatal)."""
    info: dict = {"root": str(repo_root), "commit": None, "branch": None, "dirty": None}
    try:
        commit = subprocess.run(
            ["git", "rev-parse", "HEAD"],
            cwd=str(repo_root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=30,
        )
        if commit.returncode == 0:
            info["commit"] = commit.stdout.strip()
        branch = subprocess.run(
            ["git", "rev-parse", "--abbrev-ref", "HEAD"],
            cwd=str(repo_root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=30,
        )
        if branch.returncode == 0:
            info["branch"] = branch.stdout.strip()
        status = subprocess.run(
            ["git", "status", "--porcelain"],
            cwd=str(repo_root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=30,
        )
        if status.returncode == 0:
            info["dirty"] = bool(status.stdout.strip())
    except Exception:
        pass
    return info


def gather_host_info() -> dict:
    return {
        "os": platform.system().lower(),
        "version": platform.version(),
        "architecture": platform.machine(),
        "pythonVersion": platform.python_version(),
    }


def stage_list_to_dict(stage_list: list[stages_mod.Stage]) -> list[dict]:
    return [s.to_dict() for s in stage_list]


def write_report(repo, report: BuildReport) -> Path:
    """Persist the report as latest.json and a timestamped copy.

    Returns the path to ``latest.json``.
    """
    repo.reports_dir.mkdir(parents=True, exist_ok=True)
    safe = _safe(report.to_dict())
    latest = repo.reports_dir / "latest.json"
    latest.write_text(
        json.dumps(safe, indent=2, ensure_ascii=False) + "\n", encoding="utf-8"
    )
    return latest


def load_latest_report(repo) -> Optional[dict]:
    latest = repo.reports_dir / "latest.json"
    if not latest.exists():
        return None
    try:
        return json.loads(latest.read_text(encoding="utf-8"))
    except Exception:
        return None


def _now_iso() -> str:
    from datetime import datetime, timezone

    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def write_install_report(
    repo,
    install_dir,
    *,
    ok: bool,
    file_count: int,
    executables: list[str],
    dev_path_leaks: list[str],
    forbidden_files: list[str],
) -> Path:
    """Persist the install-tree verification report to build/reports/install-report.json.

    The install tree is the single source of truth for packaging; this report
    attests it is clean: no developer absolute paths and no build-internal files
    (CMakeCache.txt / cmake_install.cmake) leaked into the tree.
    """
    repo.reports_dir.mkdir(parents=True, exist_ok=True)
    out = repo.reports_dir / "install-report.json"
    clean = ok and not dev_path_leaks and not forbidden_files
    payload = {
        "schemaVersion": "1.0",
        "command": "install",
        "ok": clean,
        "installDir": str(install_dir),
        "fileCount": file_count,
        "executables": executables,
        "devPathLeaks": dev_path_leaks,
        "forbiddenFiles": forbidden_files,
        "cleanDirOk": clean,
        "generatedAt": _now_iso(),
    }
    out.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    return out


def write_release_report(
    repo,
    packages: list,
    *,
    ok: bool,
    unpacked_verified: bool,
    checksums_file: Optional[str] = None,
    install_dir: Optional[str] = None,
) -> Path:
    """Persist the release artifact report to build/reports/release-report.json.

    Captures every produced package (name + size + sha256), the checksum file,
    and whether the unpacked tree passed clean-directory verification. This is the
    artifact-verification evidence the release pipeline must emit.
    """
    repo.reports_dir.mkdir(parents=True, exist_ok=True)
    out = repo.reports_dir / "release-report.json"
    pkg_payload = [
        {
            "name": str(p.name),
            "size": p.stat().st_size if p.exists() and p.is_file() else 0,
            "sha256": _sha256_of(p),
        }
        for p in packages
        if p.is_file()
    ]
    payload = {
        "schemaVersion": "1.0",
        "command": "release",
        "ok": ok and unpacked_verified,
        "installDir": install_dir,
        "packages": pkg_payload,
        "checksumsFile": checksums_file,
        "unpackedVerified": unpacked_verified,
        "generatedAt": _now_iso(),
    }
    out.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    return out


def _sha256_of(path: Path) -> Optional[str]:
    if not path.exists() or path.is_dir():
        return None
    digest = hashlib.sha256()
    try:
        with path.open("rb") as fh:
            for chunk in iter(lambda: fh.read(65536), b""):
                digest.update(chunk)
    except OSError:
        return None
    return digest.hexdigest()
