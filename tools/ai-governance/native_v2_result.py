#!/usr/bin/env python3
"""Result v2 — immutable canonical Developer outcome records (RB-03).

Frozen status surface (Stage-1 design): ``waiting-review | blocked |
needs-decision | failed-mechanical``.  Every record is bound to
issue/work_goal/package/dispatch/round/agent; ``active_pr``/``head_sha`` are
required exactly when a delivery PR exists/applicable.  A completed-looking
prose string may never override the machine fields.
"""
from __future__ import annotations

import datetime
import json
import re
import sys
import uuid
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import markdown as md  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

#: Append-only Result v2 wire format (mirrors self_discovery_core extraction).
RESULT_V2_MARKER = "<!-- huayan-result:v2 -->"
RESULT_V2_PAYLOAD_KEY = "huayan_result_v2"

STATUS_WAITING_REVIEW = wc.RESULT_WAITING_REVIEW
STATUS_BLOCKED = wc.RESULT_BLOCKED
STATUS_NEEDS_DECISION = wc.RESULT_NEEDS_DECISION
STATUS_FAILED_MECHANICAL = wc.RESULT_FAILED_MECHANICAL
RESULT_STATUSES = wc.RESULT_STATUSES

_SHA_RE = re.compile(r"^[0-9a-f]{40}$")

#: Frozen owner-action routing per status (packet §Result contract).
STATUS_ROUTING = {
    STATUS_WAITING_REVIEW: {"owner_action_required": True,
                            "action_type": "review", "blocking": False},
    STATUS_NEEDS_DECISION: {"owner_action_required": True,
                            "action_type": "decision", "blocking": True},
    STATUS_BLOCKED: {"owner_action_required": True,
                     "action_type": "technical-block", "blocking": True},
    STATUS_FAILED_MECHANICAL: {"owner_action_required": True,
                               "action_type": "mechanical-recovery",
                               "blocking": True},
}


class ResultV2Error(RuntimeError):
    """Raised for malformed Results or non-conforming publication facts."""


def build_result(*, issue: int, work_goal_id: str, package_id: str,
                 dispatch_id: str, status: str, round: int, agent_id: str,
                 evidence: dict[str, Any],
                 active_pr: int | None = None, head_sha: str | None = None,
                 owner_role: str = "", question_or_action: str = "",
                 recommended_next_action: str = "",
                 required_evidence: Any = None,
                 authorized_na: dict | None = None) -> dict[str, Any]:
    """Assemble a schema-exact Result v2 (routing fields frozen by status).

    #2686 Required end-state #3: publication CONSUMES the canonical
    required-evidence projection (a Work Control task fact) through the ONE
    evaluator; the Developer submits PASS/BLOCKED evidence only, and the verdict
    is recorded inside the existing ``evidence`` object.  A publication without
    any canonical manifest stays explicitly ``EVIDENCE-NO-REQUIREMENTS``.
    """
    if status not in RESULT_STATUSES:
        raise ResultV2Error(f"status {status!r} outside frozen surface")
    if not isinstance(evidence, dict) or not evidence:
        raise ResultV2Error("evidence must be a non-empty JSON object")
    for key, value in evidence.items():
        if not isinstance(key, str) or not key.strip():
            raise ResultV2Error("evidence keys must be non-empty strings")
        if value is None:
            raise ResultV2Error(f"evidence {key!r} must not be null")
    evidence = dict(evidence)
    verdict = wc.evaluate_required_evidence(required_evidence or (), evidence,
                                            authorized_na=authorized_na)
    if required_evidence is not None:
        evidence[wc.MANDATORY_EVIDENCE_KEY] = verdict
    if status == STATUS_WAITING_REVIEW and not verdict["ok"]:
        raise ResultV2Error(f"{verdict['verdict']}: {verdict['reason']}")
    if status == STATUS_WAITING_REVIEW:
        if not isinstance(active_pr, int) or active_pr <= 0:
            raise ResultV2Error("waiting-review requires exact active_pr")
        if not _SHA_RE.fullmatch(str(head_sha or "")):
            raise ResultV2Error("waiting-review requires exact head_sha (40-hex)")
    else:
        # pre-PR terminals carry NO PR/head identity (nothing was delivered)
        if active_pr is not None or head_sha:
            raise ResultV2Error(
                f"{status} is pre-PR and must not carry PR/head identity")
    routing = dict(STATUS_ROUTING[status])
    result = {
        "schema_version": 2,
        "result_id": str(uuid.uuid4()),
        "issue": int(issue),
        "work_goal_id": str(work_goal_id),
        "package_id": str(package_id),
        "dispatch_id": str(dispatch_id),
        "status": status,
        "round": int(round),
        "agent_id": str(agent_id),
        "published_at": _utcnow_iso(),
        "evidence": dict(evidence),
        "active_pr": active_pr,
        "head_sha": (str(head_sha).lower() if head_sha else None),
        "owner_role": str(owner_role),
        "question_or_action": str(question_or_action),
        "recommended_next_action": str(recommended_next_action),
    }
    result.update(routing)
    return result


