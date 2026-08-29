#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 canonical GitHub carriers (#2372 frozen) -- definition + classification.

#2399 TD19-WBS08-07.6: this module is the SINGLE definition point of the three
frozen V3 carriers:

* ``<!-- huayan-owner-dispatch:v1 -->``        (Writer: Owner/Coordinator only)
* ``<!-- huayan-developer-runtime:v1 -->``     (Writer: Developer w/ valid Claim)
* ``<!-- huayan-correction-authority:v1 -->`   (Writer: Owner/Coordinator only)

Carrier presence semantics (frozen #2372 §3, non-negotiable):

* marker absent                      -> ABSENT
* exactly one marker + schema valid  -> VALID
* marker present but invalid         -> PRESENT_INVALID  (hard BLOCK)
* duplicate marker                   -> DUPLICATE        (hard BLOCK)

``PRESENT_INVALID`` SHALL NEVER collapse to ``ABSENT``/``VALID``.  Missing or
wrongly-typed required identity keys make a payload PRESENT_INVALID -- an
incomplete legacy payload must NEVER classify as VALID (PR #2398 review
blocker 3).  ``schema_version`` is mandatory and must equal 1.

Legacy markers (``huayan-execution:v1`` / ``machine-state/v1`` /
``ready-publication:v1``) are NOT V3 canonical aliases.  Their readers live
here as SEPARATE legacy-reader functions that return plain dicts only; legacy
payloads can never obtain V3 carrier authority through this module.  Migration
legacy -> V3 may only be executed by an Owner transaction (not by a Developer),
and after migration an exact GitHub read-back must yield the complete frozen
identity.

The text upsert helpers in this module are PURE string functions that build a
desired Issue body.  The real GitHub mutation happens exclusively through
``agent_governance.transaction.run_transaction`` (frozen #2373 §B); no caller
may PATCH a canonical carrier body by any other production path.
"""
from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass, field
from typing import Any, Dict, Optional, Tuple

# --------------------------------------------------------------------------- #
# Frozen markers + required identities (#2372 comment 5450030301)
# --------------------------------------------------------------------------- #

OWNER_DISPATCH_MARKER = "<!-- huayan-owner-dispatch:v1 -->"
DEVELOPER_RUNTIME_MARKER = "<!-- huayan-developer-runtime:v1 -->"
CORRECTION_AUTHORITY_MARKER = "<!-- huayan-correction-authority:v1 -->"

# Legacy markers (NOT V3 canonical aliases; read-only intake).
LEGACY_EXECUTION_MARKER = "<!-- huayan-execution:v1 -->"
LEGACY_READY_PUBLICATION_MARKER = "<!-- ready-publication:v1 -->"
LEGACY_MACHINE_STATE_MARKER = "<!-- machine-state/v1 -->"

OWNER_DISPATCH_REQUIRED_KEYS: Tuple[str, ...] = (
    "schema_version", "work_goal_id", "issue", "package_id", "state",
    "priority", "queue_order", "executor_profile", "route", "dependencies",
    "base_policy", "owner_gate", "max_rounds", "current_round",
    "dispatch_epoch", "planned_exit",
)
DEVELOPER_RUNTIME_REQUIRED_KEYS: Tuple[str, ...] = (
    "schema_version", "work_goal_id", "issue", "dispatch_epoch", "agent_id",
    "claim_id", "lifecycle", "last_progress_at", "active_branch", "active_pr",
    "head_sha", "dispatch_suppression", "suppression_reason", "no_op_count",
    "no_op_fingerprint", "result_state",
)
CORRECTION_AUTHORITY_REQUIRED_KEYS: Tuple[str, ...] = (
    "schema_version", "work_goal_id", "issue", "dispatch_epoch",
    "correction_round", "canonical_branch", "pr", "reviewed_head",
    "authority_state", "published_from_review", "supersedes_authority_id",
    "issued_at",
)

OWNER_DISPATCH_STATES = frozenset({
    "defined", "ready", "blocked", "needs-decision", "completed",
    "cancelled", "superseded",
})
DEVELOPER_RUNTIME_LIFECYCLES = frozenset({
    "idle", "claimed", "executing", "waiting-review", "blocked",
    "completed-runtime",
})
DEVELOPER_RUNTIME_SUPPRESSIONS = frozenset({"none", "needs-decision", "blocked"})
CORRECTION_AUTHORITY_STATES = frozenset({
    "active", "superseded", "consumed", "revoked",
})

# Complete binding keys that MUST be non-null for an ACTIVE correction
# authority (frozen #2372 §1.C + #2399 invariant D).  PR #2398 review blocker 4
# tolerated null dispatch_epoch / null binding -- that tolerance is a frozen
# architecture violation and is mechanically rejected here.
CORRECTION_ACTIVE_NON_NULL_KEYS: Tuple[str, ...] = (
    "work_goal_id", "issue", "dispatch_epoch", "correction_round",
    "canonical_branch", "pr", "reviewed_head", "authority_state",
    "published_from_review", "issued_at",
)

# The state/lifecycle/authority_state field name for each carrier kind.
CARRIER_STATE_FIELD: Dict[str, str] = {
    "owner-dispatch": "state",
    "developer-runtime": "lifecycle",
    "correction-authority": "authority_state",
}


class CarrierModelError(Exception):
    """Raised when a carrier definition/usage is itself invalid (programmer error)."""


# --------------------------------------------------------------------------- #
# Classification
# --------------------------------------------------------------------------- #

@dataclass(frozen=True)
class CarrierClassification:
    """Result of classifying one carrier inside an Issue body (#2372 §3)."""
    kind: str
    state: str                    # ABSENT | VALID | PRESENT_INVALID | DUPLICATE
    payload: Optional[Dict[str, Any]] = None
    fingerprint: Optional[str] = None
    error: Optional[str] = None
    detail: Dict[str, Any] = field(default_factory=dict)

    @property
    def is_valid(self) -> bool:
        return self.state == "VALID"

    @property
    def hard_block(self) -> bool:
        """PRESENT_INVALID / DUPLICATE are hard BLOCKs (frozen #2372 §3)."""
        return self.state in ("PRESENT_INVALID", "DUPLICATE")


def carrier_fingerprint(payload: Dict[str, Any]) -> str:
    """Stable fingerprint of a carrier payload (canonical JSON, sha256)."""
    canonical = json.dumps(payload, sort_keys=True, ensure_ascii=False,
                           separators=(",", ":"))
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


_MARKER_PAYLOAD_RE_TEMPLATE = (
    r"<!--\s*{marker_body}\s*-->\s*```(?:json)?\s*(\{{.*?\}})\s*```"
)


def _find_marker_blocks(body: str, marker: str) -> list:
    """Return ALL (payload_text, span) matches for ``marker`` in ``body``."""
    marker_body = marker.replace("<!-- ", "").replace(" -->", "")
    pattern = re.compile(
        _MARKER_PAYLOAD_RE_TEMPLATE.format(marker_body=re.escape(marker_body)),
        re.DOTALL,
    )
    return [(m.group(1), (m.start(), m.end())) for m in pattern.finditer(body or "")]


def _marker_occurrences(body: str, marker: str) -> int:
    """Count raw marker occurrences (prose mentions included; diagnostics only)."""
    return len(re.findall(re.escape(marker), body or ""))


_BLOCK_ATTEMPT_RE_TEMPLATE = r"{marker}[ \t]*\r?\n[ \t]*```"


