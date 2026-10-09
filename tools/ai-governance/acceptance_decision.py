#!/usr/bin/env python3
"""Acceptance Decision — append-only PASS/FAIL evidence (RB-04, #2577).

Only the configured Acceptance Owner Profile may author a verdict. Legacy
``HR-*`` owner aliases are accepted only as read-old compatibility input and
are normalized immediately; every newly built/rendered Acceptance record emits
only canonical ``OWNER.*`` profile IDs.

The decision binds issue/result_id/dispatch/PR/head EXACTLY to the
current-dispatch Result; a merged or open PR is a delivery fact and NEVER an
Acceptance PASS. Stale or conflicting decisions BLOCK; exact duplicates are
idempotent.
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

ACCEPTANCE_MARKER = "<!-- huayan-acceptance:v2 -->"
ACCEPTANCE_PAYLOAD_KEY = "huayan_acceptance_v2"
VERDICTS = ("PASS", "FAIL")
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")

from agent_governance import markdown as md  # noqa: E402
from agent_governance import roles as role_model  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

import native_v2_roles as nvr_roles  # noqa: E402

MANDATORY_EVIDENCE = wc.MANDATORY_EVIDENCE_KEY


class AcceptanceError(RuntimeError):
    pass


def _canonical_acceptance_owner(value: Any) -> str:
    """Normalize read-old Owner aliases and reject non-Owner/disabled profiles."""
    try:
        canonical = role_model.normalize_role_id(str(value or ""))
    except role_model.RoleModelError as exc:
        raise AcceptanceError(f"invalid acceptance Owner Profile: {exc}") from exc
    if role_model.role_family(canonical) != "owner":
        raise AcceptanceError(
            f"acceptance_role must be an Owner Profile, got {canonical!r}")
    if not role_model.is_enabled_profile(canonical):
        raise AcceptanceError(
            f"acceptance_role is not enabled by the Project Role Manifest: {canonical!r}")
    return canonical


def required_evidence_verdict(result: dict[str, Any], *, control: Any = None,
                              authority_facts: Any = None, ownership: Any = None,
                              issue: int = 0) -> dict[str, Any]:
    """Re-evaluate a binding Result's required evidence (fail-closed).

    The recorded requirements must equal the canonical task-fact projection
    (when the canonical control is supplied) and every recorded N/A waiver must
    resolve to an existing Owner/Acceptance authority fact.
    """
    verdict = wc.verify_mandatory_evidence(result.get("evidence"), control)
    if not verdict["ok"]:
        raise AcceptanceError(f"{verdict['verdict']}: {verdict['reason']}")
    if verdict["waived"]:
        block = (result.get("evidence") or {}).get(MANDATORY_EVIDENCE) or {}
        ok, why = nvr_roles.verify_na_authority(
            block.get("requirements") or (), block.get("authorized_na") or {},
            authority_facts, ownership=ownership, issue=issue)
        if not ok:
            raise AcceptanceError(why)
    return verdict


def build_decision(*, issue: int, result_id: str, dispatch_id: str,
                   active_pr: int, head_sha: str, acceptance_role: str,
                   verdict: str, evidence_refs: list[str] | None = None,
                   note: str = "", result: dict[str, Any] | None = None,
                   control: Any = None, authority_facts: Any = None,
                   ownership: Any = None) -> dict[str, Any]:
    verdict = str(verdict or "").upper()
    if verdict not in VERDICTS:
        raise AcceptanceError("verdict must be PASS|FAIL")
    if not isinstance(active_pr, int) or active_pr <= 0:
        raise AcceptanceError("acceptance must bind exact active_pr")
    if not _SHA_RE.fullmatch(str(head_sha or "")):
        raise AcceptanceError("acceptance must bind exact head_sha (40-hex)")
    canonical_role = _canonical_acceptance_owner(acceptance_role)
    # #2686: Acceptance CONSUMES the same canonical evaluator as publication;
    # a failing verdict (or an N/A waiver without canonical Authority) can never
    # be signed.
    refs = [str(r) for r in (evidence_refs or [])]
    if result is not None:
        refs.append("mandatory-evidence=" + required_evidence_verdict(
            result, control=control, authority_facts=authority_facts,
            ownership=ownership, issue=issue)["verdict"])
    import datetime as dt
    return {
        "schema_version": 2,
        "decision_id": str(uuid.uuid4()),
        "issue": int(issue),
        "result_id": str(result_id),
        "dispatch_id": str(dispatch_id),
        "active_pr": int(active_pr),
        "head_sha": str(head_sha).lower(),
        "acceptance_role": canonical_role,
        "verdict": verdict,
        "evidence_refs": refs,
        "note": str(note),
        "decided_at": dt.datetime.now(dt.timezone.utc).isoformat(),
    }


def validate_decision(decision: dict[str, Any]) -> dict[str, Any]:
    rebuilt = dict(decision)
    if rebuilt.get("schema_version") != 2:
        raise AcceptanceError("schema_version must be 2")
    if rebuilt.get("verdict") not in VERDICTS:
        raise AcceptanceError("verdict must be PASS|FAIL")
    for key in ("decision_id", "result_id", "dispatch_id", "acceptance_role"):
        if not str(rebuilt.get(key) or "").strip():
            raise AcceptanceError(f"{key} required")
    if not isinstance(rebuilt.get("active_pr"), int) or rebuilt["active_pr"] <= 0:
        raise AcceptanceError("active_pr must bind exact PR")
    if not _SHA_RE.fullmatch(str(rebuilt.get("head_sha") or "")):
        raise AcceptanceError("head_sha must be exact 40-hex")
    # Read old / write new: historical aliases are normalized on parse, so all
    # downstream comparisons consume a canonical Owner Profile projection.
    rebuilt["acceptance_role"] = _canonical_acceptance_owner(
        rebuilt.get("acceptance_role"))
    return rebuilt


def render_decision(decision: dict[str, Any]) -> str:
    normalized = validate_decision(decision)
    return md.render_canonical_record(ACCEPTANCE_MARKER,
                                      ACCEPTANCE_PAYLOAD_KEY, normalized)


def parse_decisions(comments: list[dict]) -> tuple[bool, list[dict]]:
    return md.read_canonical_records(comments, marker=ACCEPTANCE_MARKER,
                                     payload_key=ACCEPTANCE_PAYLOAD_KEY,
                                     validate=validate_decision)


def decision_for(result: dict[str, Any],
                 decisions: list[dict]) -> dict[str, Any] | None:
    """The exact decision for this Result binding (stale/conflict => error)."""
    rid = str(result.get("result_id"))
    head = str(result.get("head_sha") or "").lower()
    matches = [d for d in decisions if str(d.get("result_id")) == rid]
    if not matches:
        return None
    for d in matches:
        if str(d.get("head_sha")) != head or \
                int(d.get("active_pr") or 0) != int(result.get("active_pr") or 0):
            raise AcceptanceError(
                "stale acceptance decision bound to drifted PR/head")
    verdicts = {str(d.get("verdict")) for d in matches}
    if len(verdicts) > 1:
        raise AcceptanceError(f"conflicting verdicts {sorted(verdicts)}")
    return matches[0]


def publish_decision(issue: int, decision: dict[str, Any], *, repo: str,
                     configured_acceptance_role: str,
                     current_result: dict[str, Any],
                     gh_json: Callable[[list[str], str], Any],
                     read_comments: Callable[[int], list[dict]],
                     control: Any = None, authority_facts: Any = None,
                     ownership: Any = None) -> dict[str, Any]:
    """Publish with full Authority + binding + conflict proof.

    - only the configured Acceptance Owner Profile may author;
    - both writer input and configured legacy alias input normalize to canonical
      Owner Profiles before comparison;
    - the decision must bind the exact current Result (result_id/dispatch/
      PR/head);
    - stale or conflicting existing decisions BLOCK.
    """
    decision = validate_decision(decision)
    configured_role = _canonical_acceptance_owner(configured_acceptance_role)
    if decision["acceptance_role"] != configured_role:
        raise AcceptanceError(
            f"publishing role {decision['acceptance_role']!r} is not the "
            f"configured Acceptance Owner Profile {configured_role!r}")
    if str(decision.get("result_id")) != str(current_result.get("result_id")) \
            or str(decision.get("dispatch_id")) != str(current_result.get("dispatch_id")) \
            or int(decision.get("active_pr") or 0) != int(current_result.get("active_pr") or 0) \
            or str(decision.get("head_sha")) != str(current_result.get("head_sha") or "").lower():
        raise AcceptanceError(
            "acceptance decision does not bind the exact current Result")
    # #2686: the binding Result's required evidence is re-evaluated BEFORE
    # signing (fail-closed on tamper/omission, requirement drift, or an N/A
    # waiver without a canonical Authority fact).
    required_evidence_verdict(current_result, control=control,
                              authority_facts=authority_facts,
                              ownership=ownership, issue=issue)
    readable, existing = parse_decisions(read_comments(issue))
    if not readable:
        raise AcceptanceError("existing acceptance facts unreadable")
    prior = decision_for(current_result, existing)
    if prior is not None:
        if prior.get("verdict") == decision["verdict"]:
            return {"ok": True, "idempotent": True, "decision": prior}
        raise AcceptanceError("conflicting verdict for the current Result")
    body = render_decision(decision)
    payload = gh_json(["gh", "api", f"repos/{repo}/issues/{issue}/comments",
                       "-f", f"body={body}"],
                      f"publish acceptance for #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise AcceptanceError("acceptance write did not return identity")
    readable, reread = parse_decisions(read_comments(issue))
    if not readable:
        raise AcceptanceError("post-write acceptance readback unreadable")
    current = decision_for(current_result, reread)
    if current is None or current.get("decision_id") != decision["decision_id"]:
        raise AcceptanceError("post-write acceptance readback mismatch")
    return {"ok": True, "idempotent": False, "comment_id": payload.get("id"),
            "decision": current}


def main(argv: list[str] | None = None) -> int:
    print(json.dumps({"ok": False,
                      "error": "CLI requires live injected transport"},
                     ensure_ascii=False))
    return 2


if __name__ == "__main__":
    sys.exit(main())
