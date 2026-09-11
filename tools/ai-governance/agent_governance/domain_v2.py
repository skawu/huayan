"""Canonical Native-v2 domain surface (V3-REF R1, #2686).

ONE module owns every shared lifecycle token, exact-identity constraint,
marker/fence wire format and minimal mandatory-evidence contract.  The
render/parse/publication adapters (``work_control_v2``, ``native_v2_result``,
``owner_disposition``, ``acceptance_decision``, ``task_evaluation``) CONSUME
this surface and must never re-declare a second legality for the same token.

Hard boundary (frozen by #2686): this module owns *domain vocabulary only*.
It performs no GitHub I/O, no transport, no readback, no resolver/Owner or
Developer loop policy, and no lifecycle state/Result type of its own.
"""
from __future__ import annotations

import datetime
import re
from typing import Any, Callable

# --------------------------------------------------------------------------- #
# 1. Shared exact-identity constraints (ONE definition each)
# --------------------------------------------------------------------------- #
#: Commit SHA: exactly 40 lowercase hex.  Git emits lowercase; a mixed-case
#: token is a foreign/hand-made value and is rejected fail-closed.
SHA_RE = re.compile(r"^[0-9a-f]{40}$")
#: Dispatch generation token: exactly 32 lowercase hex.
DISPATCH_RE = re.compile(r"^[0-9a-f]{32}$")
#: SHA variant that tolerates uppercase hex (used only by the Claim v2
#: surface and the production session, which accept historically mixed input).
SHA_LOOSE_RE = re.compile(r"^[0-9a-fA-F]{40}$")


def is_sha(value: Any) -> bool:
    """True only for an exact 40-lowercase-hex commit SHA."""
    return bool(SHA_RE.fullmatch(str(value or "")))


def is_dispatch_id(value: Any) -> bool:
    """True only for an exact 32-lowercase-hex dispatch generation token."""
    return bool(DISPATCH_RE.fullmatch(str(value or "")))


def normalize_sha(value: Any) -> str:
    """Lowercase, stripped SHA text (identity normalization, never validation)."""
    return str(value or "").strip().lower()


def normalize_dispatch(value: Any) -> str:
    """Stripped dispatch text (identity normalization, never validation)."""
    return str(value or "").strip()


# --------------------------------------------------------------------------- #
# 2. Canonical block wire format (marker + fenced JSON payload)
# --------------------------------------------------------------------------- #
#: Every canonical append-only record is ``<marker>`` + one fenced JSON object
#: whose single top-level key is the payload key.
_FENCE_RE = re.compile(r"```json\s*(\{.*?\})\s*```", re.DOTALL)


def marker_block_text(marker: str, payload_key: str, value: Any) -> str:
    """Render the ONE canonical marker + fenced-JSON record text."""
    import json

    payload = {payload_key: value}
    return (f"{marker}\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def find_exactly_one_marker(body: Any, marker: str) -> tuple[int | None, str]:
    """Locate the single canonical marker in ``body`` (fail-closed).

    Returns ``(start_offset, code)`` where ``code`` is ``"ok"``, ``"missing"``
    or ``"duplicate"``.  Never guesses a partial record and never accepts a
    second marker as history.
    """
    text = str(body or "")
    hits = [m.start() for m in re.finditer(re.escape(marker), text)]
    if not hits:
        return None, "missing"
    if len(hits) > 1:
        return None, "duplicate"
    return hits[0], "ok"


def parse_fenced_payload(body: Any, marker: str, payload_key: str,
                         *, start: int | None = None) -> tuple[Any, str]:
    """Extract the fenced payload object after ``marker`` (fail-closed).

    Returns ``(value, code)``; ``value`` is ``None`` unless ``code == "ok"``.
    Codes: ``ok | missing | duplicate | unreadable-fence | invalid-json |
    not-object | payload-key-absent``.
    """
    import json

    if start is None:
        start, code = find_exactly_one_marker(body, marker)
        if code != "ok":
            return None, code
    fence = _FENCE_RE.search(str(body or "")[start:])
    if not fence:
        return None, "unreadable-fence"
    try:
        payload = json.loads(fence.group(1))
    except json.JSONDecodeError:
        return None, "invalid-json"
    if not isinstance(payload, dict):
        return None, "not-object"
    if payload_key not in payload:
        return None, "payload-key-absent"
    return payload[payload_key], "ok"


# --------------------------------------------------------------------------- #
# 3. Work Control state / mode vocabulary
# --------------------------------------------------------------------------- #
STATE_READY = "ready"
STATE_BLOCKED = "blocked"
STATE_NEEDS_DECISION = "needs-decision"
STATE_COMPLETED = "completed"
STATE_CANCELLED = "cancelled"
STATE_SUPERSEDED = "superseded"

#: Frozen states: immutable, can never transition back to executable.
TERMINAL_STATES = (STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED)
#: States that still allow Owner decision transitions.
DECISION_SOURCE_STATES = (STATE_BLOCKED, STATE_NEEDS_DECISION)
#: Every state the WC block may legally carry.
STATES = (STATE_READY, STATE_BLOCKED, STATE_NEEDS_DECISION,
          STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED)

MODE_FRESH = "fresh"             # first execution generation
MODE_RESUME = "resume"           # new generation without material retry
MODE_CORRECTION = "correction"   # same-PR bounded fix generation
MODE_COMPLETED = "completed"     # closure bookkeeping

MODES = (MODE_FRESH, MODE_RESUME, MODE_CORRECTION, MODE_COMPLETED)

#: Owner Gate values that permit Developer execution.
EXECUTABLE_OWNER_GATES = frozenset({"not-required", "approved"})

#: Canonical queue priority ordering.
PRIORITY_ORDER = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}

