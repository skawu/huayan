#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- Claim v2 (the ONE execution-occupancy fact, #2443 §B).

#2446: a Claim comment is append-only and MUST bind ``package_id +
dispatch_id + agent_id + lease``.  The canonical Claim fields:

    schema_version=2, claim_id, issue, package_id, dispatch_id, agent_id,
    claimed_at, lease_until, round, start_sha

- fresh start_sha     = actual remote main at claim time;
- correction start_sha = Owner Control correction.reviewed_head;
- resume/reclaim      = reuse the ORIGINAL start_sha (same dispatch_id);
- the live branch/PR head must equal-or-descend-from start_sha, otherwise the
  resolver BLOCKs HEAD_PROVENANCE.

No Developer Runtime carrier exists in v2; the Claim is the ONLY execution
occupancy record.  Claim writes are append-only comments; arbitration and
read-back are exact (mirroring the v1 canonical Claim/Lease comment).
"""
from __future__ import annotations

import hashlib
import json
import re
import uuid
from dataclasses import dataclass
from typing import Any, Dict, List, Optional

SCHEMA_VERSION = 2
CLAIM_MARKER = "huayan-claim"

REQUIRED_KEYS = (
    "schema_version", "claim_id", "issue", "package_id", "dispatch_id",
    "agent_id", "claimed_at", "lease_until", "round", "start_sha",
)

# 40-hex SHA-256 commit id.
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class ClaimV2Error(Exception):
    pass


@dataclass(frozen=True)
class ClaimRecord:
    schema_version: int
    claim_id: str
    issue: int
    package_id: str
    dispatch_id: str
    agent_id: str
    claimed_at: str
    lease_until: str
    round: int
    start_sha: str
    body_fingerprint: str

    def as_dict(self) -> Dict[str, Any]:
        return {
            "schema_version": self.schema_version,
            "claim_id": self.claim_id,
            "issue": self.issue,
            "package_id": self.package_id,
            "dispatch_id": self.dispatch_id,
            "agent_id": self.agent_id,
            "claimed_at": self.claimed_at,
            "lease_until": self.lease_until,
            "round": self.round,
            "start_sha": self.start_sha,
        }


def claim_fingerprint(claim: Dict[str, Any]) -> str:
    canonical = json.dumps(claim, sort_keys=True, ensure_ascii=False,
                           separators=(",", ":"))
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def _parse_claim_block(body: str):
    """Yield the inner JSON object of every canonical Claim v2 comment block.

    Balanced-brace aware (nested objects must not truncate the payload).
    """
    body = body or ""
    idx = 0
    marker = "<!-- huayan-claim:v2 -->"
    while True:
        start = body.find(marker, idx)
        if start < 0:
            break
        fence = body.find("```", start)
        open_brace = body.find("{", fence) if fence >= 0 else -1
        if open_brace < 0:
            idx = (start + len(marker)) if start >= 0 else (idx + 1)
            continue
        depth = 0
        i = open_brace
        in_str = False
        esc = False
        while i < len(body):
            ch = body[i]
            if in_str:
                if esc:
                    esc = False
                elif ch == "\\":
                    esc = True
                elif ch == '"':
                    in_str = False
            else:
                if ch == '"':
                    in_str = True
                elif ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
                    if depth == 0:
                        try:
                            yield json.loads(body[open_brace:i + 1])
                        except json.JSONDecodeError:
                            pass
                        break
            i += 1
        idx = open_brace + 1


def _validate(raw: Any) -> Optional[str]:
    if not isinstance(raw, dict):
        return "claim payload is not an object"
    if raw.get("schema_version") != SCHEMA_VERSION:
        return "schema_version must be %d" % SCHEMA_VERSION
    for key in REQUIRED_KEYS:
        if key not in raw:
            return "required claim key missing: %r" % key
    if not isinstance(raw.get("issue"), int) or raw["issue"] <= 0:
        return "issue must be a positive integer"
    if not isinstance(raw.get("round"), int) or raw["round"] < 1:
        return "round must be an integer >= 1"
    if not _SHA_RE.fullmatch(str(raw.get("start_sha") or "")):
        return "start_sha must be 40 hex"
    for k in ("package_id", "dispatch_id", "agent_id", "claim_id"):
        if not isinstance(raw.get(k), str) or not raw[k].strip():
            return "%s must be a non-empty string" % k
    return None


def parse_claims(body: str) -> List[ClaimRecord]:
    """Parse all canonical Claim v2 records in an Issue (append-only, newest last)."""
    records = []
    for raw in _parse_claim_block(body):
        err = _validate(raw)
        if err:
            continue  # malformed historical claim is not a current authority
        records.append(ClaimRecord(
            schema_version=SCHEMA_VERSION,
            claim_id=raw["claim_id"], issue=raw["issue"],
            package_id=raw["package_id"], dispatch_id=raw["dispatch_id"],
            agent_id=raw["agent_id"], claimed_at=raw["claimed_at"],
            lease_until=raw["lease_until"], round=raw["round"],
            start_sha=raw["start_sha"],
            body_fingerprint=claim_fingerprint(raw)))
    return records


def parse_claim_comment(body: str) -> Optional[ClaimRecord]:
    """Parse exactly one Claim record from a single comment body."""
    records = parse_claims(body)
    if len(records) != 1:
        return None
    return records[0]


def new_claim_id() -> str:
    return uuid.uuid4().hex


def build_claim_comment(*, claim_id, issue, package_id, dispatch_id, agent_id,
                        claimed_at, lease_until, round_, start_sha) -> str:
    """Render a canonical Claim v2 comment body (append-only write payload)."""
    payload = {
        "schema_version": SCHEMA_VERSION,
        "claim_id": claim_id,
        "issue": int(issue),
        "package_id": package_id,
        "dispatch_id": dispatch_id,
        "agent_id": agent_id,
        "claimed_at": claimed_at,
        "lease_until": lease_until,
        "round": int(round_),
        "start_sha": start_sha,
    }
    return ("<!-- huayan-claim:v2 -->\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


# --------------------------------------------------------------------------- #
# Occupancy + provenance helpers (used by resolver v2)
# --------------------------------------------------------------------------- #

def occupancy(claims: List[ClaimRecord], agent_id: str, package_id: str,
              dispatch_id: str, now_iso: str) -> str:
    """Classify Claim occupancy for the current dispatch: free|own|other|reclaimable.

    Only claims bound to the CURRENT dispatch_id + package_id count.  A lease
    that has expired is ``reclaimable`` (the start_sha/head provenance of the
    stale claim is still usable for resume); a live claim by ``agent_id`` is
    'own'; a live claim by another agent is 'other'; no claim => 'free'.
    """
    relevant = [c for c in claims
                if c.package_id == package_id and c.dispatch_id == dispatch_id]
    if not relevant:
        return "free"
    latest = relevant[-1]
    if latest.lease_until and latest.lease_until < now_iso:
        return "reclaimable"
    if latest.agent_id == agent_id:
        return "own"
    return "other"


def head_descends_from(head_sha: str, start_sha: str,
                       ancestors: Dict[str, List[str]]) -> bool:
    """True when ``head_sha`` equals ``start_sha`` or is a descendant of it.

    ``ancestors`` maps a commit sha -> list of its parent shas (BFS from the
    live head).  A force-rewritten / non-ancestor head returns False.
    """
    if head_sha == start_sha:
        return True
    seen = {head_sha}
    queue = [head_sha]
    while queue:
        cur = queue.pop(0)
        for parent in ancestors.get(cur, []):
            if parent == start_sha:
                return True
            if parent not in seen:
                seen.add(parent)
                queue.append(parent)
    return False
