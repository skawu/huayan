#!/usr/bin/env python3
"""Acceptance Decision — append-only PASS/FAIL evidence (RB-04, #2577).

Only the configured Acceptance Role may author a verdict. The decision binds
issue/result_id/dispatch/PR/head EXACTLY to the current-dispatch Result; a
merged or open PR is a delivery fact and NEVER an Acceptance PASS. Stale or
conflicting decisions BLOCK; exact duplicates are idempotent.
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

from agent_governance import work_control_v2 as wc  # noqa: E402


class AcceptanceError(RuntimeError):
    pass


def build_decision(*, issue: int, result_id: str, dispatch_id: str,
                   active_pr: int, head_sha: str, acceptance_role: str,
                   verdict: str, evidence_refs: list[str] | None = None,
                   note: str = "", result: dict[str, Any] | None = None,
                   ) -> dict[str, Any]:
    verdict = str(verdict or "").upper()
    if verdict not in VERDICTS:
        raise AcceptanceError("verdict must be PASS|FAIL")
    if not isinstance(active_pr, int) or active_pr <= 0:
        raise AcceptanceError("acceptance must bind exact active_pr")
    if not _SHA_RE.fullmatch(str(head_sha or "")):
        raise AcceptanceError("acceptance must bind exact head_sha (40-hex)")
    if not str(acceptance_role or "").strip():
        raise AcceptanceError("acceptance_role required")
    # #2686: Acceptance CONSUMES the same canonical mandatory-evidence evaluator
    # as Result publication; a failing verdict can never be signed.
    refs = [str(r) for r in (evidence_refs or [])]
    if result is not None:
        verdict_facts = wc.evaluate_recorded_mandatory_evidence(
            result.get("evidence"))
        if not verdict_facts.ok:
            raise AcceptanceError(
                f"{verdict_facts.code}: {verdict_facts.reason}")
        refs.append("mandatory-evidence=" + verdict_facts.code)
    import datetime as dt
    return {
        "schema_version": 2,
        "decision_id": str(uuid.uuid4()),
        "issue": int(issue),
        "result_id": str(result_id),
        "dispatch_id": str(dispatch_id),
        "active_pr": int(active_pr),
        "head_sha": str(head_sha).lower(),
        "acceptance_role": str(acceptance_role),
        "verdict": verdict,
        "evidence_refs": refs,
        "note": str(note),
        "decided_at": dt.datetime.now(dt.timezone.utc).isoformat(),
    }


def validate_decision(decision: dict[str, Any]) -> dict[str, Any]:
    if decision.get("schema_version") != 2:
        raise AcceptanceError("schema_version must be 2")
    if decision.get("verdict") not in VERDICTS:
        raise AcceptanceError("verdict must be PASS|FAIL")
    for key in ("decision_id", "result_id", "dispatch_id", "acceptance_role"):
        if not str(decision.get(key) or "").strip():
            raise AcceptanceError(f"{key} required")
    if not isinstance(decision.get("active_pr"), int) or decision["active_pr"] <= 0:
        raise AcceptanceError("active_pr must bind exact PR")
    if not _SHA_RE.fullmatch(str(decision.get("head_sha") or "")):
        raise AcceptanceError("head_sha must be exact 40-hex")
    return decision


def render_decision(decision: dict[str, Any]) -> str:
    validate_decision(decision)
    payload = {ACCEPTANCE_PAYLOAD_KEY: decision}
    return (f"{ACCEPTANCE_MARKER}\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def parse_decisions(comments: list[dict]) -> tuple[bool, list[dict]]:
    out: list[dict] = []
    readable = True
    for comment in comments or []:
        body = str((comment or {}).get("body") or "")
        hits = [m.start() for m in re.finditer(re.escape(ACCEPTANCE_MARKER), body)]
        if not hits:
            continue
        if len(hits) > 1:
            readable = False
            continue
        fence = re.search(r"```json\s*(\{.*?\})\s*```", body[hits[0]:], re.DOTALL)
        if not fence:
            readable = False
            continue
        try:
            payload = json.loads(fence.group(1))
            data = payload[ACCEPTANCE_PAYLOAD_KEY]
            validate_decision(data)
        except (json.JSONDecodeError, KeyError, AcceptanceError, TypeError):
            readable = False
            continue
        out.append(data)
    return readable, out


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
                     read_comments: Callable[[int], list[dict]]) -> dict[str, Any]:
    """Publish with full Authority + binding + conflict proof.

    - only the configured Acceptance Role may author;
    - the decision must bind the exact current Result (result_id/dispatch/
      PR/head);
    - stale or conflicting existing decisions BLOCK.
    """
    validate_decision(decision)
    if str(decision.get("acceptance_role")) != str(configured_acceptance_role):
        raise AcceptanceError(
            f"publishing role {decision.get('acceptance_role')!r} is not the "
            f"configured Acceptance Role {configured_acceptance_role!r}")
    if str(decision.get("result_id")) != str(current_result.get("result_id")) \
            or str(decision.get("dispatch_id")) != str(current_result.get("dispatch_id")) \
            or int(decision.get("active_pr") or 0) != int(current_result.get("active_pr") or 0) \
            or str(decision.get("head_sha")) != str(current_result.get("head_sha") or "").lower():
        raise AcceptanceError(
            "acceptance decision does not bind the exact current Result")
    # #2686: the binding Result's mandatory evidence is re-evaluated with the
    # ONE canonical evaluator BEFORE signing (fail-closed on tamper/omission).
    verdict_facts = wc.evaluate_recorded_mandatory_evidence(
        current_result.get("evidence"))
    if not verdict_facts.ok:
        raise AcceptanceError(f"{verdict_facts.code}: {verdict_facts.reason}")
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
