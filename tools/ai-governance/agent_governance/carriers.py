#!/usr/bin/env python3
"""V3 Control Plane canonical carrier model (Issue #2372, frozen architecture).

Three INDEPENDENT carriers share one parser contract:

=======================  ==============================  ==================
Carrier                  Writer                          Purpose
=======================  ==============================  ==================
OWNER_DISPATCH           Owner/Coordinator only          execution
                                                         eligibility
DEVELOPER_RUNTIME        Developer holding valid Claim   runtime facts
CORRECTION_AUTHORITY     Owner/Coordinator only          current correction
=======================  ==============================  ==================

The parser ALWAYS returns an explicit :class:`CarrierPresence`.  ``None`` never
simultaneously means "absent" and "invalid" (Issue #2375 implementation
constraint).  ``PRESENT_INVALID`` / ``DUPLICATE`` / ``STALE`` are hard BLOCK and
must never collapse into ``ABSENT``/fresh.

Marker migration note (must be adjudicated by Owner, see PR body):
``#2372`` names ``huayan-owner-dispatch:v1`` / ``huayan-developer-runtime:v1``
as the frozen markers, but the live production carriers published by the merged
``#2338``/``#2377`` pipeline use ``huayan-execution:v1`` (Owner Dispatch) and
``machine-state/v1`` (Developer Runtime).  Both markers are therefore bound to
the SAME carrier domain: the frozen marker is preferred, the live marker is an
explicit migration alias, and the simultaneous presence of both is DUPLICATE
(never silently preferred).  This keeps live Issues VALID while the frozen
naming is honoured going forward.
"""
from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass, field
from enum import Enum
from typing import Any

SCHEMA_VERSION = 1


class CarrierKind(str, Enum):
    OWNER_DISPATCH = "owner_dispatch"
    DEVELOPER_RUNTIME = "developer_runtime"
    CORRECTION_AUTHORITY = "correction_authority"


class CarrierPresence(str, Enum):
    """Explicit carrier classification. Never ambiguous with ``None``."""

    ABSENT = "ABSENT"
    VALID = "VALID"
    PRESENT_INVALID = "PRESENT_INVALID"
    DUPLICATE = "DUPLICATE"
    STALE = "STALE"


#: Frozen markers (#2372) mapped to their live production aliases.
OWNER_DISPATCH_MARKER = "<!-- huayan-owner-dispatch:v1 -->"
OWNER_DISPATCH_ALIAS_MARKER = "<!-- huayan-execution:v1 -->"
DEVELOPER_RUNTIME_MARKER = "<!-- huayan-developer-runtime:v1 -->"
DEVELOPER_RUNTIME_ALIAS_MARKER = "<!-- machine-state/v1 -->"
CORRECTION_AUTHORITY_MARKER = "<!-- huayan-correction-authority:v1 -->"

MARKERS: dict[CarrierKind, tuple[str, ...]] = {
    CarrierKind.OWNER_DISPATCH: (
        OWNER_DISPATCH_MARKER,
        OWNER_DISPATCH_ALIAS_MARKER,
    ),
    CarrierKind.DEVELOPER_RUNTIME: (
        DEVELOPER_RUNTIME_MARKER,
        DEVELOPER_RUNTIME_ALIAS_MARKER,
    ),
    CarrierKind.CORRECTION_AUTHORITY: (CORRECTION_AUTHORITY_MARKER,),
}

#: JSON envelope key wrapping each carrier payload.
ENVELOPE_KEYS: dict[CarrierKind, str] = {
    CarrierKind.OWNER_DISPATCH: "huayan_execution",
    CarrierKind.DEVELOPER_RUNTIME: "machine_state",
    CarrierKind.CORRECTION_AUTHORITY: "correction_authority",
}

#: Owner Dispatch identity required inside the payload.
#:
#: ``issue`` is intentionally NOT required in the payload: a carrier is hosted
#: on its Issue, so the binding is supplied by :func:`classify` context and a
#: redundant copy would only add drift surface.  ``current_round`` /
#: ``dispatch_epoch`` are Owner-managed and default rather than invalidate live
#: carriers published before they were introduced.
OWNER_DISPATCH_REQUIRED = (
    "work_goal_id", "package_id", "state", "route", "owner_gate", "max_rounds",
)

