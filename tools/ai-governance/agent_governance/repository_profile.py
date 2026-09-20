#!/usr/bin/env python3
"""Repository/project identity profile (V3-REF R2 / #2687).

The Store boundary takes repository identity as an explicit constructor input and
embeds no Huayan constant.  Production consumers still need *one* place that
answers "which repository/project is this execution bound to?" without each
consumer carrying its own literal.

This module is that single place.  Consumers resolve identity here instead of
hard-coding ``"skawu/huayan"``; an execution environment may override it via the
documented environment inputs, and tests inject their own profile.

Scope discipline (do not widen):
  * This is a *profile*, not a second fact Store and not a policy engine.
  * It resolves identity only -- no lifecycle, no resolver, no admission rules.
  * Legacy read-only CLIs may keep an argparse default; the prohibition is on
    *canonical Store / production consumer* hard-codes.
"""
from __future__ import annotations

import os
from typing import NamedTuple

#: Environment override for the repository full name (``owner/name``).
ENV_REPOSITORY = "HUAYAN_REPOSITORY"
#: Environment override for the native Project (v2) number in that repository.
ENV_PROJECT_NUMBER = "HUAYAN_PROJECT_NUMBER"

#: The Huayan execution profile's default identity.  This is the ONLY literal
#: that names the repository inside the governance tree; every production
#: consumer resolves through this module instead of repeating it.
DEFAULT_REPOSITORY = "skawu/huayan"
DEFAULT_PROJECT_NUMBER = 2


class RepositoryProfile(NamedTuple):
    """Resolved repository + Project identity for one execution."""

    repository: str
    project_number: int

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


def resolve_profile(*, repository: str | None = None,
                    project_number: int | None = None) -> RepositoryProfile:
    """Resolve the active profile: explicit args > environment > default."""
    repo = repository
    if repo is None:
        repo = os.environ.get(ENV_REPOSITORY) or DEFAULT_REPOSITORY
    number = project_number
    if number is None:
        raw = os.environ.get(ENV_PROJECT_NUMBER)
        number = int(raw) if raw and str(raw).strip().isdigit() \
            else DEFAULT_PROJECT_NUMBER
    return RepositoryProfile(repository=_validate(repo),
                             project_number=int(number))


def repository() -> str:
    """Full name of the active repository (``owner/name``)."""
    return resolve_profile().repository


def project_number() -> int:
    """Native Project (v2) number for the active profile."""
    return resolve_profile().project_number


__all__ = [
    "DEFAULT_PROJECT_NUMBER",
    "DEFAULT_REPOSITORY",
    "ENV_PROJECT_NUMBER",
    "ENV_REPOSITORY",
    "RepositoryProfile",
    "project_number",
    "repository",
    "resolve_profile",
]
