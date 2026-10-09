#!/usr/bin/env python3
"""Owner Disposition — append-only consumption evidence (RB-04, #2577).

One Pending-Intake source generation is consumed ONLY by an exact,
non-conflicting disposition bound to issue/result_id/dispatch/head + canonical
Owner Profile/action/next_stage/human_owner_required. Legacy ``HR-*`` Owner
aliases are accepted only as read-old compatibility input and are normalized
immediately; every newly built/rendered disposition emits only ``OWNER.*``.

The disposition is NON-authoritative acknowledgement: the actual action still
uses the WC/Role contract. Chat/stdout can never substitute it.
"""
from __future__ import annotations

import json
import re
import sys
import uuid
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import agent_governance.markdown as md  # noqa: E402
from agent_governance import roles as role_model  # noqa: E402

DISPOSITION_MARKER = "<!-- huayan-owner-disposition:v2 -->"
DISPOSITION_PAYLOAD_KEY = "huayan_owner_disposition_v2"

ACTIONS = ("review", "decision", "correction", "cancel", "supersede",
           "acknowledge", "replan")
NEXT_STAGES = ("review", "owner-action", "correction", "cancelled",
               "superseded", "unblocked")
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")

# #2678 R1: a Convergence ``replan`` disposition carries a bounded integer
# ``additional_rounds``. V0.0 implementation authorizes exactly ONE additional
# material round per Convergence Review; no generic budget is expressible.
CONVERGENCE_REPLAN_ACTION = "replan"
CONVERGENCE_REPLAN_NEXT_STAGE = "correction"
ALLOWED_ADDITIONAL_ROUNDS = (1,)


class DispositionError(RuntimeError):
    pass


def _canonical_owner(value: Any) -> str:
    """Normalize read-old aliases and reject non-Owner/disabled profiles."""
    try:
        canonical = role_model.normalize_role_id(str(value or ""))
    except role_model.RoleModelError as exc:
        raise DispositionError(f"invalid Owner Profile: {exc}") from exc
    if role_model.role_family(canonical) != "owner":
        raise DispositionError(
            f"owner_role must be an Owner Profile, got {canonical!r}")
    if not role_model.is_enabled_profile(canonical):
        raise DispositionError(
            f"owner_role is not enabled by the Project Role Manifest: {canonical!r}")
    return canonical


def build_disposition(*, issue: int, result_id: str, dispatch_id: str,
                      head_sha: str, owner_role: str, action: str,
                      next_stage: str, human_owner_required: bool = False,
                      note: str = "", additional_rounds: int | None = None,
                      ) -> dict[str, Any]:
    if action not in ACTIONS:
        raise DispositionError(f"action {action!r} outside frozen surface")
    if next_stage not in NEXT_STAGES:
        raise DispositionError(f"next_stage {next_stage!r} outside frozen surface")
    if not _SHA_RE.fullmatch(str(head_sha or "")):
        raise DispositionError("disposition must bind exact head_sha (40-hex)")
    canonical_owner = _canonical_owner(owner_role)
    if action == "supersede" and next_stage != "superseded":
        raise DispositionError("supersede must consume into next_stage=superseded")
    if action == "cancel" and next_stage != "cancelled":
        raise DispositionError("cancel must consume into next_stage=cancelled")
    if action == "correction" and next_stage != "correction":
        raise DispositionError("correction must consume into next_stage=correction")
    # #2678 R1: Convergence replan is machine-decidable only with a bounded
    # additional_rounds budget bound into the same append-only carrier.
    if action == CONVERGENCE_REPLAN_ACTION:
        if next_stage != CONVERGENCE_REPLAN_NEXT_STAGE:
            raise DispositionError(
                "replan must consume into next_stage=correction")
        if isinstance(additional_rounds, bool) or \
                not isinstance(additional_rounds, int):
            raise DispositionError(
                "replan requires integer additional_rounds")
        if additional_rounds not in ALLOWED_ADDITIONAL_ROUNDS:
            raise DispositionError(
                f"replan additional_rounds must be one of "
                f"{ALLOWED_ADDITIONAL_ROUNDS}; got {additional_rounds!r}")
    elif additional_rounds is not None:
        raise DispositionError(
            "additional_rounds is only valid for action=replan")
    import datetime as dt
    extra: dict[str, Any] = {}
    if action == CONVERGENCE_REPLAN_ACTION:
        extra["additional_rounds"] = int(additional_rounds)
    return {
        "schema_version": 2,
        "disposition_id": str(uuid.uuid4()),
        "issue": int(issue),
        "result_id": str(result_id),
        "dispatch_id": str(dispatch_id),
        "head_sha": str(head_sha).lower(),
        "owner_role": canonical_owner,
        "action": action,
        "next_stage": next_stage,
        "human_owner_required": bool(human_owner_required),
        "note": str(note),
        **extra,
        "published_at": dt.datetime.now(dt.timezone.utc).isoformat(),
    }