def _block_attempts(body: str, marker: str) -> int:
    """Count markers that actually ATTEMPT to open a carrier block.

    A real carrier block is the marker immediately followed by a ```` ``` ````/````
    ```json ```` fence.  An INLINE PROSE MENTION (backtick-quoted marker inside
    explanatory text -- e.g. an Issue body quoting the canonical markers) is NOT
    a carrier and must never classify a body as PRESENT_INVALID/DUPLICATE
    (#2277 precedent: prose mentions must not decide carrier semantics).
    """
    pattern = _BLOCK_ATTEMPT_RE_TEMPLATE.format(marker=re.escape(marker))
    return len(re.findall(pattern, body or ""))


def _validate_payload(kind: str, payload: Any) -> Tuple[bool, Optional[str]]:
    """Strict frozen-identity validation.  Any deviation => invalid."""
    if not isinstance(payload, dict):
        return False, "payload is not a JSON object"
    required = _required_keys(kind)
    if required is None:
        raise CarrierModelError("unknown carrier kind: %r" % (kind,))
    if payload.get("schema_version") != 1:
        return False, "schema_version missing or != 1 (got %r)" % (
            payload.get("schema_version"),)
    for key in required:
        if key not in payload:
            return False, "required identity key missing: %r" % (key,)
    if kind == "owner-dispatch":
        if payload.get("state") not in OWNER_DISPATCH_STATES:
            return False, "invalid owner-dispatch state: %r" % (payload.get("state"),)
    elif kind == "developer-runtime":
        if payload.get("lifecycle") not in DEVELOPER_RUNTIME_LIFECYCLES:
            return False, "invalid developer-runtime lifecycle: %r" % (
                payload.get("lifecycle"),)
        if payload.get("dispatch_suppression") not in DEVELOPER_RUNTIME_SUPPRESSIONS:
            return False, "invalid dispatch_suppression: %r" % (
                payload.get("dispatch_suppression"),)
    elif kind == "correction-authority":
        if payload.get("authority_state") not in CORRECTION_AUTHORITY_STATES:
            return False, "invalid authority_state: %r" % (
                payload.get("authority_state"),)
        if payload.get("authority_state") == "active":
            for key in CORRECTION_ACTIVE_NON_NULL_KEYS:
                if payload.get(key) is None:
                    return False, (
                        "ACTIVE correction authority has null binding %r; "
                        "complete binding is mandatory" % (key,))
    return True, None