def _utcnow_iso() -> str:
    import datetime as dt
    return dt.datetime.now(dt.timezone.utc).isoformat()


def validate_result(result: dict[str, Any]) -> dict[str, Any]:
    """Exact post-render validation (defense in depth)."""
    rebuilt = dict(result)
    if rebuilt.get("status") not in RESULT_STATUSES:
        raise ResultV2Error("status outside frozen surface")
    if rebuilt.get("schema_version") != 2:
        raise ResultV2Error("schema_version must be 2")
    for key in ("result_id", "work_goal_id", "package_id", "dispatch_id",
                "agent_id"):
        if not str(rebuilt.get(key) or "").strip():
            raise ResultV2Error(f"{key} required")
    if not isinstance(rebuilt.get("issue"), int) or rebuilt["issue"] <= 0:
        raise ResultV2Error("issue must be positive")
    if not isinstance(rebuilt.get("round"), int) or rebuilt["round"] <= 0:
        raise ResultV2Error("round must be positive")
    # #2686: a recorded required-evidence block re-evaluates with the SAME
    # canonical evaluator (tamper/omission detection); historical records
    # without a block stay compatible.
    evidence = rebuilt.get("evidence")
    if isinstance(evidence, dict) and wc.MANDATORY_EVIDENCE_KEY in evidence:
        verdict = wc.verify_mandatory_evidence(evidence)
        if not verdict["ok"]:
            raise ResultV2Error(f"{verdict['verdict']}: {verdict['reason']}")
    return rebuilt


def render_result(result: dict[str, Any]) -> str:
    validate_result(result)
    return md.render_canonical_record(RESULT_V2_MARKER, RESULT_V2_PAYLOAD_KEY,
                                      result)


def parse_results(comments: list[dict]) -> tuple[bool, list[dict]]:
    """(readable, results) — present-but-broken records fail closed."""
    return md.read_canonical_records(comments, marker=RESULT_V2_MARKER,
                                     payload_key=RESULT_V2_PAYLOAD_KEY,
                                     validate=validate_result)


def current_dispatch_result(results: list[dict],
                            dispatch_id: str) -> tuple[dict | None, str | None]:
    matches = [r for r in results
               if str(r.get("dispatch_id") or "") == dispatch_id]
    if len(matches) > 1:
        return None, "RESULT-CONFLICT"
    return (matches[0] if matches else None), None


# --------------------------------------------------------------------------- #
# #2669 C1: ONE canonical deterministic Claim/Result ordering classification,
# shared by the production session path and the Owner pre-delivery recovery
# path so the two can never drift apart.
# --------------------------------------------------------------------------- #
#: Claim predates the terminal Result: valid history of the OLD dispatch.
CLAIM_PRE_TERMINAL = "pre-terminal-valid-history"
#: Claim postdates the terminal Result: late/stale, never execution authority.
CLAIM_LATE_STALE = "late-stale-inactive"
#: Ordering cannot be proven deterministically; callers must fail closed.
CLAIM_ORDERING_AMBIGUOUS = "ambiguous-ordering"


