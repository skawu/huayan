"""JSON Schema validation tests (dependency-free validator)."""

import json
from pathlib import Path

from huayan_build import schema as schema_mod

REPO_ROOT = Path(__file__).resolve().parents[3]
SCHEMA_DIR = REPO_ROOT / "tools" / "build" / "schemas"


def _load(name):
    return json.loads((SCHEMA_DIR / name).read_text(encoding="utf-8"))


def test_build_system_valid():
    data = json.loads(
        (REPO_ROOT / "tools" / "build" / "config" / "build-system.json").read_text(encoding="utf-8")
    )
    schema = _load("build-system.schema.json")
    assert schema_mod.validate(data, schema) == []


def test_build_system_rejects_extra_property():
    data = json.loads(
        (REPO_ROOT / "tools" / "build" / "config" / "build-system.json").read_text(encoding="utf-8")
    )
    data["extraField"] = 1
    schema = _load("build-system.schema.json")
    errors = schema_mod.validate(data, schema)
    assert any("不允许的额外字段" in e for e in errors)


def test_build_system_rejects_bad_version():
    data = json.loads(
        (REPO_ROOT / "tools" / "build" / "config" / "build-system.json").read_text(encoding="utf-8")
    )
    data["requiredQtVersion"] = "5.15.2"
    schema = _load("build-system.schema.json")
    errors = schema_mod.validate(data, schema)
    assert any("模式" in e for e in errors)


def test_scope_valid():
    for scope in ["runtime-minimal", "designer", "desktop-core", "backend-local", "gateway-dev", "full-platform"]:
        data = json.loads(
            (REPO_ROOT / "tools" / "build" / "config" / "scopes" / f"{scope}.json").read_text(encoding="utf-8")
        )
        schema = _load("scope.schema.json")
        assert schema_mod.validate(data, schema) == [], scope


def test_pipeline_valid():
    for pipe in ["dev", "verify", "ci", "nightly", "release"]:
        data = json.loads(
            (REPO_ROOT / "tools" / "build" / "config" / "pipelines" / f"{pipe}.json").read_text(encoding="utf-8")
        )
        schema = _load("pipeline.schema.json")
        assert schema_mod.validate(data, schema) == [], pipe


def test_const_and_enum():
    schema = {"type": "object", "properties": {"a": {"const": "x"}, "b": {"enum": ["y", "z"]}}, "required": ["a"]}
    assert schema_mod.validate({"a": "x", "b": "y"}, schema) == []
    assert schema_mod.validate({"a": "w"}, schema) != []
    assert schema_mod.validate({"b": "q"}, schema) != []
