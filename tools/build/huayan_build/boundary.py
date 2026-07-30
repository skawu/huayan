"""Static Qt / standard C++ boundary gate.

This is the machine gate that enforces the hard rule: standard C++ targets
must never depend (directly or transitively) on Qt. It works on the source
tree, so it runs without building and is fully unit testable.

Checks performed:
* Inside ``qt_forbidden_roots`` (e.g. ``services``, ``src/foundation``):
  - no ``Qt6::`` / ``Qt5::`` link in ``target_link_libraries``
  - no ``AUTOMOC``/``AUTOUIC``/``AUTORCC`` enabled
  - no ``find_package(Qt`` calls
* Transitive guard: a standard C++ target must not link a known Qt-bearing
  library target (``HuayanShared``, ``HuayanI18n``, ``huayan_iec61499_model``,
  ``huayan_rustfs_interface``) unless that target itself lives in a
  ``qt_legacy_exceptions`` directory.
"""

from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from . import repo as repo_mod

# Library targets that carry Qt by design (exempt only inside qt_legacy dirs).
_QT_BEARING_TARGETS = (
    "HuayanShared",
    "HuayanI18n",
    "huayan_iec61499_model",
    "huayan_rustfs_interface",
)

_LINK_RE = re.compile(r"target_link_libraries\s*\(", re.IGNORECASE)
_QT_LINK_TOKEN = re.compile(r"\bQt[56]::\w+")
_AUTOMOC_RE = re.compile(r"CMAKE_AUTOMOC|CMAKE_AUTOUIC|CMAKE_AUTORCC", re.IGNORECASE)
_FIND_QT_RE = re.compile(r"find_package\s*\(\s*Qt[56]", re.IGNORECASE)


@dataclass
class BoundaryViolation:
    path: str
    line: int
    rule: str
    detail: str

    def to_dict(self) -> dict:
        return {
            "path": self.path,
            "line": self.line,
            "rule": self.rule,
            "detail": self.detail,
        }


@dataclass
class BoundaryReport:
    ok: bool
    violations: list[BoundaryViolation] = field(default_factory=list)
    scanned: int = 0

    def to_dict(self) -> dict:
        return {
            "ok": self.ok,
            "scanned": self.scanned,
            "violations": [v.to_dict() for v in self.violations],
        }


def load_boundaries(repo: repo_mod.Repository) -> dict:
    path = repo.root / "tools" / "architecture" / "boundaries.json"
    if not path.exists():
        # Sensible default aligned with the documented design baseline.
        return {
            "qt_forbidden_roots": [
                "services",
                "src/foundation",
                "src/domain",
                "src/application",
                "src/runtime",
                "src/gateways",
                "src/protocols",
                "src/storage",
                "src/infrastructure",
                "src/adapters",
                "src/platform",
                "src/model",
                "src/messaging",
                "src/tags",
                "src/binding",
            ],
            "qt_legacy_exceptions": [
                "src/common",
                "src/iec61499",
                "src/storage/rustfs",
                "apps/common/i18n",
            ],
        }
    with path.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def _iter_cmake_files(repo: repo_mod.Repository) -> list[Path]:
    files: list[Path] = []
    for pattern in ("**/CMakeLists.txt", "**/*.cmake"):
        files.extend(repo.root.glob(pattern))
    return [p for p in files if ".git" not in p.parts]


def check_qt_boundary(repo: repo_mod.Repository, boundaries: Optional[dict] = None) -> BoundaryReport:
    boundaries = boundaries if boundaries is not None else load_boundaries(repo)
    forbidden = [Path(r) for r in boundaries.get("qt_forbidden_roots", [])]
    exceptions = [Path(r) for r in boundaries.get("qt_legacy_exceptions", [])]
    violations: list[BoundaryViolation] = []
    scanned = 0

    for cmake_file in _iter_cmake_files(repo):
        rel = cmake_file.relative_to(repo.root)
        # Report paths must be OS independent: a violation found on Windows has
        # to read and compare exactly like the same violation found on Linux.
        rel_text = rel.as_posix()
        if any(_is_under(rel, ex) for ex in exceptions):
            continue
        if not any(_is_under(rel, fr) for fr in forbidden):
            continue
        scanned += 1
        text = cmake_file.read_text(encoding="utf-8", errors="replace")
        for lineno, raw_line in enumerate(text.splitlines(), start=1):
            line = raw_line.strip()
            if _LINK_RE.search(raw_line) and (
                _QT_LINK_TOKEN.search(raw_line)
                or any(t in raw_line for t in _QT_BEARING_TARGETS)
            ):
                violations.append(
                    BoundaryViolation(
                        rel_text,
                        lineno,
                        "qt-link-in-forbidden-root",
                        raw_line.strip(),
                    )
                )
            if _AUTOMOC_RE.search(raw_line):
                violations.append(
                    BoundaryViolation(
                        rel_text, lineno, "automoc-in-forbidden-root", raw_line.strip()
                    )
                )
            if _FIND_QT_RE.search(raw_line):
                violations.append(
                    BoundaryViolation(
                        rel_text, lineno, "find-qt-in-forbidden-root", raw_line.strip()
                    )
                )

    return BoundaryReport(ok=len(violations) == 0, violations=violations, scanned=scanned)


def _is_under(rel: Path, root: Path) -> bool:
    rel_parts = rel.parts
    root_parts = root.parts
    if len(root_parts) > len(rel_parts):
        return False
    return rel_parts[: len(root_parts)] == root_parts


def write_boundary_report(repo: repo_mod.Repository, report: BoundaryReport,
                          scope: Optional[str] = None) -> Path:
    """Persist the boundary report to build/reports/boundary-report.json."""
    repo.reports_dir.mkdir(parents=True, exist_ok=True)
    out = repo.reports_dir / "boundary-report.json"
    payload = {
        "schemaVersion": "1.0",
        "command": "boundary",
        "scope": scope,
        "ok": report.ok,
        "scanned": report.scanned,
        "violations": [v.to_dict() for v in report.violations],
        "generatedAt": _now_iso(),
    }
    out.write_text(json.dumps(payload, indent=2, ensure_ascii=False), encoding="utf-8")
    return out


def _now_iso() -> str:
    from datetime import datetime, timezone
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