DEVELOPER_RUNTIME_REQUIRED = (
    "work_goal_id", "status",
)

CORRECTION_AUTHORITY_REQUIRED = (
    "work_goal_id", "correction_round", "canonical_branch", "pr",
    "reviewed_head", "authority_state",
)

REQUIRED_KEYS: dict[CarrierKind, tuple[str, ...]] = {
    CarrierKind.OWNER_DISPATCH: OWNER_DISPATCH_REQUIRED,
    CarrierKind.DEVELOPER_RUNTIME: DEVELOPER_RUNTIME_REQUIRED,
    CarrierKind.CORRECTION_AUTHORITY: CORRECTION_AUTHORITY_REQUIRED,
}

OWNER_DISPATCH_STATES = frozenset((
    "defined", "ready", "blocked", "needs-decision",
    "completed", "cancelled", "superseded",
))
RUNTIME_LIFECYCLES = frozenset((
    "idle", "claimed", "executing", "waiting-review",
    "blocked", "completed-runtime",
))
SUPPRESSION_VALUES = frozenset(("none", "needs-decision", "blocked"))
AUTHORITY_STATES = frozenset(("active", "superseded", "consumed", "revoked"))


class CarrierError(Exception):
    """Raised when a caller requests an impossible carrier operation."""


def _block_regex(marker: str) -> re.Pattern[str]:
    escaped = r"<!--\s*%s\s*-->" % re.escape(marker.strip("<>!- "))
    return re.compile(escaped + r"\s*```(?:json)?\s*(.*?)\s*```", re.DOTALL)


_BLOCK_RES: dict[str, re.Pattern[str]] = {
    marker: _block_regex(marker)
    for markers in MARKERS.values()
    for marker in markers
}


@dataclass(frozen=True)
class CarrierState:
    """Explicit classification of one carrier domain on one Issue."""

    kind: CarrierKind
    presence: CarrierPresence
    data: dict[str, Any] | None = None
    marker: str | None = None
    error: str | None = None
    fingerprint: str | None = None

    @property
    def is_valid(self) -> bool:
        return self.presence is CarrierPresence.VALID

    @property
    def blocks(self) -> bool:
        return self.presence in (
            CarrierPresence.PRESENT_INVALID,
            CarrierPresence.DUPLICATE,
            CarrierPresence.STALE,
        )


def fingerprint_of(payload: Any) -> str:
    """Stable fingerprint of a carrier payload (order-independent)."""
    blob = json.dumps(payload, sort_keys=True, ensure_ascii=False,
                      separators=(",", ":"))
    return hashlib.sha256(blob.encode("utf-8")).hexdigest()


def _extract(text: str, marker: str) -> list[tuple[str, int]]:
    """Return (raw_json, position) for every block introduced by ``marker``."""
    return [(m.group(1), m.start())
            for m in _BLOCK_RES[marker].finditer(text or "")]


