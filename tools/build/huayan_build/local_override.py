"""Local machine overrides via ``.huayan/build.local.json``.

This file is **never committed** and is purely an explicit escape hatch for
developers who need to pin a Qt prefix, compiler or tool on a machine where
automatic discovery would otherwise pick the wrong one. It is *not* required
for normal development and must not change the project approved target
boundaries (Scope, products, recipes).

Every override value is validated against ``schemas/local-override.schema.json``
and rejected fast if invalid.
"""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from .errors import BuildError, BuildErrorCode
from .repo import Repository
from . import schema as schema_mod


LOCAL_OVERRIDE_SCHEMA = {
    "$schema": "https://json-schema.org/draft/2020-12/schema",
    "$id": "https://huayan.local/schemas/local-override.schema.json",
    "title": "Huayan local build override",
    "type": "object",
    "additionalProperties": False,
    "properties": {
        "$schema": {"type": "string"},
        "kitSelector": {"type": "string", "minLength": 1},
        "qt": {
            "type": "object",
            "additionalProperties": False,
            "properties": {
                "prefix": {"type": "string", "minLength": 1},
                "version": {"type": "string", "pattern": r"^\d+\.\d+\.\d+(?:$|[-+.\w]+$)"},
                "cmakePackageDir": {"type": "string", "minLength": 1},
                "pluginsDir": {"type": "string", "minLength": 1},
                "qmlDir": {"type": "string", "minLength": 1},
            },
        },
        "compiler": {
            "type": "object",
            "additionalProperties": False,
            "properties": {
                "id": {"type": "string", "minLength": 1},
                "c": {"type": "string", "minLength": 1},
                "cxx": {"type": "string", "minLength": 1},
                "version": {"type": "string", "minLength": 1},
                "runtimeLibDir": {"type": "string", "minLength": 1},
            },
        },
        "cmake": {"type": "string", "minLength": 1},
        "ninja": {"type": "string", "minLength": 1},
        "arch": {"type": "string", "minLength": 1},
    },
}


@dataclass
class LocalOverride:
    """Resolved, validated local overrides (all optional)."""

    present: bool = False
    kit_selector: Optional[str] = None
    qt_prefix: Optional[str] = None
    qt_version: Optional[str] = None
    qt_cmake_package_dir: Optional[str] = None
    qt_plugins_dir: Optional[str] = None
    qt_qml_dir: Optional[str] = None
    compiler_id: Optional[str] = None
    compiler_c: Optional[str] = None
    compiler_cxx: Optional[str] = None
    compiler_version: Optional[str] = None
    compiler_runtime_lib_dir: Optional[str] = None
    cmake: Optional[str] = None
    ninja: Optional[str] = None
    arch: Optional[str] = None

    def is_empty(self) -> bool:
        return not self.present


def load_local_override(repo: Repository) -> LocalOverride:
    """Load and validate ``.huayan/build.local.json`` if present."""
    path = repo.local_override
    if not path.exists():
        return LocalOverride(present=False)

    try:
        with path.open("r", encoding="utf-8") as fh:
            raw = json.load(fh)
    except json.JSONDecodeError as exc:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            f"本机覆盖文件 JSON 解析失败：{path}",
            context={"error": str(exc)},
        ) from exc

    errors = schema_mod.validate(raw, LOCAL_OVERRIDE_SCHEMA)
    if errors:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            "本机覆盖文件未通过 Schema 校验，已快速失败。",
            context={"errors": errors[:20], "path": str(path)},
        )

    qt = raw.get("qt", {}) or {}
    compiler = raw.get("compiler", {}) or {}
    return LocalOverride(
        present=True,
        kit_selector=raw.get("kitSelector"),
        qt_prefix=qt.get("prefix"),
        qt_version=qt.get("version"),
        qt_cmake_package_dir=qt.get("cmakePackageDir"),
        qt_plugins_dir=qt.get("pluginsDir"),
        qt_qml_dir=qt.get("qmlDir"),
        compiler_id=compiler.get("id"),
        compiler_c=compiler.get("c"),
        compiler_cxx=compiler.get("cxx"),
        compiler_version=compiler.get("version"),
        compiler_runtime_lib_dir=compiler.get("runtimeLibDir"),
        cmake=raw.get("cmake"),
        ninja=raw.get("ninja"),
        arch=raw.get("arch"),
    )


def ensure_local_override_ignored(repo: Repository) -> None:
    """Helper to confirm the override path would not be committed.

    We do not modify .gitignore here (that belongs to the repo maintainers),
    but we surface a clear warning when the file exists yet is tracked.
    """
    path = repo.local_override
    if path.exists():
        from . import log

        log.warn(f"本机覆盖文件 {path} 存在；请确保它已被 .gitignore 忽略，不要提交。")
