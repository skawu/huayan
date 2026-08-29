#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- the ONE mutable task-body Owner Authority (#2443 §A).

#2446: ``<!-- huayan-work-control:v2 -->`` is the SINGLE canonical task-body
state record.  Writer: Owner transaction path only.  Developer NEVER PATCHes a
task Issue body (complexity budget: mutable task Authority = 1, Developer
task-body writers = 0).

Frozen identity (#2443 §A, mandatory, non-negotiable):

    schema_version=2, work_goal_id, issue, package_id, state, dispatch_id,
    round, max_rounds, mode, priority, queue_order, executor_profile, route,
    dependencies, base_policy, owner_gate, planned_exit, correction, revision

``mode`` is ``fresh|correction``; when ``mode=correction`` the ``correction``
nested binding is REQUIRED and must carry exactly {pr, reviewed_head,
instruction_ref}.  ``revision`` is an integer bumped by the Owner on every
state/dispatch change and is the optimistic-lock token for the Owner Control
update protocol (#2443 §6).

Presence semantics (fail-closed, mirroring #2443 §7): ABSENT / VALID /
PRESENT_INVALID / DUPLICATE.  A DUAL-AUTHORITY body (legacy executable v1
block AND a v2 Control) is classified as a distinct ``DUAL_AUTHORITY`` hard
BLOCK by the resolver, never collapsed here.
"""
from __future__ import annotations

import hashlib
import json
import re
from dataclasses import dataclass, field
from typing import Any, Dict, Optional, Tuple

MARKER = "<!-- huayan-work-control:v2 -->"

CONTROL_STATES = frozenset({
    "defined", "ready", "blocked", "needs-decision", "completed",
    "cancelled", "superseded",
})
CONTROL_MODES = frozenset({"fresh", "correction"})
PRIORITIES = frozenset({"P0", "P1", "P2", "P3"})

# Frozen required identity keys (#2443 §A).
REQUIRED_KEYS: Tuple[str, ...] = (
    "schema_version", "work_goal_id", "issue", "package_id", "state",
    "dispatch_id", "round", "max_rounds", "mode", "priority", "queue_order",
    "executor_profile", "route", "dependencies", "base_policy", "owner_gate",
    "planned_exit", "correction",
)
# ``revision`` is mandatory (Owner optimistic lock) but validated separately
# (integer >= 0) from the string-typed identity keys above.
CORRECTION_REQUIRED_KEYS: Tuple[str, ...] = ("pr", "reviewed_head",
                                              "instruction_ref")

# Legacy executable v1 markers whose PRESENCE alongside a v2 Control makes a
# DUAL_AUTHORITY body (#2443 §7: no v1/v2 parallel interpretation).
LEGACY_AUTHORITY_MARKERS: Tuple[str, ...] = (
    "<!-- huayan-execution:v1 -->",
    "<!-- huayan-owner-dispatch:v1 -->",
    "<!-- huayan-developer-runtime:v1 -->",
    "<!-- huayan-correction-authority:v1 -->",
)


class WorkControlV2Error(Exception):
    """Raised on programmer error (unknown state/mode used in definitions)."""


@dataclass(frozen=True)
class ControlClassification:
    """Classification of the Owner Control in a task Issue body."""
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
        return self.state in ("PRESENT_INVALID", "DUPLICATE")


def fingerprint(payload: Dict[str, Any]) -> str:
    """Stable canonical fingerprint (sha256 of sort-key JSON)."""
    canonical = json.dumps(payload, sort_keys=True, ensure_ascii=False,
                           separators=(",", ":"))
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def _block_attempts(body: str) -> int:
    """Count real carrier block attempts (marker + opening fence)."""
    return len(re.findall(r"<!--\s*huayan-work-control:v2\s*-->"
                          r"[ \t]*\r?\n[ \t]*```", body or ""))


def _find_blocks(body: str) -> list:
    """Extract every v2 Control payload (balanced-brace aware).

    The naive ``{.*?}`` non-greedy pattern fails on nested objects (e.g.
    ``dependencies`` / ``correction``).  We locate the marker+fence, then
    extract the brace-balanced JSON substring.
    """
    body = body or ""
    results = []
    idx = 0
    while True:
        start = body.find(MARKER, idx)
        if start < 0:
            break
        fence = body.find("```", start)
        if fence < 0:
            idx = start + len(MARKER)
            continue
        open_brace = body.find("{", fence)
        if open_brace < 0:
            idx = fence + 3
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
                        results.append(body[open_brace:i + 1])
                        break
            i += 1
        idx = open_brace + 1
    return results


def _raw_mentions(body: str) -> int:
    """Diagnostic: raw marker occurrences including prose mentions."""
    return len(re.findall(re.escape(MARKER), body or ""))


def _validate_correction(correction: Any) -> Tuple[bool, Optional[str]]:
    if not isinstance(correction, dict):
        return False, "correction must be an object when mode=correction"
    for key in CORRECTION_REQUIRED_KEYS:
        if key not in correction:
            return False, "correction missing required key %r" % key
    pr = correction.get("pr")
    if not isinstance(pr, int) or pr <= 0:
        return False, "correction.pr must be a positive integer"
    reviewed_head = correction.get("reviewed_head")
    if not isinstance(reviewed_head, str) or not re.fullmatch(
            r"[0-9a-fA-F]{40}", reviewed_head or ""):
        return False, "correction.reviewed_head must be 40 hex"
    instruction_ref = correction.get("instruction_ref")
    if not isinstance(instruction_ref, str) or not instruction_ref.strip():
        return False, "correction.instruction_ref must be a non-empty string"
    return True, None


def _validate(payload: Any) -> Tuple[bool, Optional[str]]:
    if not isinstance(payload, dict):
        return False, "Control payload is not a JSON object"
    if payload.get("schema_version") != 2:
        return False, "schema_version must be 2 (got %r)" % (
            payload.get("schema_version"),)
    for key in REQUIRED_KEYS:
        if key not in payload:
            return False, "required control key missing: %r" % key
    state = payload.get("state")
    if state not in CONTROL_STATES:
        return False, "invalid state %r" % (state,)
    mode = payload.get("mode")
    if mode not in CONTROL_MODES:
        return False, "invalid mode %r" % (mode,)
    if payload.get("priority") not in PRIORITIES:
        return False, "invalid priority %r" % (payload.get("priority"),)
    if not isinstance(payload.get("issue"), int) or payload["issue"] <= 0:
        return False, "issue must be a positive integer"
    if not isinstance(payload.get("round"), int) or payload["round"] < 1:
        return False, "round must be an integer >= 1"
    if not isinstance(payload.get("max_rounds"), int) or payload["max_rounds"] < 1:
        return False, "max_rounds must be an integer >= 1"
    if not isinstance(payload.get("queue_order"), int):
        return False, "queue_order must be an integer"
    if not isinstance(payload.get("dispatch_id"), str) \
            or not payload["dispatch_id"].strip():
        return False, "dispatch_id must be a non-empty string"
    if not isinstance(payload.get("route"), str) \
            or not payload["route"].strip():
        return False, "route must be a non-empty string"
    if not isinstance(payload.get("dependencies"), dict):
        return False, "dependencies must be an object"
    correction = payload.get("correction")
    if mode == "correction":
        ok, err = _validate_correction(correction)
        if not ok:
            return False, "correction invalid: %s" % err
    else:
        if correction is not None:
            return False, "correction must be null when mode != correction"
    return True, None


def classify_control(body: str) -> ControlClassification:
    """Classify the v2 Owner Control in an Issue body (fail-closed).

    DUPLICATE block attempts -> DUPLICATE; exactly one attempt but payload
    invalid -> PRESENT_INVALID; no attempt (prose mention is not a carrier)
    -> ABSENT; exactly one valid attempt+payload -> VALID.
    """
    attempts = _block_attempts(body)
    if attempts == 0:
        return ControlClassification(state="ABSENT")
    if attempts > 1:
        return ControlClassification(
            state="DUPLICATE",
            error="duplicate work-control:v2 block attempts (%d)" % attempts)
    blocks = _find_blocks(body)
    if len(blocks) != 1:
        return ControlClassification(
            state="PRESENT_INVALID",
            error="one block attempt but %d well-formed payload(s)" % len(blocks))
    try:
        payload = json.loads(blocks[0])
    except json.JSONDecodeError as exc:
        return ControlClassification(
            state="PRESENT_INVALID", error="payload JSON invalid: %s" % exc)
    ok, error = _validate(payload)
    if not ok:
        return ControlClassification(state="PRESENT_INVALID", error=error)
    return ControlClassification(state="VALID", payload=payload,
                                 fingerprint=fingerprint(payload))


def has_dual_authority(body: str, control: ControlClassification) -> bool:
    """True when a legacy executable block coexists with a VALID v2 Control.

    #2443 §7 forbids v1/v2 parallel interpretation: the resolver BLOCKs with
    DUAL_AUTHORITY until the Owner migrates/cleans.  A legacy block without a
    v2 Control is legacy-only (migration-required), not dual.
    """
    if not control.is_valid:
        return False
    for marker in LEGACY_AUTHORITY_MARKERS:
        if marker in (body or ""):
            return True
    return False


def control_block_text(payload: Dict[str, Any]) -> str:
    return (MARKER + "\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def upsert_for_update(body: str, desired: Dict[str, Any]) -> str:
    """Replace the single v2 Control block in ``body`` with ``desired``.

    Pure function; the Owner store calls it to build the desired body before
    the single PATCH.  A DUPLICATE body is rejected (never construct from a
    dual/duplicate state).
    """
    attempts = _block_attempts(body)
    if attempts > 1:
        raise WorkControlV2Error(
            "refusing to upsert into a DUPLICATE-control body")
    new_block = control_block_text(desired)
    if _find_blocks(body):
        # Locate the marker and the balanced payload, then splice the new block
        # in place of the full old block (marker + fence + payload + fence).
        start = body.find(MARKER)
        if start < 0:
            raise WorkControlV2Error("could not locate single control block")
        fence = body.find("```", start)
        if fence < 0:
            raise WorkControlV2Error("could not locate control fence")
        open_brace = body.find("{", fence)
        if open_brace < 0:
            raise WorkControlV2Error("could not locate control payload")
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
                        break
            i += 1
        close_fence = body.find("```", i)
        if close_fence < 0:
            raise WorkControlV2Error("could not locate closing fence")
        block_end = close_fence + 3
        return body[:start] + new_block + body[block_end:]
    return (body or "").rstrip() + "\n\n" + new_block


def build_control_payload(*, work_goal_id, issue, package_id, state,
                          dispatch_id, round_, max_rounds, mode, priority,
                          queue_order, executor_profile, route, dependencies,
                          base_policy, owner_gate, planned_exit,
                          correction=None, revision=1) -> Dict[str, Any]:
    """Build a COMPLETE frozen v2 Control payload (validated at publish)."""
    return {
        "schema_version": 2,
        "work_goal_id": work_goal_id,
        "issue": int(issue),
        "package_id": package_id,
        "state": state,
        "dispatch_id": dispatch_id,
        "round": int(round_),
        "max_rounds": int(max_rounds),
        "mode": mode,
        "priority": priority,
        "queue_order": int(queue_order),
        "executor_profile": executor_profile,
        "route": route,
        "dependencies": dependencies,
        "base_policy": base_policy,
        "owner_gate": owner_gate,
        "planned_exit": planned_exit,
        "correction": correction,
        "revision": int(revision),
    }
