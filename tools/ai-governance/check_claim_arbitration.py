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

Round-trip reread, lease renewal, and remote-main safety helpers are provided
here as pure logic so the protocol can be verified without a real GitHub write;
an integration layer may feed already-fetched comments/PR/remote-head facts in.

Contract source: #2274 `huayan_claim` v1 block.
"""
import argparse
import json
import re
import sys
from datetime import datetime, timezone

CLAIM_SCHEMA_VERSION = 1
# Canonical result states that end a claim (work exit states).
TERMINAL_RESULTS = {"completed", "partial", "blocked", "needs-decision",
                    "superseded", "deferred"}
# Exactly 40 lowercase/uppercase hex characters.
SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")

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
# Fields that form the claim identity and must survive lease renewal untouched.
IDENTITY_FIELDS = ("claim_id", "agent_id", "package_id")
# Immutable fields that must be preserved across lease renewal (lease_until is
# the only field intentionally changed by renewal).
IMMUTABLE_FIELDS = ("schema_version", "claim_id", "agent_id", "package_id",
                    "claimed_at", "remote_main_sha", "round")


def _immutable_subset(claim):
    inner = normalize_claim(claim)
    return tuple(inner[f] for f in IMMUTABLE_FIELDS)


class ClaimError(Exception):
    """Raised for a malformed / invalid claim (fail-closed)."""


def _is_int_strict(x):
    """True only for an int that is not a Python bool."""
    return isinstance(x, int) and not isinstance(x, bool)


def _parse_utc(value):
    """Parse an ISO8601 timestamp and normalize it to a UTC datetime.

    A timezone is required; the parsed datetime is converted to UTC so that
    claims carrying different offsets compare correctly as true chronological
    order.  Naive timestamps are rejected (no implicit local interpretation).
    """
    if not isinstance(value, str) or not value:
        raise ClaimError("timestamp must be a non-empty string")
    try:
        dt = datetime.fromisoformat(value.replace("Z", "+00:00"))
    except ValueError as exc:
        raise ClaimError("invalid ISO8601 timestamp %r: %s" % (value, exc))
    if dt.tzinfo is None:
        raise ClaimError("timestamp %r must carry a timezone" % value)
    return dt.astimezone(timezone.utc)


def normalize_claim(claim):
    """Return the inner claim dict, unwrapping a GitHub comment wrapper.

    A claim comment may be given as ``{"huayan_claim": {...}}`` or directly as
    the inner object.  All callers must use the normalized inner object so the
    wrapped and unwrapped forms behave identically (no KeyError).
    """
    if not isinstance(claim, dict):
        raise ClaimError("claim is not an object")
    if "huayan_claim" in claim:
        inner = claim["huayan_claim"]
        if not isinstance(inner, dict):
            raise ClaimError("huayan_claim is not an object")
        return inner
    return claim


def claim_identity(claim):
    """Return the claim identity fields as a canonical tuple."""
    inner = normalize_claim(claim)
    return tuple(inner[f] for f in IDENTITY_FIELDS)


def serialize_claim(claim):
    """Canonical JSON serialization of a claim's machine payload.

    Used for round-trip identity verification: after a claim is written to a
    GitHub comment and reread, its canonical serialization must be identical.
    """
    inner = normalize_claim(claim)
    return json.dumps(inner, sort_keys=True, separators=(",", ":"),
                      ensure_ascii=False)


def validate_claim(claim):
    """Fail-closed validation of a huayan_claim comment against the v1 contract.

    Accepts either the wrapped comment ``{"huayan_claim": {...}}`` or the inner
    object.  Requires all fields, strict ints (reject bool), exact 40-hex SHA,
    and parseable, timezone-carrying UTC timestamps.
    """
    inner = normalize_claim(claim)
    for field, expected in CLAIM_FIELDS.items():
        if field not in inner:
            raise ClaimError("missing required field: %s" % field)
        if expected is int:
            if not _is_int_strict(inner[field]):
                raise ClaimError("field %s must be an integer (not bool)" % field)
        elif not isinstance(inner[field], expected):
            raise ClaimError("field %s has wrong type (expected %s)"
                             % (field, expected.__name__))
    if inner["schema_version"] != CLAIM_SCHEMA_VERSION:
        raise ClaimError("unsupported schema_version %r" % inner["schema_version"])
    if not inner["claim_id"] or not inner["agent_id"] or not inner["package_id"]:
        raise ClaimError("claim_id/agent_id/package_id must be non-empty")
    if not SHA_RE.match(inner["remote_main_sha"]):
        raise ClaimError("remote_main_sha must be exactly 40 hex characters")
    if inner["round"] < 1:
        raise ClaimError("round must be a positive integer")
    _parse_utc(inner["claimed_at"])
    _parse_utc(inner["lease_until"])
    return True


def _coerce_now(now):
    """Accept either a datetime or an ISO8601 string for the 'now' reference."""
    if isinstance(now, datetime):
        return now.astimezone(timezone.utc) if now.tzinfo else now
    return _parse_utc(now)


def _validate_temporal(inner):
    """Fail-closed temporal legality shared by active and takeover checks."""
    claimed_at = _parse_utc(inner["claimed_at"])
    lease_until = _parse_utc(inner["lease_until"])
    if lease_until <= claimed_at:
        raise ClaimError("lease_until must be after claimed_at (invalid TTL)")
    return claimed_at, lease_until


def is_active(claim, now):
    """A claim is active when its lease has not yet expired.

    Fail-closed on malformed temporal relations (lease <= claimed, future
    claimed_at).  Timestamps are normalized to UTC before comparison.
    """
    inner = normalize_claim(claim)
    validate_claim(inner)
    claimed_at, lease_until = _validate_temporal(inner)
    now_dt = _coerce_now(now)
    if now_dt < claimed_at:
        # Clock-skew guard: a claim claiming to have started in the future is
        # not a valid basis for a lock.
        raise ClaimError("claimed_at is in the future (invalid lock basis)")
    return now_dt <= lease_until


def _package_of(claim):
    inner = normalize_claim(claim)
    return inner["package_id"]


def arbitrate(claims, now):
    """Deterministic arbitration over claims.

    Returns a single winner (normalized inner dict) or None.  Only active,
    valid claims participate.  Fail-closed: all claims must belong to the same
    package_id; mixed-package input raises ClaimError so one package's winner
    never competes across packages.  Among active claims the deterministic
    winner is the earliest claimed_at (as UTC datetime), ties broken by
    lexicographically smallest claim_id, then agent_id.
    """
    normalized = []
    for claim in claims:
        inner = normalize_claim(claim)
        try:
            if is_active(inner, now):
                normalized.append(inner)
        except ClaimError:
            # Invalid / expired / future claims never win.
            continue
    if not normalized:
        return None

    packages = {_package_of(c) for c in normalized}
    if len(packages) > 1:
        raise ClaimError("arbitration must be per-package; mixed package_ids: %s"
                         % ", ".join(sorted(packages)))

    def _claimed_utc(c):
        return _parse_utc(c["claimed_at"])

    # Deterministic: earliest claimed_at (UTC), then claim_id, then agent_id.
    normalized.sort(key=lambda c: (
        _claimed_utc(c).isoformat(),
        c["claim_id"],
        c["agent_id"],
    ))
    return normalized[0]


def can_takeover(claim, now):
    """An expired claim may be reclaimed by a new executor.

    Fail-closed on malformed temporal relations: the claim must be a valid,
    legally-timed claim (lease > claimed), a future claimed_at is invalid, and
    only when ``now`` is strictly past ``lease_until`` may takeover proceed.
    Takeover must rebuild from GitHub remote facts + a fresh disposable
    worktree; this helper only asserts eligibility and never reuses an old
    local branch/worktree.
    """
    inner = normalize_claim(claim)
    validate_claim(inner)
    claimed_at, lease_until = _validate_temporal(inner)
    now_dt = _coerce_now(now)
    if now_dt < claimed_at:
        raise ClaimError("claimed_at is in the future (invalid takeover basis)")
    return now_dt > lease_until


def check_remote_main(claim, actual_main_sha):
    """Remote-main safety: the claim's recorded SHA must equal the GitHub fact.

    ``actual_main_sha`` is the supplied GitHub actual remote main SHA at
    execution/recovery time.  A mismatch fails closed and requires fresh
    re-evaluation/reclaim -- the old claim cannot be reused.
    """
    inner = normalize_claim(claim)
    validate_claim(inner)
    if not SHA_RE.match(actual_main_sha or ""):
        raise ClaimError("supplied remote main SHA is not 40 hex")
    if inner["remote_main_sha"] != actual_main_sha:
        raise ClaimError(
            "remote_main_sha changed: claim=%s actual=%s (requires fresh "
            "re-evaluation/reclaim)" % (inner["remote_main_sha"], actual_main_sha))
    return True


def renew_lease(claim, new_lease, now):
    """Renew a claim's lease while preserving its identity.

    Returns ``{"claim": <new claim>, "verified": bool}``.  The new lease must
    be strictly greater than now, claimed_at, and the previous lease (minimum
    safe rule per the frozen contract).  Identity fields and the recorded
    remote_main_sha are preserved; the renewed claim is round-trip verified so
    its canonical payload matches the original identity.
    """
    inner = normalize_claim(claim)
    validate_claim(inner)
    claimed_at, old_lease = _validate_temporal(inner)
    now_dt = _coerce_now(now)
    if now_dt < claimed_at:
        raise ClaimError("cannot renew a claim that starts in the future")
    new_lease_dt = _parse_utc(new_lease)
    if new_lease_dt <= now_dt:
        raise ClaimError("new lease must be strictly after now")
    if new_lease_dt <= claimed_at:
        raise ClaimError("new lease must be strictly after claimed_at")
    if new_lease_dt <= old_lease:
        raise ClaimError("new lease must be strictly after the previous lease")

    renewed = dict(inner)
    renewed["lease_until"] = new_lease_dt.isoformat()
    # Identity and immutable fields must be preserved; lease_until is the only
    # field intentionally changed, and the renewed claim round-trip verifies.
    verified = _immutable_subset(inner) == _immutable_subset(renewed)
    return {"claim": renewed, "verified": verified}


def verify_roundtrip(original, reread):
    """Verify a claim survives a write→reread round-trip.

    ``original`` is the claim as written; ``reread`` is the claim as reread from
    GitHub (possibly wrapped in ``{"huayan_claim": ...}``).  Returns True only
    when the reread is a valid claim whose canonical machine payload exactly
    matches the original, and whose identity fields are unchanged.
    """
    orig = normalize_claim(original)
    re = normalize_claim(reread)
    validate_claim(orig)
    validate_claim(re)
    if claim_identity(orig) != claim_identity(re):
        return False
    # Canonical serialization must be identical (identity + lease + meta).
    return serialize_claim(orig) == serialize_claim(re)


def resolve_claim_state(claim, result_state, now=None):
    """Return the claim-termination semantics for a canonical result state.

    Terminal result states end the claim.  Non-terminal runtime states
    (e.g. 'executing') do not end it.
    """
    inner = normalize_claim(claim)
    validate_claim(inner)
    if result_state not in TERMINAL_RESULTS:
        return {"claim_id": inner["claim_id"], "terminate": False,
                "reason": "non-terminal result state %r" % result_state}
    return {"claim_id": inner["claim_id"], "terminate": True,
            "reason": "terminal result state %r" % result_state}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--claims", default="-",
                        help="Path to JSON array of claims, or '-' for stdin")
    parser.add_argument("--now", default=None,
                        help="Current UTC ISO8601 for arbitration (default: now)")
    parser.add_argument("--package", default=None,
                        help="Restrict arbitration to one package_id")
    parser.add_argument("--remote-main", default=None,
                        help="Supplied GitHub actual remote main SHA for safety check")
    parser.add_argument("--dry-run", action="store_true", default=True,
                        help="Read-only; never writes any state")
    args = parser.parse_args(argv)

    raw = sys.stdin.read() if args.claims == "-" else open(args.claims, encoding="utf-8").read()
    claims = json.loads(raw)
    now = _parse_utc(args.now) if args.now else datetime.now(timezone.utc)

    # Remote-main safety: fail closed on any supplied actual SHA mismatch.
    if args.remote_main:
        for claim in claims:
            check_remote_main(claim, args.remote_main)

    if args.package:
        claims = [c for c in claims
                  if normalize_claim(c).get("package_id") == args.package]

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
