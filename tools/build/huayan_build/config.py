"""Build system configuration loading and Schema validation.

``build-system.json`` is the single source of truth for version
constraints, Kit policy, the generation directory layout and the named
Recipe combinations. Scope and Pipeline definitions live in sibling
directories and are validated against their own schemas.

The loader never mutates the configuration; it only reads and validates.
All paths returned are absolute (rooted at the repository).
"""

from __future__ import annotations

import json
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Optional

from .errors import BuildError, BuildErrorCode
from .repo import Repository
from . import schema as schema_mod


@dataclass
class Recipe:
    name: str
    scope: str
    pipeline: str
    build_type: str
    kit_selector: str


@dataclass
class ScopeConfig:
    name: str
    description: str
    products: list[str]
    features: list[str]
    qt_usage: str


@dataclass
class PipelineConfig:
    name: str
    stages: list[str]
    fail_fast: bool


@dataclass
class BuildPaths:
    work: str
    install: str
    packages: str
    unpacked: str
    verify: str
    cache: str
    logs: str
    reports: str


@dataclass
class KitPolicy:
    windows_preferred_kits: list[str]
    linux_preferred_kits: list[str]
    ambiguity_policy: str
    allow_network_bootstrap: bool


@dataclass
class BuildSystemConfig:
    schema_version: str
    required_qt_version: str
    product_version: str
    minimum_cmake_version: str
    minimum_python_version: str
    cpp_standard: int
    generator: str
    paths: BuildPaths
    kit_policy: KitPolicy
    recipes: dict[str, Recipe] = field(default_factory=dict)

    def recipe(self, name: str) -> Recipe:
        if name not in self.recipes:
            raise BuildError(
                BuildErrorCode.RECIPE_NOT_FOUND,
                f"Recipe '{name}' 未在 build-system.json 中定义。",
                context={"available": sorted(self.recipes)},
            )
        return self.recipes[name]


def _load_json(path: Path) -> dict:
    if not path.exists():
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            f"配置文件不存在：{path}",
            context={"path": str(path)},
        )
    try:
        with path.open("r", encoding="utf-8") as fh:
            return json.load(fh)
    except json.JSONDecodeError as exc:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            f"JSON 解析失败：{path} - {exc}",
            context={"path": str(path)},
        ) from exc


def _read_schema(repo: Repository, name: str) -> dict:
    return _load_json(repo.schema(name))


def load_build_system(repo: Repository) -> BuildSystemConfig:
    """Load and validate ``build-system.json`` against its schema."""
    raw = _load_json(repo.build_system_config())
    schema_doc = _read_schema(repo, "build-system.schema.json")
    errors = schema_mod.validate(raw, schema_doc)
    if errors:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            "build-system.json 未通过 Schema 校验。",
            context={"errors": errors[:20], "path": str(repo.build_system_config())},
        )

    paths_raw = raw["paths"]
    paths = BuildPaths(
        work=paths_raw["work"],
        install=paths_raw["install"],
        packages=paths_raw["packages"],
        unpacked=paths_raw["unpacked"],
        verify=paths_raw["verify"],
        cache=paths_raw["cache"],
        logs=paths_raw["logs"],
        reports=paths_raw["reports"],
    )
    policy_raw = raw["kitPolicy"]
    kit_policy = KitPolicy(
        windows_preferred_kits=list(policy_raw["windowsPreferredKits"]),
        linux_preferred_kits=list(policy_raw["linuxPreferredKits"]),
        ambiguity_policy=policy_raw["ambiguityPolicy"],
        allow_network_bootstrap=bool(policy_raw["allowNetworkBootstrap"]),
    )
    recipes: dict[str, Recipe] = {}
    for name, value in raw.get("recipes", {}).items():
        recipes[name] = Recipe(
            name=name,
            scope=value["scope"],
            pipeline=value["pipeline"],
            build_type=value["buildType"],
            kit_selector=value["kitSelector"],
        )

    return BuildSystemConfig(
        schema_version=raw["schemaVersion"],
        required_qt_version=raw["requiredQtVersion"],
        product_version=raw.get("productVersion", "0.0.0.0"),
        minimum_cmake_version=raw["minimumCMakeVersion"],
        minimum_python_version=raw["minimumPythonVersion"],
        cpp_standard=raw["cppStandard"],
        generator=raw["generator"],
        paths=paths,
        kit_policy=kit_policy,
        recipes=recipes,
    )


def load_scope(repo: Repository, name: str) -> ScopeConfig:
    """Load and validate a single Scope definition."""
    path = repo.scope_config(name)
    raw = _load_json(path)
    errors = schema_mod.validate(raw, _read_schema(repo, "scope.schema.json"))
    if errors:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            f"Scope '{name}' 未通过 Schema 校验。",
            context={"errors": errors[:20]},
        )
    return ScopeConfig(
        name=raw["name"],
        description=raw["description"],
        products=list(raw["products"]),
        features=list(raw["features"]),
        qt_usage=raw["qtUsage"],
    )


def load_pipeline(repo: Repository, name: str) -> PipelineConfig:
    """Load and validate a single Pipeline definition."""
    path = repo.pipeline_config(name)
    raw = _load_json(path)
    errors = schema_mod.validate(raw, _read_schema(repo, "pipeline.schema.json"))
    if errors:
        raise BuildError(
            BuildErrorCode.CONFIG_INVALID,
            f"Pipeline '{name}' 未通过 Schema 校验。",
            context={"errors": errors[:20]},
        )
    return PipelineConfig(
        name=raw["name"],
        stages=list(raw["stages"]),
        fail_fast=bool(raw["failFast"]),
    )


def load_all_scopes(repo: Repository) -> dict[str, ScopeConfig]:
    """Load every Scope JSON file present in config/scopes."""
    out: dict[str, ScopeConfig] = {}
    if not repo.scopes_dir.exists():
        return out
    for path in sorted(repo.scopes_dir.glob("*.json")):
        name = path.stem
        try:
            out[name] = load_scope(repo, name)
        except BuildError as exc:
            if exc.code is BuildErrorCode.CONFIG_INVALID:
                raise
            raise
    return out


def load_all_pipelines(repo: Repository) -> dict[str, PipelineConfig]:
    """Load every Pipeline JSON file present in config/pipelines."""
    out: dict[str, PipelineConfig] = {}
    if not repo.pipelines_dir.exists():
        return out
    for path in sorted(repo.pipelines_dir.glob("*.json")):
        name = path.stem
        out[name] = load_pipeline(repo, name)
    return out


def raw_config(repo: Repository) -> dict:
    """Return the raw build-system.json document (for explain/reports)."""
    return _load_json(repo.build_system_config())
