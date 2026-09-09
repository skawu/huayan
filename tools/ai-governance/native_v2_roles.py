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

# #2434 canonical project roles: HR-00 Human Owner, HR-01..HR-06 AI Owners,
# HR-DEV-01 Developer executor.  Historical HR-01/HR-02 display names do not
# affect the stable role codes.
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
