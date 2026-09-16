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
_PROFILE_PATH = Path(__file__).resolve().parents[2] / ".agents" / "project-profile.json"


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


__all__ = [
    "DEFAULT_PROJECT_NUMBER", "DEFAULT_REPOSITORY", "ENV_PROJECT_NUMBER",
    "ENV_REPOSITORY", "RepositoryProfile", "project_number", "repository",
    "resolve_profile",
]
