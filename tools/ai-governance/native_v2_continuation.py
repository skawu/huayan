#!/usr/bin/env python3
"""Developer execution context + fresh continuation + same-session loop (RB-03).

The execution context is dispatch-bound and NON-terminal: it is a resume
contract derived from canonical GitHub facts, never an Authority of its own.
After any canonical Result that releases Developer occupancy, the SAME generic
session re-enters the ONE global resolver and continues the next eligible
Ready task until the queue is empty — no Human relay between tasks.
"""
from __future__ import annotations

import json
import sys
import uuid
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_claim_arbitration as cca  # noqa: E402
import native_v2_result as nvr  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# #2687 R2 / task C: identity resolves from the single governance profile; this
# production consumer must not carry its own repository literal.
REPO = repository_profile.repository()


class ContinuationError(RuntimeError):
    pass


def _current_dispatch_claims(claims: list[dict], dispatch_id: str) -> list[dict]:
    """Historical Claim generations never participate in current arbitration."""
    return [claim for claim in (claims or [])
            if str((claim or {}).get("dispatch_id") or "") == str(dispatch_id)]


# --------------------------------------------------------------------------- #
# Claim v2 append (Design edge 2: READY -> EXECUTING, Developer)
# --------------------------------------------------------------------------- #
def build_claim_v2(control: wc.WorkControlV2, *, agent_id: str,
                   start_sha: str, lease_hours: int = 48) -> dict[str, Any]:
    import datetime as dt
    now = dt.datetime.now(dt.timezone.utc)
    return {
        "schema_version": 2,
        "claim_id": str(uuid.uuid4()),
        "issue": control.issue,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "agent_id": agent_id,
        "claimed_at": now.isoformat(),
        "lease_until": (now + dt.timedelta(hours=lease_hours)).isoformat(),
        "round": control.round,
        "start_sha": str(start_sha).lower(),
    }


