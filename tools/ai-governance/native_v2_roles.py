#!/usr/bin/env python3
"""Static task ownership + action Authority (RB-04, #2577 packet).

Ownership is a STATIC Issue-contract fact, never inferred from lifecycle
state, PR state or Developer agent_id. ``action_authorized`` compares the
invoked role to the ACTION-SPECIFIC owner field; "some owner exists" is never
sufficient. Developer agent_id/profile is capability identity only.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

#: Canonical #2434-line ownership fields parsed from the Issue body.
OWNERSHIP_FIELDS = ("primary_responsible_role", "execution_role",
                    "acceptance_role")

#: action -> the governing ownership field (frozen Authority matrix).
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

#: F28 (#2812): HR-06 is a machine-accepted Owner role (IA/UX/UI + Experience
#: Acceptance).  It is an outcome-accountable Owner, NOT an advisory role, and it
#: never inherits HR-05 release Acceptance: the release Acceptance authority stays
#: with the field owner (``acceptance_role``), so a task that keeps
#: ``Acceptance Role: HR-05`` cannot be released-accepted by HR-06.
_ROLE_CODE_RE = re.compile(r"HR-(?:0[0-6]|DEV-01)")

_LINES = {
    "primary_responsible_role": re.compile(
        r"^Primary\s+Responsible\s+Role\s*[:：]\s*(.+?)\s*$",
        re.IGNORECASE | re.MULTILINE),
    "execution_role": re.compile(
        r"^Execution\s+Role\s*[:：]\s*(.+?)\s*$",
        re.IGNORECASE | re.MULTILINE),
    "acceptance_role": re.compile(
        r"^Acceptance\s+Role\s*[:：]\s*(.+?)\s*$",
        re.IGNORECASE | re.MULTILINE),
}


class RoleAuthorityError(RuntimeError):
    pass


def parse_static_ownership(issue_body: str) -> dict[str, str | None]:
    """Parse the static ownership fields; only canonical role codes count.

    Free-text or missing values project as None so that authorization fails
    closed instead of trusting an ambiguous owner.
    """
    out: dict[str, str | None] = {}
    for field, pattern in _LINES.items():
        match = pattern.search(str(issue_body or ""))
        if not match:
            out[field] = None
            continue
        codes = _ROLE_CODE_RE.findall(match.group(1))
        out[field] = codes[0] if codes else None
    return out


def action_authorized(role: str, action: str,
                      task_ownership: dict[str, Any]) -> bool:
    """True ONLY when the invoked role owns the action-specific field.

    Fail-closed: unknown action, unknown role, or missing/mismatched field
    all deny. There is no "any owner present" shortcut.
    """
    field = ACTION_OWNERSHIP_FIELD.get(str(action or ""))
    if not field:
        return False
    owner = (task_ownership or {}).get(field)
    return bool(owner) and str(owner) == str(role or "")


def required_owner(action: str) -> str | None:
    """The ownership field that must own ``action`` (for diagnostics)."""
    return ACTION_OWNERSHIP_FIELD.get(str(action or ""))


# --------------------------------------------------------------------------- #
# #2686 / #2674 R2: an N/A waiver of required evidence is an AUTHORITY fact, not
# a Developer string.  The authority layer indexes the EXISTING canonical
# Owner/Acceptance carriers and resolves a waiver reference against the task's
# own static ownership roles — so the domain evaluator needs no role allow-list
# and no project role ID is embedded in the domain contract.
# --------------------------------------------------------------------------- #
#: Static Issue facts whose role may waive a required evidence item.
NA_AUTHORITY_FIELDS = ("primary_responsible_role", "acceptance_role")


def authority_index(*, dispositions=(), decisions=()) -> dict[str, dict]:
    """Index EXISTING canonical authority carriers by their stable id."""
    index: dict[str, dict] = {}
    for items, key, role_key, kind in (
            (dispositions, "disposition_id", "owner_role", "owner-disposition"),
            (decisions, "decision_id", "acceptance_role", "acceptance")):
        for item in items or ():
            if isinstance(item, dict) and str(item.get(key) or ""):
                index[str(item[key])] = {"authority_id": str(item[key]),
                                         "kind": kind, "issue": item.get("issue"),
                                         "role": str(item.get(role_key) or "")}
    return index


def resolve_na_authority(requirements, authority_facts, *, ownership,
                         issue: int) -> dict[str, dict]:
    """Resolve waivers to traced authority facts; unresolved ones vanish.

    A waiver counts ONLY when its ``authority_ref`` names an existing canonical
    authority fact carrying one of the task's own ownership roles.
    """
    owners = {str((ownership or {}).get(f) or "")
              for f in NA_AUTHORITY_FIELDS} - {""}
    resolved: dict[str, dict] = {}
    for entry in requirements or ():
        if not (entry or {}).get("waiver"):
            continue
        ref = str(entry["waiver"].get("authority_ref") or "")
        fact = (authority_facts or {}).get(ref)
        if isinstance(fact, dict) and fact.get("issue") == issue \
                and str(fact.get("role") or "") in owners:
            resolved[str(entry.get("evidence_id") or "")] = {
                "authority_id": ref, "authority_kind": fact.get("kind"),
                "authority_role": fact.get("role"), "issue": issue}
    return resolved


def verify_na_authority(requirements, recorded, authority_facts, *, ownership,
                        issue: int) -> tuple[bool, str]:
    """True ONLY when every recorded N/A waiver is backed by canonical facts."""
    expected = resolve_na_authority(requirements, authority_facts,
                                    ownership=ownership, issue=issue)
    for eid, fact in (recorded or {}).items():
        if expected.get(eid) != dict(fact or {}):
            return False, f"N/A waiver {eid!r} lacks canonical authority"
    return True, ""


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue-body-file", required=True)
    args = p.parse_args(argv)
    body = Path(args.issue_body_file).read_text(encoding="utf-8")
    print(json.dumps(parse_static_ownership(body), ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
