#!/usr/bin/env python3
"""Backward-compatible identity facade backed by the generic Project Profile.

The public RepositoryProfile shape remains stable for existing Owner/Store
consumers, while the values now come from the project's profile contract.
This module owns no lifecycle, resolver, queue, or admission behavior.
"""
from __future__ import annotations

import os
from pathlib import Path
from typing import NamedTuple

from agent_governance.project_profile import ProjectProfileError, load_profile

ENV_REPOSITORY = "HUAYAN_REPOSITORY"
ENV_PROJECT_NUMBER = "HUAYAN_PROJECT_NUMBER"
DEFAULT_REPOSITORY = "skawu/huayan"
DEFAULT_PROJECT_NUMBER = 2
# 本文件位于 tools/ai-governance/agent_governance/ ⇒ parents[3] 才是仓库根
# （原 parents[2] 指向 <repo>/tools，导致 15 个既有测试在收集期报
#  "generic project profile unavailable"；D102-b=A 折叠切片时的整合修复）。
_PROFILE_PATH = Path(__file__).resolve().parents[3] / ".agents" / "project-profile.json"


class RepositoryProfile(NamedTuple):
    """Resolved repository identity and optional Project identity."""

    repository: str
    project_number: int | None

    @property
    def owner(self) -> str:
        return self.repository.split("/", 1)[0]

    @property
    def name(self) -> str:
        return self.repository.split("/", 1)[1]

    @property
    def owner_repo(self) -> tuple[str, str]:
        owner, _, name = self.repository.partition("/")
        return owner, name


def _validate(repository: str) -> str:
    value = str(repository or "").strip()
    if value.count("/") != 1 or any(not part for part in value.split("/")):
        raise ValueError(
            f"repository identity must be 'owner/name': {repository!r}")
    return value


def _profile_identity() -> tuple[str, int | None]:
    try:
        profile = load_profile(_PROFILE_PATH)
    except ProjectProfileError as exc:
        raise ValueError(f"generic project profile unavailable: {_PROFILE_PATH}") from exc
    return profile.repository_full_name, profile.project_number


def resolve_profile(*, repository: str | None = None,
                    project_number: int | None = None) -> RepositoryProfile:
    """Resolve explicit test/injection values, then env, then Project Profile."""
    profile_repo, profile_number = _profile_identity()
    repo = repository if repository is not None else (
        os.environ.get(ENV_REPOSITORY) or profile_repo)
    number = project_number
    if number is None:
        raw = os.environ.get(ENV_PROJECT_NUMBER)
        number = int(raw) if raw and str(raw).strip().isdigit() else profile_number
    return RepositoryProfile(repository=_validate(repo), project_number=number)


def repository() -> str:
    """Full name of the active repository from the Project Profile."""
    return resolve_profile().repository


def project_number() -> int | None:
    """Optional native Project number from the active Project Profile."""
    return resolve_profile().project_number


def execution_carrier_keys() -> tuple[str, ...]:
    """Return canonical and read-only compatibility carrier keys for the profile."""
    profile = load_profile(_PROFILE_PATH)
    execution = profile.execution
    canonical = str(execution.get("canonical_key")
                    or execution.get("carrier_namespace") or "").strip()
    aliases = execution.get("read_compatibility_aliases", ())
    if not isinstance(aliases, list | tuple):
        raise ValueError("execution.read_compatibility_aliases must be a list")
    keys = [canonical, *(str(item).strip() for item in aliases)]
    result = tuple(dict.fromkeys(key for key in keys if key))
    if not result:
        raise ValueError("execution carrier keys are empty")
    return result

def execution_carrier_marker() -> str:
    """Return the canonical HTML carrier marker from the active profile."""
    profile = load_profile(_PROFILE_PATH)
    marker = str(profile.execution.get("canonical_marker") or "").strip()
    if marker:
        return "<!-- " + marker + " -->"
    return "<!-- " + execution_carrier_keys()[0].replace("_", "-") + ":v1 -->"

def project_admission_required() -> bool:
    """Whether this project's Profile requires native Project admission."""
    profile = load_profile(_PROFILE_PATH)
    project = profile.github_project
    if project is None:
        return False
    return bool(project.get("required", project.get("number") is not None))


__all__ = [
    "DEFAULT_PROJECT_NUMBER", "DEFAULT_REPOSITORY", "ENV_PROJECT_NUMBER",
    "ENV_REPOSITORY", "RepositoryProfile", "project_number", "repository",
    "resolve_profile", "execution_carrier_keys", "execution_carrier_marker", "project_admission_required",
]