def validate_disposition(disposition: dict[str, Any]) -> dict[str, Any]:
    rebuilt = dict(disposition)
    if rebuilt.get("schema_version") != 2:
        raise DispositionError("schema_version must be 2")
    for key in ("disposition_id", "result_id", "dispatch_id", "owner_role"):
        if not str(rebuilt.get(key) or "").strip():
            raise DispositionError(f"{key} required")
    if rebuilt.get("action") not in ACTIONS:
        raise DispositionError("action outside frozen surface")
    if rebuilt.get("next_stage") not in NEXT_STAGES:
        raise DispositionError("next_stage outside frozen surface")
    if not _SHA_RE.fullmatch(str(rebuilt.get("head_sha") or "")):
        raise DispositionError("head_sha must be exact 40-hex")
    # Read old / write new: historical aliases are normalized on parse.
    rebuilt["owner_role"] = _canonical_owner(rebuilt.get("owner_role"))
    # #2678 R1: replan evidence is malformed (=> fail-closed) unless it carries
    # the exact bounded budget; non-replan records must not smuggle one.
    if rebuilt.get("action") == CONVERGENCE_REPLAN_ACTION:
        extra_rounds = rebuilt.get("additional_rounds")
        if isinstance(extra_rounds, bool) or not isinstance(extra_rounds, int):
            raise DispositionError(
                "replan disposition requires integer additional_rounds")
        if extra_rounds not in ALLOWED_ADDITIONAL_ROUNDS:
            raise DispositionError(
                "replan disposition additional_rounds must be one of "
                f"{ALLOWED_ADDITIONAL_ROUNDS}; got {extra_rounds!r}")
    elif rebuilt.get("additional_rounds") is not None:
        raise DispositionError(
            "additional_rounds is only valid for action=replan")
    return rebuilt


def render_disposition(disposition: dict[str, Any]) -> str:
    normalized = validate_disposition(disposition)
    return md.render_canonical_record(DISPOSITION_MARKER,
                                      DISPOSITION_PAYLOAD_KEY, normalized)


def parse_dispositions(comments: list[dict]) -> tuple[bool, list[dict]]:
    """(readable, dispositions) — broken records fail closed."""
    return md.read_canonical_records(comments, marker=DISPOSITION_MARKER,
                                     payload_key=DISPOSITION_PAYLOAD_KEY,
                                     validate=validate_disposition)


def _binding(disposition: dict[str, Any]) -> tuple:
    return (str(disposition.get("result_id")),
            str(disposition.get("head_sha")))


def consume_generation(result: dict[str, Any], dispositions: list[dict]) -> dict | None:
    """Return the EXACT non-conflicting disposition consuming this Result.

    Conflicting (same result_id bound to different head/next-stage pairs that
    disagree) => DispositionError. None => not yet consumed.
    """
    rid = str(result.get("result_id"))
    head = str(result.get("head_sha") or "").lower()
    matches = [d for d in dispositions if _binding(d) == (rid, head)]
    if not matches:
        # a disposition bound to this result but a DIFFERENT head conflicts
        drift = [d for d in dispositions
                 if str(d.get("result_id")) == rid
                 and str(d.get("head_sha")) != head]
        if drift:
            raise DispositionError(
                "conflicting disposition: bound to drifted head")
        return None
    stages = {str(d.get("next_stage")) for d in matches}
    if len(stages) > 1:
        raise DispositionError(
            f"conflicting dispositions for one generation: {sorted(stages)}")
    return matches[0]