def _validate_payload(kind: CarrierKind, payload: Any) -> tuple[dict | None, str | None]:
    if not isinstance(payload, dict):
        return None, "payload is not a JSON object"
    envelope = ENVELOPE_KEYS[kind]
    if envelope in payload:
        inner = payload.get(envelope)
        if not isinstance(inner, dict):
            return None, "envelope %r is not an object" % envelope
    else:
        inner = payload
    version = inner.get("schema_version")
    if version is not None and version != SCHEMA_VERSION:
        return None, "schema_version %r != %d" % (version, SCHEMA_VERSION)
    missing = [k for k in REQUIRED_KEYS[kind] if k not in inner]
    if missing:
        return None, "missing required identity keys: %s" % ", ".join(missing)
    if kind is CarrierKind.OWNER_DISPATCH:
        state = inner.get("state")
        if state not in OWNER_DISPATCH_STATES:
            return None, "owner dispatch state %r is not a known state" % (state,)
    elif kind is CarrierKind.DEVELOPER_RUNTIME:
        # ``lifecycle`` / ``dispatch_suppression`` are validated only when
        # explicitly present: the live #2297 ``machine-state/v1`` record carries a
        # free-form ``status`` (``WorkState.status`` is ``str | None``) whose
        # vocabulary predates the frozen lifecycle enum.  Inferring a lifecycle
        # from it would invalidate every live Developer Runtime carrier.
        lifecycle = inner.get("lifecycle")
        if lifecycle is not None and lifecycle not in RUNTIME_LIFECYCLES:
            return None, "runtime lifecycle %r is not a known lifecycle" % (lifecycle,)
        suppression = inner.get("dispatch_suppression")
        if suppression is not None and suppression not in SUPPRESSION_VALUES:
            return None, "dispatch_suppression %r is not a known value" % (suppression,)
    elif kind is CarrierKind.CORRECTION_AUTHORITY:
        if inner.get("authority_state") not in AUTHORITY_STATES:
            return None, "authority_state %r is not a known state" % (
                inner.get("authority_state"),)
    return inner, None


def classify(text: str, kind: CarrierKind,
             *, binding: dict[str, Any] | None = None) -> CarrierState:
    """Classify one carrier domain within ``text``.

    Returns an explicit :class:`CarrierState`; never ``None``.  ``binding``
    carries the contextual identity (``issue``/``work_goal_id``/
    ``dispatch_epoch``/PR head) used to detect STALE carriers.
    """
    found: list[tuple[str, str, int]] = []
    for marker in MARKERS[kind]:
        for raw, pos in _extract(text, marker):
            found.append((marker, raw, pos))

    if not found:
        return CarrierState(kind=kind, presence=CarrierPresence.ABSENT)

    if len(found) > 1:
        markers = ", ".join(sorted({m for m, _, _ in found}))
        return CarrierState(
            kind=kind,
            presence=CarrierPresence.DUPLICATE,
            marker=markers,
            error="%d carrier blocks present for one domain (%s)"
                  % (len(found), markers),
        )

    marker, raw, _pos = found[0]
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        return CarrierState(
            kind=kind,
            presence=CarrierPresence.PRESENT_INVALID,
            marker=marker,
            error="carrier JSON invalid: %s" % exc,
        )

    inner, error = _validate_payload(kind, payload)
    if error is not None or inner is None:
        return CarrierState(
            kind=kind,
            presence=CarrierPresence.PRESENT_INVALID,
            marker=marker,
            error=error or "carrier payload invalid",
        )

    stale = _stale_reason(kind, inner, binding or {})
    if stale is not None:
        return CarrierState(
            kind=kind,
            presence=CarrierPresence.STALE,
            data=inner,
            marker=marker,
            error=stale,
            fingerprint=fingerprint_of(inner),
        )

    return CarrierState(
        kind=kind,
        presence=CarrierPresence.VALID,
        data=inner,
        marker=marker,
        fingerprint=fingerprint_of(inner),
    )


def _stale_reason(kind: CarrierKind, inner: dict[str, Any],
                  binding: dict[str, Any]) -> str | None:
    """Detect a valid-but-stale carrier (hard BLOCK for mutation/resume)."""
    for key in ("work_goal_id", "dispatch_epoch"):
        expected = binding.get(key)
        if expected is None:
            continue
        actual = inner.get(key)
        if actual is not None and actual != expected:
            return "%s binding drift: carrier=%r live=%r" % (key, actual, expected)
    if kind is CarrierKind.CORRECTION_AUTHORITY:
        for key in ("pr", "reviewed_head", "canonical_branch"):
            expected = binding.get(key)
            if expected is None:
                continue
            actual = inner.get(key)
            if actual is not None and actual != expected:
                return "%s binding drift: carrier=%r live=%r" % (
                    key, actual, expected)
    return None


def classify_all(text: str, *, binding: dict[str, Any] | None = None
                 ) -> dict[CarrierKind, CarrierState]:
    return {kind: classify(text, kind, binding=binding) for kind in CarrierKind}
