#!/usr/bin/env python3
"""Generic ADS Project Profile contract (#2707, V4.0)."""
from __future__ import annotations

import json
import os
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Mapping

ENV_PROFILE = "ADS_PROJECT_PROFILE"
SCHEMA_VERSION = 1
REQUIRED_TOP_LEVEL = ("schema_version", "project", "repository", "execution")


class ProjectProfileError(ValueError):
    """Profile is unreadable or violates the generic contract."""


@dataclass(frozen=True)
class ProjectProfile:
    schema_version: int
    project: Mapping[str, Any]
    repository: Mapping[str, Any]
    github_project: Mapping[str, Any] | None
    authority_roles: Mapping[str, str]
    admission_fields: Mapping[str, str]
    execution: Mapping[str, Any]
    roots: Mapping[str, Any]
    validation_profiles: Mapping[str, Any]
    build_profiles: Mapping[str, Any]
    project_assets: Mapping[str, Any]

    @property
    def project_id(self) -> str:
        return str(self.project["id"])

    @property
    def repository_full_name(self) -> str:
        return str(self.repository["full_name"])

    @property
    def default_branch(self) -> str:
        return str(self.repository["default_branch"])

    @property
    def project_number(self) -> int | None:
        if self.github_project is None:
            return None
        value = self.github_project.get("number")
        return int(value) if value is not None else None
    def validation_profile(self, name: str) -> Any:
        value = self.validation_profiles.get(str(name))
        if value in (None, ""):
            raise ProjectProfileError(
                f"validation profile not declared: {name!r}")
        return value

    def build_profile(self, name: str) -> Any:
        value = self.build_profiles.get(str(name))
        if value in (None, ""):
            raise ProjectProfileError(
                f"build profile not declared: {name!r}")
        return value



def _mapping(value: Any, field: str) -> Mapping[str, Any]:
    if not isinstance(value, dict):
        raise ProjectProfileError(f"{field} must be an object")
    return value


def _validate(raw: Mapping[str, Any]) -> ProjectProfile:
    for field in REQUIRED_TOP_LEVEL:
        if field not in raw:
            raise ProjectProfileError(f"missing profile field: {field}")
    if raw["schema_version"] != SCHEMA_VERSION:
        raise ProjectProfileError(
            f"unsupported profile schema_version: {raw['schema_version']!r}")
    project = _mapping(raw["project"], "project")
    repository = _mapping(raw["repository"], "repository")
    execution = _mapping(raw["execution"], "execution")
    if not str(project.get("id") or "").strip():
        raise ProjectProfileError("project.id is required")
    full_name = str(repository.get("full_name") or "").strip()
    if full_name.count("/") != 1 or any(not part for part in full_name.split("/")):
        raise ProjectProfileError("repository.full_name must be owner/name")
    if not str(repository.get("default_branch") or "").strip():
        raise ProjectProfileError("repository.default_branch is required")
    carrier = str(execution.get("carrier_namespace") or "").strip()
    if not carrier or not carrier.replace("_", "").isalnum():
        raise ProjectProfileError("execution.carrier_namespace is invalid")
    github_project = raw.get("github_project")
    if github_project is not None:
        github_project = _mapping(github_project, "github_project")
        if github_project.get("number") is not None and int(github_project["number"]) < 1:
            raise ProjectProfileError("github_project.number must be positive")
    roles = raw.get("authority_roles", {})
    if not isinstance(roles, dict) or any(not str(k).strip() or not isinstance(v, str) or not v.strip() for k, v in roles.items()):
        raise ProjectProfileError("authority_roles must map names to non-empty strings")
    return ProjectProfile(
        schema_version=SCHEMA_VERSION, project=project, repository=repository,
        github_project=github_project, authority_roles=dict(roles),
        admission_fields=dict(raw.get("admission_fields", {})),
        execution=execution, roots=dict(raw.get("roots", {})),
        validation_profiles=dict(raw.get("validation_profiles", {})),
        build_profiles=dict(raw.get("build_profiles", {})),
        project_assets=dict(raw.get("project_assets", {})),
    )


def load_profile(path: str | Path | None = None) -> ProjectProfile:
    candidate = Path(path or os.environ.get(ENV_PROFILE) or ".agents/project-profile.json")
    try:
        raw = json.loads(candidate.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise ProjectProfileError(f"profile unreadable: {candidate}") from exc
    return _validate(_mapping(raw, "profile"))


def validate_profile(path: str | Path | None = None) -> dict[str, Any]:
    profile = load_profile(path)
    return {"ok": True, "schema_version": profile.schema_version,
            "project_id": profile.project_id,
            "repository": profile.repository_full_name,
            "default_branch": profile.default_branch,
            "github_project": profile.project_number,
            "carrier_namespace": profile.execution["carrier_namespace"]}


__all__ = ["ENV_PROFILE", "ProjectProfile", "ProjectProfileError",
           "SCHEMA_VERSION", "load_profile", "validate_profile"]