def select_convergence_replan(dispositions: list[dict], *, result_id: str,
                              dispatch_id: str, head_sha: str) -> dict:
    """#2678 R2.6: exactly ONE non-conflicting Convergence replan evidence.

    Bounded and fail-closed: the replan must bind the exact
    result_id/dispatch_id/head_sha triple; any second (duplicate/conflicting)
    replan binding the same triple, or any replan binding the same result with
    a drifted head/dispatch, BLOCKs.  ``None`` means "not yet authorized".
    """
    rid = str(result_id)
    head = str(head_sha or "").strip().lower()
    dispatch = str(dispatch_id or "").strip()
    replans = [d for d in (dispositions or [])
               if d.get("action") == CONVERGENCE_REPLAN_ACTION]
    if not replans:
        return None
    for prior in replans:
        if str(prior.get("result_id")) != rid:
            continue
        if str(prior.get("head_sha") or "").strip().lower() != head:
            raise DispositionError(
                "conflicting convergence replan: bound to drifted head")
        if str(prior.get("dispatch_id") or "").strip() != dispatch:
            raise DispositionError(
                "conflicting convergence replan: bound to a different dispatch")
    exact = [d for d in replans
             if str(d.get("result_id")) == rid
             and str(d.get("head_sha") or "").strip().lower() == head
             and str(d.get("dispatch_id") or "").strip() == dispatch]
    if len(exact) > 1:
        rounds = {int(d.get("additional_rounds") or 0) for d in exact}
        if len(rounds) > 1:
            raise DispositionError(
                "conflicting convergence replan: additional_rounds disagree")
        # byte-identical duplicates are the same evidence, not a conflict
        ids = {str(d.get("disposition_id")) for d in exact}
        if len(ids) > 1:
            raise DispositionError(
                "conflicting convergence replan: duplicate bindings for one "
                "generation")
    return exact[0] if exact else None


def publish_disposition(issue: int, disposition: dict[str, Any], *, repo: str,
                        gh_json: Callable[[list[str], str], Any],
                        read_comments: Callable[[int], list[dict]]) -> dict[str, Any]:
    """Append-only publication + exact readback; conflicting bindings BLOCK."""
    disposition = validate_disposition(disposition)
    readable, existing = parse_dispositions(read_comments(issue))
    if not readable:
        raise DispositionError("existing disposition facts unreadable")
    for prior in existing:
        if _binding(prior) == _binding(disposition) and \
                prior.get("owner_role") == disposition["owner_role"] and \
                prior.get("action") == disposition["action"] and \
                prior.get("next_stage") == disposition["next_stage"]:
            return {"ok": True, "idempotent": True, "disposition": prior}
        if str(prior.get("result_id")) == str(disposition["result_id"]) and \
                prior.get("next_stage") != disposition["next_stage"]:
            raise DispositionError(
                "conflicting disposition already consumed this generation")
    body = render_disposition(disposition)
    payload = gh_json(["gh", "api", f"repos/{repo}/issues/{issue}/comments",
                       "-f", f"body={body}"],
                      f"publish disposition for #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise DispositionError("disposition write did not return identity")
    readable, reread = parse_dispositions(read_comments(issue))
    if not readable:
        raise DispositionError("post-write disposition readback unreadable")
    for d in reread:
        if d.get("disposition_id") == disposition["disposition_id"]:
            return {"ok": True, "idempotent": False,
                    "comment_id": payload.get("id"), "disposition": d}
    raise DispositionError("post-write disposition readback missing")


def main(argv: list[str] | None = None) -> int:
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    args = p.parse_args(argv)
    print(json.dumps({"ok": False,
                      "error": "CLI requires live injected transport"},
                     ensure_ascii=False))
    return 2


if __name__ == "__main__":
    sys.exit(main())
