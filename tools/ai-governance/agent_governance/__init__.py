"""Shared Huayan AI-governance validation primitives."""

from .diagnostics import Diagnostic, Reporter
from .registry import (
    PHASE_ENUM,
    Registry,
    RegistryError,
    ScopeResolution,
    resolve_instruction_scopes,
    validate_path_pattern,
    path_pattern_matches,
)

__all__ = [
    "Diagnostic",
    "PHASE_ENUM",
    "Reporter",
    "Registry",
    "RegistryError",
    "ScopeResolution",
    "resolve_instruction_scopes",
    "validate_path_pattern",
    "path_pattern_matches",
]
