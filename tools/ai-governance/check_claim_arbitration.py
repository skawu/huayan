#!/usr/bin/env python3
"""Claim/Lease arbitration core for the huayan_claim v1 machine comment.

V3-AT02 (#2276): implements the standard Claim/Lease protocol on top of the
Ready Queue Resolver (#2275).  For a single Execution Package, at most one
active executor may hold a valid claim; concurrent claims are arbitrated
deterministically (single deterministic winner, losers fail-closed).

This module is pure logic: it never writes comments, never mutates GitHub,
never creates worktrees/branches, and never starts tasks.  The claim comment is
the execution-lock fact (GitHub remains the only task/lock database); no local
lock DB is created.  Lease expiry only releases eligibility -- it never
authorizes deletion of unknown user data or old remote unique work.

Contract source: #2274 `huayan_claim` v1 block.
"""
import argparse
import json
import sys
from datetime import datetime, timezone

CLAIM_SCHEMA_VERSION = 1
# Canonical result states that end a claim (work exit states).
TERMINAL_RESULTS = {"completed", "partial", "blocked", "needs-decision",
                    "superseded", "deferred"}

CLAIM_FIELDS = {
    "schema_version": int,
    "claim_id": str,
    "agent_id": str,
    "package_id": str,
    "claimed_at": str,   # UTC ISO8601
    "lease_until": str,  # UTC ISO8601
    "remote_main_sha": str,
    "round": int,
}


class ClaimError(Exception):
    """Raised for a malformed / invalid claim (fail-closed)."""


def _parse_utc(value):
    """Parse an ISO8601 UTC timestamp; require a timezone so TTL is well-defined."""
    if not isinstance(value, str) or not value:
        raise ClaimError("timestamp must be a non-empty string")
    try:
        dt = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise ClaimError("invalid ISO8601 timestamp %r: %s" % (value, exc))
    if dt.tzinfo is None:
        raise ClaimError("timestamp %r must carry a timezone" % value)
    return dt


def validate_claim(claim):
    """Fail-closed validation of a huayan_claim comment against the v1 contract."""
    if not isinstance(claim, dict):
        raise ClaimError("claim is not an object")
    if "huayan_claim" in claim:
        claim = claim["huayan_claim"]
    for field, expected in CLAIM_FIELDS.items():
        if field not in claim:
            raise ClaimError("missing required field: %s" % field)
        if not isinstance(claim[field], expected):
            raise ClaimError("field %s has wrong type (expected %s)"
                             % (field, expected.__name__))
    if claim["schema_version"] != CLAIM_SCHEMA_VERSION:
        raise ClaimError("unsupported schema_version %r" % claim["schema_version"])
    if not claim["claim_id"] or not claim["agent_id"] or not claim["package_id"]:
        raise ClaimError("claim_id/agent_id/package_id must be non-empty")
    if len(claim["remote_main_sha"]) != 40:
        raise ClaimError("remote_main_sha must be a 40-char hex SHA")
    if claim["round"] < 1:
        raise ClaimError("round must be a positive integer")
    _parse_utc(claim["claimed_at"])
    _parse_utc(claim["lease_until"])
    return True


def _coerce_now(now):
    """Accept either a datetime or an ISO8601 string for the 'now' reference."""
    if isinstance(now, datetime):
        return now
    return _parse_utc(now)


def is_active(claim, now):
    """A claim is active when its lease has not yet expired."""
    validate_claim(claim)
    claimed_at = _parse_utc(claim["claimed_at"])
    lease_until = _parse_utc(claim["lease_until"])
    if lease_until <= claimed_at:
        raise ClaimError("lease_until must be after claimed_at")
    now_dt = _coerce_now(now)
    if now_dt < claimed_at:
        # Clock-skew guard: a claim claiming to have started in the future is
        # not a valid basis for a lock.
        raise ClaimError("claimed_at is in the future (invalid lock basis)")
    return now_dt <= lease_until


def arbitrate(claims, now):
    """Deterministic arbitration over a list of claims for one package.

    Returns a single winner (dict) or None.  Only active, valid claims
    participate.  Among active claims the deterministic winner is the one with
    the earliest claimed_at; ties broken by lexicographically smallest
    claim_id, then agent_id.  Losers are excluded (fail-closed).
    """
    active = []
    for claim in claims:
        try:
            if is_active(claim, now):
                active.append(claim)
        except ClaimError:
            # Invalid / expired / future claims never win.
            continue
    if not active:
        return None
    # Deterministic: earliest claimed_at, then smallest claim_id, then agent_id.
    active.sort(key=lambda c: (
        c["claimed_at"],
        c["claim_id"],
        c["agent_id"],
    ))
    return active[0]


def can_takeover(claim, now):
    """Expired claim may be reclaimed by a new executor.

    Takeover must rebuild from GitHub remote facts + a fresh disposable
    worktree; this helper only asserts eligibility (no active claim, lease
    expired).  It never reuses an old local branch/worktree.
    """
    validate_claim(claim)
    lease_until = _parse_utc(claim["lease_until"])
    return _coerce_now(now) > lease_until


def resolve_claim_state(claim, result_state, now=None):
    """Return the claim-termination semantics for a canonical result state.

    Terminal result states end the claim.  Non-terminal runtime states
    (e.g. 'executing') do not end it.
    """
    validate_claim(claim)
    if result_state not in TERMINAL_RESULTS:
        return {"claim_id": claim["claim_id"], "terminate": False,
                "reason": "non-terminal result state %r" % result_state}
    return {"claim_id": claim["claim_id"], "terminate": True,
            "reason": "terminal result state %r" % result_state}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--claims", default="-",
                        help="Path to JSON array of claims, or '-' for stdin")
    parser.add_argument("--now", default=None,
                        help="Current UTC ISO8601 for arbitration (default: now)")
    parser.add_argument("--package", default=None,
                        help="Restrict arbitration to one package_id")
    parser.add_argument("--dry-run", action="store_true", default=True,
                        help="Read-only; never writes any state")
    args = parser.parse_args(argv)

    raw = sys.stdin.read() if args.claims == "-" else open(args.claims, encoding="utf-8").read()
    claims = json.loads(raw)
    now = _parse_utc(args.now) if args.now else datetime.now(timezone.utc)

    if args.package:
        claims = [c for c in claims
                  if (c.get("huayan_claim", c).get("package_id") == args.package)]

    winner = arbitrate(claims, now)
    result = {
        "tool": "check_claim_arbitration",
        "schema_version": CLAIM_SCHEMA_VERSION,
        "dry_run": True,
        "now": now.isoformat(),
        "winner": winner["claim_id"] if winner else None,
        "note": "read-only arbitration; no comment/worktree/task performed",
    }
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