#: Numeric bounds shared by WC schema validation.
MAX_REVISION = 1_000_000
MAX_ROUNDS_LIMIT = 64


def is_terminal_state(state: Any) -> bool:
    """ONE terminal-state predicate (used by the WC block and consumers)."""
    return str(state or "") in TERMINAL_STATES


# --------------------------------------------------------------------------- #
# 4. Result status / owner-action routing vocabulary
# --------------------------------------------------------------------------- #
RESULT_WAITING_REVIEW = "waiting-review"
RESULT_BLOCKED = "blocked"
RESULT_NEEDS_DECISION = "needs-decision"
RESULT_FAILED_MECHANICAL = "failed-mechanical"
RESULT_STATUSES = (RESULT_WAITING_REVIEW, RESULT_BLOCKED,
                   RESULT_NEEDS_DECISION, RESULT_FAILED_MECHANICAL)

#: Resolver wait phases.
WAIT_REVIEW = "review"
WAIT_OWNER_ACTION = "owner-action"

#: Frozen owner-action routing per Result status (packet §Result contract).
RESULT_STATUS_ROUTING = {
    RESULT_WAITING_REVIEW: {"owner_action_required": True,
                            "action_type": "review", "blocking": False},
    RESULT_NEEDS_DECISION: {"owner_action_required": True,
                            "action_type": "decision", "blocking": True},
    RESULT_BLOCKED: {"owner_action_required": True,
                     "action_type": "technical-block", "blocking": True},
    RESULT_FAILED_MECHANICAL: {"owner_action_required": True,
                               "action_type": "mechanical-recovery",
                               "blocking": True},
}

#: Frozen resolver wait phase per Result status (ONE routing table).
RESULT_STATUS_PHASE = {
    RESULT_WAITING_REVIEW: WAIT_REVIEW,
    RESULT_BLOCKED: WAIT_OWNER_ACTION,
    RESULT_NEEDS_DECISION: WAIT_OWNER_ACTION,
    RESULT_FAILED_MECHANICAL: WAIT_OWNER_ACTION,
}

#: Canonical deterministic Claim/Result ordering classification (#2669 C1).
CLAIM_PRE_TERMINAL = "pre-terminal-valid-history"
CLAIM_LATE_STALE = "late-stale-inactive"
CLAIM_ORDERING_AMBIGUOUS = "ambiguous-ordering"


# --------------------------------------------------------------------------- #
# 5. Disposition / Acceptance / Evaluation lexicon
# --------------------------------------------------------------------------- #
DISPOSITION_ACTIONS = ("review", "decision", "correction", "cancel", "supersede",
                       "acknowledge", "replan")
DISPOSITION_NEXT_STAGES = ("review", "owner-action", "correction", "cancelled",
                           "superseded", "unblocked")

#: A Convergence ``replan`` consumption is machine-decidable only with a
#: bounded integer budget. V0.0 authorizes exactly ONE additional round.
CONVERGENCE_REPLAN_ACTION = "replan"
CONVERGENCE_REPLAN_NEXT_STAGE = "correction"
ALLOWED_ADDITIONAL_ROUNDS = (1,)

