#!/usr/bin/env python3
"""Task Evaluation — minimal bounded closure record (RB-05, #2578).

Exactly-one per-task closure evaluation. This is NOT the full #2569
periodic/rolling retrospective framework — only the single bounded record the
ordered closure requires. Follow-ups cannot block a satisfied DoD without a
direct causal defect (frozen convergence policy).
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

EVALUATION_MARKER = "<!-- huayan-task-evaluation:v2 -->"
EVALUATION_PAYLOAD_KEY = "huayan_task_evaluation_v2"

OUTCOMES = ("PASS", "PASS_WITH_FOLLOWUP", "FAIL_REOPEN_CURRENT",
            "ESCALATE_OWNER")
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class EvaluationError(RuntimeError):
    pass


def build_evaluation(*, issue: int, result_id: str, dispatch_id: str,
                     head_sha: str, merge_sha: str, outcome: str,
                     evaluator_role: str, followups: list[str] | None = None,
                     note: str = "") -> dict[str, Any]:
    outcome = str(outcome or "")
    if outcome not in OUTCOMES:
        raise EvaluationError(f"outcome {outcome!r} outside frozen surface")
    if not _SHA_RE.fullmatch(str(head_sha or "")):
        raise EvaluationError("evaluation must bind exact head_sha")
    if not _SHA_RE.fullmatch(str(merge_sha or "")):
        raise EvaluationError("evaluation must bind exact merge_sha")
    if not str(evaluator_role or "").strip():
        raise EvaluationError("evaluator_role required")
    followups = [str(f) for f in (followups or [])]
    if outcome == "PASS" and followups:
        raise EvaluationError(
            "PASS forbids followups (use PASS_WITH_FOLLOWUP)")
    if outcome == "PASS_WITH_FOLLOWUP" and not followups:
        raise EvaluationError("PASS_WITH_FOLLOWUP requires followup refs")
    if outcome in ("FAIL_REOPEN_CURRENT", "ESCALATE_OWNER") and followups:
        raise EvaluationError("non-PASS outcomes carry no followup list")
    import datetime as dt
    return {
        "schema_version": 2,
        "evaluation_id": str(uuid.uuid4()),
        "issue": int(issue),
        "result_id": str(result_id),
        "dispatch_id": str(dispatch_id),
        "head_sha": str(head_sha).lower(),
        "merge_sha": str(merge_sha).lower(),
        "outcome": outcome,
        "followups": followups,
        "evaluator_role": str(evaluator_role),
        "note": str(note),
        "published_at": dt.datetime.now(dt.timezone.utc).isoformat(),
    }


def validate_evaluation(evaluation: dict[str, Any]) -> dict[str, Any]:
    if evaluation.get("schema_version") != 2:
        raise EvaluationError("schema_version must be 2")
    if evaluation.get("outcome") not in OUTCOMES:
        raise EvaluationError("outcome outside frozen surface")
    for key in ("evaluation_id", "result_id", "dispatch_id", "evaluator_role"):
        if not str(evaluation.get(key) or "").strip():
            raise EvaluationError(f"{key} required")
    for key in ("head_sha", "merge_sha"):
        if not _SHA_RE.fullmatch(str(evaluation.get(key) or "")):
            raise EvaluationError(f"{key} must be exact 40-hex")
    if not isinstance(evaluation.get("followups"), list):
        raise EvaluationError("followups must be a list")
    return evaluation


def render_evaluation(evaluation: dict[str, Any]) -> str:
    validate_evaluation(evaluation)
    payload = {EVALUATION_PAYLOAD_KEY: evaluation}
    return (f"{EVALUATION_MARKER}\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def parse_evaluations(comments: list[dict]) -> tuple[bool, list[dict]]:
    out: list[dict] = []
    readable = True
    for comment in comments or []:
        body = str((comment or {}).get("body") or "")
        hits = [m.start() for m in re.finditer(re.escape(EVALUATION_MARKER), body)]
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
            data = payload[EVALUATION_PAYLOAD_KEY]
            validate_evaluation(data)
        except (json.JSONDecodeError, KeyError, EvaluationError, TypeError):
            readable = False
            continue
        out.append(data)
    return readable, out


def exact_evaluation(issue: int, evaluations: list[dict]) -> dict | None:
    """Exactly-one semantic evaluation per task (conflicting => error)."""
    if not evaluations:
        return None
    outcomes = {str(e.get("outcome")) for e in evaluations}
    if len(outcomes) > 1:
        raise EvaluationError(f"conflicting evaluations: {sorted(outcomes)}")
    return evaluations[0]


def publish_evaluation(issue: int, evaluation: dict[str, Any], *, repo: str,
                       gh_json: Callable[[list[str], str], Any],
                       read_comments: Callable[[int], list[dict]]) -> dict[str, Any]:
    validate_evaluation(evaluation)
    readable, existing = parse_evaluations(read_comments(issue))
    if not readable:
        raise EvaluationError("existing evaluation facts unreadable")
    if existing:
        prior = exact_evaluation(issue, existing)
        if {k: v for k, v in (prior or {}).items()
                if k not in ("evaluation_id", "published_at")} == \
                {k: v for k, v in evaluation.items()
                 if k not in ("evaluation_id", "published_at")}:
            return {"ok": True, "idempotent": True, "evaluation": prior}
        raise EvaluationError("exactly-one Task Evaluation already exists")
    body = render_evaluation(evaluation)
    payload = gh_json(["gh", "api", f"repos/{repo}/issues/{issue}/comments",
                       "-f", f"body={body}"],
                      f"publish Task Evaluation for #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise EvaluationError("evaluation write did not return identity")
    readable, reread = parse_evaluations(read_comments(issue))
    if not readable:
        raise EvaluationError("post-write evaluation readback unreadable")
    if not reread:
        raise EvaluationError("post-write evaluation readback missing")
    return {"ok": True, "idempotent": False, "comment_id": payload.get("id"),
            "evaluation": reread[0]}


def main(argv: list[str] | None = None) -> int:
    print(json.dumps({"ok": False,
                      "error": "CLI requires live injected transport"},
                     ensure_ascii=False))
    return 2


if __name__ == "__main__":
    sys.exit(main())