def _parse_utc_iso(value: Any):
    """Normalize an ISO-8601 timestamp to an aware UTC datetime.

    Returns ``None`` for missing, blank, unparsable or timezone-naive input so
    every caller fails closed instead of guessing an ordering from prose or
    from GitHub comment ordering.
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


def classify_claim_result_ordering(claim: dict[str, Any] | None,
                                   result: dict[str, Any] | None,
                                   ) -> tuple[str, str]:
    """Classify one Claim against one terminal Result (#2669 C1).

    Returns ``(classification, reason)`` where classification is one of
    :data:`CLAIM_PRE_TERMINAL`, :data:`CLAIM_LATE_STALE` or
    :data:`CLAIM_ORDERING_AMBIGUOUS`.

    ``claimed_at < published_at``  -> ``pre-terminal-valid-history``
    ``claimed_at > published_at``  -> ``late-stale-inactive``
    equal / missing / unparsable / timezone-ambiguous -> ``ambiguous-ordering``
    (fail closed; never guessed).
    """
    claimed_at = _parse_utc_iso((claim or {}).get("claimed_at"))
    published_at = _parse_utc_iso((result or {}).get("published_at"))
    if claimed_at is None or published_at is None:
        return (CLAIM_ORDERING_AMBIGUOUS,
                "Claim/Result timestamps missing, unparsable or "
                "timezone-ambiguous; ordering cannot be proven")
    if claimed_at < published_at:
        return (CLAIM_PRE_TERMINAL,
                "Claim predates the terminal Result "
                "(valid history of the old dispatch)")
    if claimed_at > published_at:
        return (CLAIM_LATE_STALE,
                "Claim postdates the terminal Result (late/stale)")
    return (CLAIM_ORDERING_AMBIGUOUS,
            "Claim and Result timestamps are exactly equal; ordering ambiguous")


def _semantics(result: dict[str, Any]) -> dict[str, Any]:
    """Semantic projection for exact-duplicate/readback comparison."""
    return {k: v for k, v in result.items()
            if k not in ("result_id", "published_at")}


def is_result_rebind_generation(control) -> bool:
    """#2672: True only for an Owner ``result-rebind`` generation.

    A result-rebind generation is a correction-mode generation whose
    ``correction.instruction_ref`` carries the reserved marker
    ``result-rebind:<exact-pass-review-id>`` (written by
    ``prepare_result_rebind``). Ordinary correction generations (same
    ``mode=correction`` with ``{pr, reviewed_head, instruction_ref}`` but
    WITHOUT the marker) must never be treated as rebind, so their legitimate
    changed-head waiting-review publications stay legal (review 5140233339).
    """
    if control is None:
        return False
    corr = getattr(control, "correction", None) or {}
    ref = str(corr.get("instruction_ref") or "")
    return ref.startswith("result-rebind:")


def _require_rebind_binding(issue_data: dict, result: dict[str, Any], *,
                            repo: str,
                            gh_json: Callable[[list[str], str], Any]) -> None:
    """#2672 R2: a waiting-review Result published under a correction/rebind
    generation must bind exactly the authorized PR/head with zero source
    mutation after the reviewed head. Frozen Result schema/status unchanged;
    fresh/resume generations and non-waiting-review Results are unaffected.
    """
    from agent_governance import work_control_v2 as _wc

    control, _code, _diag = _wc.parse_work_control(str(issue_data.get("body") or ""))
    if not is_result_rebind_generation(control):
        return
    if str(result.get("status")) != _wc.RESULT_WAITING_REVIEW:
        return
    corr = control.correction or {}
    if int(result.get("active_pr") or 0) != int(corr.get("pr") or 0):
        raise ResultV2Error(
            "rebind Result must bind the authorized correction PR "
            f"#{corr.get('pr')}; got {result.get('active_pr')!r}")
    head = str(result.get("head_sha") or "").strip().lower()
    reviewed = str(corr.get("reviewed_head") or "").strip().lower()
    if head != reviewed:
        raise ResultV2Error(
            "rebind Result must bind the reviewed head "
            f"{reviewed[:12]}; got {head[:12] or 'none'}")
    live = gh_json(["gh", "api", f"repos/{repo}/pulls/{int(corr.get('pr'))}"],
                   "rebind live PR read")
    live_head = str((live.get("head") or {}).get("sha") or "").strip().lower()
    if live_head != reviewed:
        raise ResultV2Error(
            "rebind live PR head drifted from the reviewed head; source "
            "mutation after the reviewed head is forbidden")


def publish_result(issue: int, result: dict[str, Any], *, repo: str,
                   gh_json: Callable[[list[str], str], Any],
                   read_comments: Callable[[int], list[dict]] | None = None,
                   read_issue: Callable[[int], dict] | None = None,
                   expected_revision: int | None = None,
                   prepared_control: Any | None = None) -> dict[str, Any]:
    """Publish a canonical Result append-only.

    #2687 R2-2: revision equality is **mandatory** at the publication boundary.
    ``revision`` is an auditable record counter that can advance while
    ``dispatch_id`` stays the same, so a Result prepared against revision N must
    never be appended onto revision N+k.  Callers supply the revision they
    prepared against either explicitly (``expected_revision``) or by handing over
    the Work Control they prepared from (``prepared_control``).  Supplying
    neither is refused outright: an unbound append would silently reintroduce the
    same-dispatch revision-drift hole the guard exists to close.
    """
    """Append-only canonical publication + exact post-write semantic readback.

    Exact semantic duplicate is idempotent. The task Issue must remain OPEN.

    #2687 R2: the publication boundary is **re-verified against fresh canonical
    facts immediately before the append** so that a Result cannot be published
    against a Work Control that changed while it was being prepared.  In
    particular the mandatory-evidence requirements recorded in the Result must
    equal the projection of the CURRENT control; if the requirement manifest
    changed, the writer is not called at all (zero append) rather than appending
    a Result whose recorded evidence block no longer matches canonical facts.

    Ordering guarantee: no write is issued unless the fresh pre-write facts still
    agree with the Result being published.
    """
    if expected_revision is None and prepared_control is not None:
        expected_revision = getattr(prepared_control, "revision", None)
    if expected_revision is None:
        raise ResultV2Error(
            "revision binding is mandatory at the publication boundary: pass "
            "expected_revision (or prepared_control) so a Result prepared for "
            "one revision can never be appended onto a moved revision")
    validate_result(result)
    read_comments = read_comments or (lambda i: fetch_comments(i, gh_json))
    read_issue = read_issue or (lambda i: read_issue_via_gh(i, gh_json))
    issue_data = read_issue(issue)
    if str(issue_data.get("state")) != "open":
        raise ResultV2Error("task Issue must remain OPEN to publish a Result")
    _require_rebind_binding(issue_data, result, repo=repo, gh_json=gh_json)
    _require_fresh_publication_binding(
        issue_data, result, expected_revision=int(expected_revision),
        read_body=lambda: read_issue_body_via_gh(issue, gh_json))
    existing_readable, existing = parse_results(read_comments(issue))
    if not existing_readable:
        raise ResultV2Error("existing Result facts unreadable; refuse to append")
    current, conflict = current_dispatch_result(existing, result["dispatch_id"])
    if conflict:
        raise ResultV2Error(conflict)
    if current is not None:
        if _semantics(current) == _semantics(result):
            return {"ok": True, "idempotent": True, "result": current}
        raise ResultV2Error(
            "conflicting immutable Result already exists for dispatch")
    body = render_result(result)
    payload = gh_json(
        ["gh", "api", f"repos/{repo}/issues/{issue}/comments",
         "-f", f"body={body}"],
        f"publish Result v2 for #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise ResultV2Error("Result write did not return comment identity")
    reread_readable, reread = parse_results(read_comments(issue))
    if not reread_readable:
        raise ResultV2Error("post-write Result readback unreadable")
    current, conflict = current_dispatch_result(reread, result["dispatch_id"])
    if conflict or current is None:
        raise ResultV2Error(conflict or "post-write Result readback missing")
    if _semantics(current) != _semantics(result):
        raise ResultV2Error("post-write semantic readback mismatch")
    return {"ok": True, "idempotent": False, "comment_id": payload.get("id"),
            "result": current}


#: Fields of the canonical Work Control that a Result binds to at publication.
#: A drift in any field the Result actually records means it was prepared
#: against a superseded generation and must not be appended.
_BINDING_FIELDS = ("work_goal_id", "package_id", "dispatch_id", "round")


def _require_fresh_publication_binding(issue_data: dict[str, Any],
                                       result: dict[str, Any],
                                       *,
                                       expected_revision: int | None = None,
                                       read_body: Callable[[], str] | None = None
                                       ) -> None:
    """Fail closed when the fresh control no longer matches the Result.

    Zero-append guarantee: this runs *before* the write, so a mismatch means the
    writer is never called.  Three distinct checks apply:

    1. **Generation binding** -- the Result's work-goal/package/dispatch/round
       must match the control currently on the Issue.  A superseded generation
       raises ``RESULT-PUBLICATION-STALE``.
    2. **Revision binding** -- ``revision`` is an *auditable record counter* that
       can advance while ``dispatch_id`` stays the same (e.g.
       ``repair-executor-profile`` keeps the dispatch and bumps the revision).
       A Result carries no ``revision`` field of its own, so the caller supplies
       the revision it prepared against; if the live revision has moved on, the
       Result is stale even though the dispatch still matches.  A drift raises
       ``RESULT-PUBLICATION-STALE``.
    3. **Evidence manifest binding** -- the mandatory-evidence requirements
       recorded in the Result must equal the projection of the current control.
       A changed manifest raises ``EVIDENCE-SOURCE-MISMATCH`` so that a Result
       can never record a requirement set the canonical facts no longer imply.

    ``read_body`` supplies the Issue body when the caller's ``read_issue`` does
    not return one (the canonical transport reader reads metadata only), so the
    verification applies without widening the existing reader contract.
    """
    from agent_governance import work_control_v2 as wc

    body = str((issue_data or {}).get("body") or "")
    if not body and read_body is not None:
        body = str(read_body() or "")
    control, code, diag = wc.parse_work_control(body)
    if code != wc.WC2_OK or control is None:
        raise ResultV2Error(
            f"RESULT-PUBLICATION-UNREADABLE: fresh Work Control unreadable "
            f"({code}: {diag})")

    for field in _BINDING_FIELDS:
        recorded = getattr(control, field, None)
        expected = result.get(field)
        if expected is None:
            continue
        if str(recorded) != str(expected):
            # A Result is immutable and dispatch-scoped: one prepared for an
            # older dispatch can never be bound to the dispatch that is live
            # now, so the append is refused before the writer is ever called.
            raise ResultV2Error(
                f"RESULT-PUBLICATION-STALE: {field} drifted from "
                f"{expected!r} to {recorded!r}; an immutable Result cannot "
                f"bind a moved dispatch; refusing to append")

    if expected_revision is not None:
        if int(control.revision) != int(expected_revision):
            raise ResultV2Error(
                f"RESULT-PUBLICATION-STALE: revision drifted from "
                f"{expected_revision!r} to {control.revision!r} "
                "(same dispatch, superseded generation); refusing to append")

    recorded_block = (result.get(wc.MANDATORY_EVIDENCE_KEY) or {})
    if isinstance(recorded_block, dict) and recorded_block:
        recorded_reqs = [dict(r) for r in (recorded_block.get("requirements") or ())]
        if recorded_reqs != list(wc.required_evidence_projection(control)):
            raise ResultV2Error(
                "EVIDENCE-SOURCE-MISMATCH: recorded requirements differ from "
                "fresh canonical facts; refusing to append")


def fetch_comments(issue: int, gh_json: Callable[[list[str], str], Any]) -> list[dict]:
    from native_v2 import fetch_comments as _fetch
    return _fetch(issue, gh_json)


def read_issue_via_gh(issue: int, gh_json: Callable[[list[str], str], Any]) -> dict:
    from native_v2 import read_issue as _read
    return _read(issue, gh_json)


def read_issue_body_via_gh(issue: int,
                           gh_json: Callable[[list[str], str], Any]) -> str:
    """The Issue body text, for the fresh publication-binding verification.

    Kept separate from :func:`read_issue_via_gh` because the metadata reader
    does not request ``body``; the publication boundary needs the Work Control
    text itself to prove the Result still matches canonical facts.
    """
    from native_v2 import read_issue_body as _read_body
    return _read_body(issue, gh_json)
