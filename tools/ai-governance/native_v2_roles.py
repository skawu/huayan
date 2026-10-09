#!/usr/bin/env python3
"""Static task ownership + action Authority compatibility seam (#2945).

Canonical Role semantics come from ``agent_governance.roles``.  This module
preserves the existing Native-v2 ownership API shape for callers, but values are
always canonical Profile IDs.  Legacy Issue fields/aliases are accepted only as
read-old compatibility input and are normalized immediately.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import roles as role_api

OWNERSHIP_FIELDS = ("primary_responsible_role", "execution_role",
                    "acceptance_role")

ACTION_OWNERSHIP_FIELD: dict[str, str] = {
    "review": "primary_responsible_role",
    "decision": "primary_responsible_role",
    "correction": "primary_responsible_role",
    "cancel": "primary_responsible_role",
    "supersede": "primary_responsible_role",
    "acceptance": "acceptance_role",
    "merge": "primary_responsible_role",
    "claim": "execution_role",
    "implement": "execution_role",
}

_PROFILE_TOKEN_RE = re.compile(
    r"\b(?:OWNER|EXECUTOR)\.[A-Z][A-Z0-9._-]*\b|\bHR-[A-Z0-9-]+\b"
)

_LINES: dict[str, tuple[re.Pattern[str], ...]] = {
    "primary_responsible_role": (
        re.compile(r"^Accountable\s+Owner\s+Profile\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
        re.compile(r"^Primary\s+Responsible\s+Role\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
    ),
    "execution_role": (
        re.compile(r"^Executor\s+Profile\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
        re.compile(r"^Execution\s+Role\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
    ),
    "acceptance_role": (
        re.compile(r"^Acceptance\s+Owner\s+Profile\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
        re.compile(r"^Acceptance\s+Role\s*[:：]\s*(.+?)\s*$",
                   re.IGNORECASE | re.MULTILINE),
    ),
}

_EXPECTED_FAMILY = {
    "primary_responsible_role": "owner",
    "execution_role": "executor",
    "acceptance_role": "owner",
}


class RoleAuthorityError(RuntimeError):
    pass


def _normalize_profile(raw: str, *, expected_family: str) -> str | None:
    tokens = _PROFILE_TOKEN_RE.findall(str(raw or ""))
    if not tokens:
        return None
    if len(set(tokens)) != 1:
        raise RoleAuthorityError(
            f"ownership field must identify exactly one role profile, got {tokens!r}"
        )
    try:
        model = role_api.load_role_model()
        profile_id = role_api.normalize_role_id(tokens[0], model=model)
        family = role_api.role_family(profile_id, model=model)
        if family != expected_family:
            raise RoleAuthorityError(
                f"ownership profile {profile_id!r} has family {family!r}, expected {expected_family!r}"
            )
        if not role_api.is_enabled_profile(profile_id, model=model):
            raise RoleAuthorityError(
                f"ownership profile disabled by Project Role Manifest: {profile_id}"
            )
        return profile_id
    except role_api.RoleModelError as exc:
        raise RoleAuthorityError(str(exc)) from exc


def parse_static_ownership(issue_body: str) -> dict[str, str | None]:
    """Parse all recognized ownership variants and return canonical IDs only.

    Every canonical and legacy field variant is inspected. If multiple lines are
    present they must all normalize to the same canonical Profile. A conflicting
    second line, unknown HR-* token, wrong family, disabled Profile or duplicate
    contradictory value fails closed instead of being hidden by field priority.
    """
    body = str(issue_body or "")
    out: dict[str, str | None] = {}
    for field, patterns in _LINES.items():
        normalized_values: list[str] = []
        saw_recognized_line = False
        for pattern in patterns:
            for match in pattern.finditer(body):
                saw_recognized_line = True
                normalized = _normalize_profile(
                    match.group(1), expected_family=_EXPECTED_FAMILY[field]
                )
                if normalized is None:
                    raise RoleAuthorityError(
                        f"recognized ownership field {field!r} does not contain a valid role profile"
                    )
                normalized_values.append(normalized)
        if not saw_recognized_line:
            out[field] = None
            continue
        unique = set(normalized_values)
        if len(unique) != 1:
            raise RoleAuthorityError(
                f"conflicting ownership metadata for {field!r}: {normalized_values!r}"
            )
        out[field] = normalized_values[0]
    return out


def _canonical_or_none(role: Any, *, expected_family: str | None = None) -> str | None:
    if not isinstance(role, str) or not role.strip():
        return None
    try:
        model = role_api.load_role_model()
        profile = role_api.normalize_role_id(role, model=model)
        if expected_family and role_api.role_family(profile, model=model) != expected_family:
            return None
        if not role_api.is_enabled_profile(profile, model=model):
            return None
        return profile
    except role_api.RoleModelError:
        return None


def action_authorized(role: str, action: str,
                      task_ownership: dict[str, Any]) -> bool:
    field = ACTION_OWNERSHIP_FIELD.get(str(action or ""))
    if not field:
        return False
    expected_family = _EXPECTED_FAMILY[field]
    invoked = _canonical_or_none(role, expected_family=expected_family)
    owner = _canonical_or_none(
        (task_ownership or {}).get(field), expected_family=expected_family
    )
    return bool(invoked and owner and invoked == owner)


def required_owner(action: str) -> str | None:
    return ACTION_OWNERSHIP_FIELD.get(str(action or ""))


NA_AUTHORITY_FIELDS = ("primary_responsible_role", "acceptance_role")


def authority_index(*, dispositions=(), decisions=()) -> dict[str, dict]:
    index: dict[str, dict] = {}
    for items, key, role_key, kind in (
            (dispositions, "disposition_id", "owner_role", "owner-disposition"),
            (decisions, "decision_id", "acceptance_role", "acceptance")):
        for item in items or ():
            if not isinstance(item, dict) or not str(item.get(key) or ""):
                continue
            normalized = _canonical_or_none(item.get(role_key), expected_family="owner")
            if normalized is None:
                continue
            index[str(item[key])] = {
                "authority_id": str(item[key]),
                "kind": kind,
                "issue": item.get("issue"),
                "role": normalized,
            }
    return index


def resolve_na_authority(requirements, authority_facts, *, ownership,
                         issue: int) -> dict[str, dict]:
    owners = {
        _canonical_or_none((ownership or {}).get(field), expected_family="owner")
        for field in NA_AUTHORITY_FIELDS
    } - {None}
    resolved: dict[str, dict] = {}
    for entry in requirements or ():
        if not (entry or {}).get("waiver"):
            continue
        ref = str(entry["waiver"].get("authority_ref") or "")
        fact = (authority_facts or {}).get(ref)
        fact_role = _canonical_or_none(
            (fact or {}).get("role") if isinstance(fact, dict) else None,
            expected_family="owner",
        )
        if (isinstance(fact, dict) and fact.get("issue") == issue
                and fact_role in owners):
            resolved[str(entry.get("evidence_id") or "")] = {
                "authority_id": ref,
                "authority_kind": fact.get("kind"),
                "authority_role": fact_role,
                "issue": issue,
            }
    return resolved


def verify_na_authority(requirements, recorded, authority_facts, *, ownership,
                        issue: int) -> tuple[bool, str]:
    expected = resolve_na_authority(requirements, authority_facts,
                                    ownership=ownership, issue=issue)
    for evidence_id, fact in (recorded or {}).items():
        if expected.get(evidence_id) != dict(fact or {}):
            return False, f"N/A waiver {evidence_id!r} lacks canonical authority"
    return True, ""


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue-body-file", required=True)
    args = parser.parse_args(argv)
    body = Path(args.issue_body_file).read_text(encoding="utf-8")
    try:
        value = parse_static_ownership(body)
    except RoleAuthorityError as exc:
        print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False))
        return 1
    print(json.dumps(value, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())