#: Acceptance verdicts: an open/merged PR is a delivery fact, never a verdict.
ACCEPTANCE_VERDICTS = ("PASS", "FAIL")

#: Bounded Task Evaluation outcomes (RB-05 single closure record).
EVALUATION_OUTCOMES = ("PASS", "PASS_WITH_FOLLOWUP", "FAIL_REOPEN_CURRENT",
                       "ESCALATE_OWNER")

#: Payload schema version shared by every canonical append-only record.
RECORD_SCHEMA_VERSION = 2


# --------------------------------------------------------------------------- #
# 6. Minimal mandatory-evidence contract (#2674 proven incidents only)
# --------------------------------------------------------------------------- #
#: Every ``waiting-review`` Result MUST bind the delivery PR + the exact head
#: and MUST carry these non-empty evidence keys.  This is the minimal contract
#: proven necessary by real incidents (#2665/#2673/#2684); it is NOT a generic
#: evidence framework and adds no new Result type or lifecycle state.
WAITING_REVIEW_REQUIRED_EVIDENCE = (
    "branch",
    "commit",
    "pr",
    "regression",
    "not_run",
)
#: Pre-PR terminal Results must NOT carry PR/head identity (nothing delivered).
PRE_PR_RESULT_STATUSES = (RESULT_BLOCKED, RESULT_NEEDS_DECISION,
                          RESULT_FAILED_MECHANICAL)


def missing_mandatory_evidence(status: Any, evidence: Any) -> tuple[str, ...]:
    """Return the mandatory waiting-review evidence keys that are missing.

    Empty tuple means the contract is satisfied (or the status is not
    ``waiting-review``, which carries no such obligation).
    """
    if str(status or "") != RESULT_WAITING_REVIEW:
        return ()
    data = evidence if isinstance(evidence, dict) else {}
    out = []
    for key in WAITING_REVIEW_REQUIRED_EVIDENCE:
        value = data.get(key)
        if value is None:
            out.append(key)
        elif isinstance(value, str) and not value.strip():
            out.append(key)
    return tuple(out)


# --------------------------------------------------------------------------- #
# 7. Shared timestamp helpers
# --------------------------------------------------------------------------- #
def utcnow_iso() -> str:
    """ONE UTC ISO-8601 timestamp producer for every canonical record."""
    return datetime.datetime.now(datetime.timezone.utc).isoformat()


def parse_utc_iso(value: Any) -> datetime.datetime | None:
    """Normalize an ISO-8601 timestamp to an aware UTC datetime.

    Returns ``None`` for missing, blank, unparsable or timezone-naive input so
    every caller fails closed instead of guessing an ordering from prose or
    from comment ordering.
    """
    if not isinstance(value, str):
        return None
    text = value.strip()
    if not text:
        return None
    if text.endswith(("Z", "z")):
        text = text[:-1] + "+00:00"
    try:
        parsed = datetime.datetime.fromisoformat(text)
    except (ValueError, TypeError):
        return None
    if parsed.tzinfo is None or parsed.tzinfo.utcoffset(parsed) is None:
        return None
    return parsed.astimezone(datetime.timezone.utc)


def semantic_projection(record: dict[str, Any],
                        *, volatile: tuple[str, ...]) -> dict[str, Any]:
    """Project a record for exact-duplicate comparison (drop volatile ids).

    ONE shared idempotency predicate: two records are the same evidence iff
    their projections are equal.
    """
    return {k: v for k, v in (record or {}).items() if k not in volatile}


def require_schema_version(record: dict[str, Any], *, error: Callable[[str], Any],
                           version: int = RECORD_SCHEMA_VERSION) -> None:
    """ONE shared schema-version guard (raises ``error(...)`` on mismatch)."""
    if (record or {}).get("schema_version") != version:
        raise error(f"schema_version must be {version}")


def require_non_empty_fields(record: dict[str, Any], keys: tuple[str, ...], *,
                             error: Callable[[str], Any]) -> None:
    """ONE shared required-string guard (raises ``error(...)`` when blank)."""
    for key in keys:
        if not str((record or {}).get(key) or "").strip():
            raise error(f"{key} required")


def require_sha_field(record: dict[str, Any], key: str, *,
                      error: Callable[[str], Any]) -> None:
    """ONE shared exact-40-hex field guard (raises ``error(...)``)."""
    if not SHA_RE.fullmatch(str((record or {}).get(key) or "")):
        raise error(f"{key} must be exact 40-hex")