def publish_claim_v2(issue: int, claim: dict[str, Any], *, repo: str,
                     gh_json: Callable[[list[str], str], Any],
                     read_comments: Callable[[int], list[dict]] | None = None,
                     ) -> dict[str, Any]:
    """Append Claim v2, exact reread, then arbitrate only its dispatch."""
    read_comments = read_comments or (lambda i: nvr.fetch_comments(i, gh_json))
    inner = cca.validate_claim_v2(claim)
    body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
            + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: inner},
                         ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")
    payload = gh_json(["gh", "api", f"repos/{repo}/issues/{issue}/comments",
                       "-f", f"body={body}"],
                      f"publish Claim v2 for #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise ContinuationError("Claim write did not return comment identity")
    import self_discovery_core as sdc
    readable, claims = sdc.extract_claim_v2_facts(read_comments(issue))
    if not readable:
        raise ContinuationError("post-write Claim facts unreadable")
    claims = _current_dispatch_claims(claims, inner["dispatch_id"])
    winner = cca.arbitrate_v2(claims, inner["claimed_at"])
    if winner is None or winner.get("claim_id") != inner["claim_id"]:
        raise ContinuationError(
            "post-write arbitration lost (foreign/earlier current-dispatch claim won)")
    return {"ok": True, "claim": winner, "comment_id": payload.get("id")}


# --------------------------------------------------------------------------- #
# dispatch-bound execution context + fresh continuation reread
# --------------------------------------------------------------------------- #
def build_developer_execution_context(control: wc.WorkControlV2, *,
                                      claim: dict[str, Any],
                                      start_sha: str,
                                      agent_id: str) -> dict[str, Any]:
    """Non-terminal, dispatch-bound resume contract (never an Authority)."""
    return {
        "issue": control.issue,
        "work_goal_id": control.work_goal_id,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "round": control.round,
        "revision": control.revision,
        "claim_id": str(claim.get("claim_id")),
        "agent_id": agent_id,
        "start_sha": str(start_sha).lower(),
        "branch": f"governance/{control.issue}-{control.work_goal_id}",
    }


def verify_continuation(context: dict[str, Any], *, control_fresh: wc.WorkControlV2,
                        claim_readable: bool, claims: list[dict],
                        result_readable: bool, results: list[dict],
                        now=None) -> dict[str, Any]:
    """Fresh reread before mechanical continuation (fail-closed)."""
    import datetime as _dt
    now = now or _dt.datetime.now(_dt.timezone.utc)

    def blocked(code: str, reason: str) -> dict[str, Any]:
        return {"ok": False, "blocked": True, "code": code, "reason": reason}

    if control_fresh is None:
        return blocked("WC-GONE", "Work Control unreadable at continuation")
    if control_fresh.dispatch_id != context["dispatch_id"]:
        return blocked("DISPATCH-STALE",
                       "Work Control moved to a new generation")
    if control_fresh.revision != context["revision"]:
        return blocked("REVISION-DRIFT", "Work Control revision drifted")
    if control_fresh.state != wc.STATE_READY:
        return blocked("STATE-DRIFT",
                       f"Work Control state={control_fresh.state!r}")
    if not claim_readable:
        return blocked("CLAIM-UNREADABLE", "Claim facts unreadable")
    import check_claim_arbitration as _cca
    current_claims = _current_dispatch_claims(claims, context["dispatch_id"])
    winner = _cca.arbitrate_v2(current_claims, now)
    if winner is None or winner.get("claim_id") != context["claim_id"]:
        return blocked("CLAIM-LOST",
                       "current Claim winner is not this execution context")
    if not result_readable:
        return blocked("RESULT-UNREADABLE", "Result facts unreadable")
    current, conflict = nvr.current_dispatch_result(results,
                                                    context["dispatch_id"])
    if conflict:
        return blocked("RESULT-CONFLICT", "current-dispatch Result conflict")
    if current is not None:
        return blocked("RESULT-ALREADY-TERMINAL",
                       f"Result {current.get('status')!r} already published")
    return {"ok": True, "code": "CONTINUATION-VERIFIED",
            "reason": "fresh facts match the dispatch-bound context"}


def run_continuation(context: dict[str, Any], *, control_fresh: wc.WorkControlV2,
                     claim_readable: bool, claims: list[dict],
                     result_readable: bool, results: list[dict],
                     closure_runner: Callable[[dict[str, Any]], dict[str, Any]],
                     now=None) -> dict[str, Any]:
    """Verify then drive the mechanical closure; blocked = no execution."""
    verdict = verify_continuation(context, control_fresh=control_fresh,
                                  claim_readable=claim_readable,
                                  claims=claims, result_readable=result_readable,
                                  results=results, now=now)
    if not verdict.get("ok"):
        return verdict
    return closure_runner(context)


# --------------------------------------------------------------------------- #
# same-session global Ready loop (P4: no Human relay between tasks)
# --------------------------------------------------------------------------- #
def _generation_key(decision: dict[str, Any]) -> tuple[int, str] | None:
    """Return the canonical generation identity carried by an EXECUTE decision."""
    control = decision.get("control")
    issue = getattr(control, "issue", None)
    dispatch_id = str(getattr(control, "dispatch_id", "") or "")
    if not isinstance(issue, int) or issue <= 0 or not dispatch_id:
        return None
    return issue, dispatch_id


def session_loop(*, resolver: Callable[[], dict],
                 claim_appender: Callable[[dict], dict],
                 executor: Callable[[dict], dict],
                 result_releaser: Callable[[dict], bool],
                 max_tasks: int | None = None) -> dict[str, Any]:
    """Drain currently claimable work in ONE generic Developer session.

    A healthy session has no arbitrary task-count terminal: after every released
    Result it re-enters the resolver and continues until ``QUEUE-EMPTY``.  Loop
    safety is based on canonical progress instead: the same ``(issue,
    dispatch_id)`` generation may not be returned twice after release.  An
    explicitly injected task budget is a safety wall only; exhaustion is a
    session-global fail-closed BLOCK, never successful completion.
    """
    if max_tasks is not None:
        if isinstance(max_tasks, bool) or not isinstance(max_tasks, int) \
                or max_tasks <= 0:
            raise ValueError("max_tasks must be a positive int or None")

    executed: list[dict[str, Any]] = []
    seen_generations: set[tuple[int, str]] = set()
    while True:
        if max_tasks is not None and len(executed) >= max_tasks:
            return {
                "ok": False,
                "queue_empty": False,
                "executed": executed,
                "stopped": {
                    "kind": "BLOCK",
                    "code": "B-SESSION-BUDGET",
                    "reason": (
                        f"explicit session task budget {max_tasks} exhausted "
                        "before QUEUE-EMPTY"),
                },
                "v1_fallback": False,
            }

        decision = resolver()
        kind = decision.get("kind")
        if kind == "QUEUE-EMPTY":
            return {"ok": True, "queue_empty": True, "executed": executed,
                    "v1_fallback": False}
        if kind != "EXECUTE":
            return {"ok": True, "queue_empty": False, "executed": executed,
                    "stopped": {"kind": kind, "code": decision.get("code"),
                                "reason": decision.get("reason")},
                    "v1_fallback": False}

        generation = _generation_key(decision)
        if generation is None:
            return {
                "ok": False,
                "queue_empty": False,
                "executed": executed,
                "stopped": {
                    "kind": "BLOCK",
                    "code": "B-SESSION-GENERATION-UNBOUND",
                    "reason": "EXECUTE decision lacks exact issue/dispatch identity",
                },
                "v1_fallback": False,
            }
        if generation in seen_generations:
            return {
                "ok": False,
                "queue_empty": False,
                "executed": executed,
                "stopped": {
                    "kind": "BLOCK",
                    "code": "B-NO-CANONICAL-PROGRESS",
                    "reason": (
                        f"resolver repeated generation issue={generation[0]} "
                        f"dispatch={generation[1]} after Result release"),
                },
                "v1_fallback": False,
            }
        seen_generations.add(generation)

        claim_appender(decision)
        report = executor(decision)
        executed.append({"issue": generation[0],
                         "dispatch_id": generation[1],
                         "code": report.get("code")})
        if not result_releaser(report):
            return {"ok": False, "queue_empty": False, "executed": executed,
                    "stopped": {"kind": "BLOCK",
                                "code": report.get("code"),
                                "reason": report.get("reason")},
                    "v1_fallback": False}


def main(argv: list[str] | None = None) -> int:
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--agent-id", required=True)
    args = p.parse_args(argv)
    print(json.dumps({"ok": False,
                      "error": "CLI closure requires live injected transports; "
                               "use native_v2.execute.run_execution_closure"},
                     ensure_ascii=False))
    return 2


if __name__ == "__main__":
    sys.exit(main())