def _required_keys(kind: str) -> Optional[Tuple[str, ...]]:
    return {
        "owner-dispatch": OWNER_DISPATCH_REQUIRED_KEYS,
        "developer-runtime": DEVELOPER_RUNTIME_REQUIRED_KEYS,
        "correction-authority": CORRECTION_AUTHORITY_REQUIRED_KEYS,
    }.get(kind)


def classify_carrier(body: str, marker: str, kind: str) -> CarrierClassification:
    """Classify one canonical carrier in an Issue body (frozen #2372 §3).

    Fail-closed ordering: duplicate carrier BLOCK ATTEMPTS -> DUPLICATE; exactly
    one attempt but payload parse/schema/identity invalid -> PRESENT_INVALID;
    no attempt (a bare prose mention is NOT a carrier) -> ABSENT; exactly one
    valid attempt+payload -> VALID (with fingerprint).
    """
    if _required_keys(kind) is None:
        raise CarrierModelError("unknown carrier kind: %r" % (kind,))
    attempts = _block_attempts(body, marker)
    if attempts == 0:
        # Prose mentions of the marker (inline code in explanatory text) are
        # not carriers; only a real marker+fence attempt counts.
        return CarrierClassification(kind=kind, state="ABSENT")
    if attempts > 1:
        return CarrierClassification(
            kind=kind, state="DUPLICATE",
            error="duplicate carrier block attempts (%d) for %r"
                  % (attempts, marker))
    blocks = _find_marker_blocks(body, marker)
    if len(blocks) != 1:
        return CarrierClassification(
            kind=kind, state="PRESENT_INVALID",
            error="carrier block attempt present but %d well-formed payload "
                  "block(s)" % len(blocks))
    payload_text = blocks[0][0]
    try:
        payload = json.loads(payload_text)
    except json.JSONDecodeError as exc:
        return CarrierClassification(
            kind=kind, state="PRESENT_INVALID",
            error="carrier payload JSON invalid: %s" % exc)
    ok, error = _validate_payload(kind, payload)
    if not ok:
        return CarrierClassification(kind=kind, state="PRESENT_INVALID", error=error)
    return CarrierClassification(
        kind=kind, state="VALID", payload=payload,
        fingerprint=carrier_fingerprint(payload))


# --------------------------------------------------------------------------- #
# Body construction (pure text; GitHub write only via transaction.py)
# --------------------------------------------------------------------------- #

def carrier_block_text(marker: str, payload: Dict[str, Any]) -> str:
    """Render one canonical carrier block (marker + fenced JSON)."""
    return (marker + "\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def upsert_carrier_block(body: str, marker: str, kind: str,
                         payload: Dict[str, Any]) -> str:
    """Upsert exactly one carrier block into ``body`` (pure function).

    Replaces the existing (single) payload block for ``marker``; appends at the
    end when ABSENT.  A body with duplicate BLOCK ATTEMPTS is rejected --
    callers must fail-closed before ever constructing a desired body from a
    DUPLICATE state.  Prose mentions are ignored (not carriers).
    """
    if _block_attempts(body, marker) > 1:
        raise CarrierModelError(
            "refusing to upsert into a DUPLICATE-carrier body (%r)" % marker)
    new_block = carrier_block_text(marker, payload)
    blocks = _find_marker_blocks(body, marker)
    if blocks:
        _, (start, end) = blocks[0]
        return body[:start] + new_block + body[end:]
    return (body or "").rstrip() + "\n\n" + new_block


# --------------------------------------------------------------------------- #
# Legacy readers (separate; NEVER grant V3 authority)
# --------------------------------------------------------------------------- #

def read_legacy_execution_package(body: str) -> Optional[Dict[str, Any]]:
    """Read the legacy ``huayan-execution:v1`` payload (pre-V3 intake, read-only).

    Returns the inner ``huayan_execution`` dict, or ``None`` when absent.
    Malformed legacy payloads return ``None`` as well -- legacy intake never
    hard-blocks (the legacy Ready Queue excludes malformed packages instead)
    and NEVER yields V3 authority.
    """
    blocks = _find_marker_blocks(body, LEGACY_EXECUTION_MARKER)
    if not blocks:
        return None
    try:
        wrapper = json.loads(blocks[0][0])
    except json.JSONDecodeError:
        return None
    execution = wrapper.get("huayan_execution") if isinstance(wrapper, dict) else None
    return execution if isinstance(execution, dict) else None


def read_legacy_ready_publication(body: str) -> Optional[Dict[str, Any]]:
    """Read the legacy ``ready-publication:v1`` receipt (pre-V3 intake).

    Used ONLY to read the Owner-published ``ready_epoch`` fact for a pre-V3
    package (recorded explicitly as a migration-state fact, never silently
    promoted to a canonical Owner Dispatch).  Returns ``None`` when absent or
    malformed.
    """
    blocks = _find_marker_blocks(body, LEGACY_READY_PUBLICATION_MARKER)
    if not blocks:
        return None
    try:
        receipt = json.loads(blocks[0][0])
    except json.JSONDecodeError:
        return None
    return receipt if isinstance(receipt, dict) else None
