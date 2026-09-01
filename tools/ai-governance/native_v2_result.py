#!/usr/bin/env python3
"""Publish and exact-readback immutable Native-v2 Developer results."""
from __future__ import annotations

import argparse
import json
import re
import sys
import uuid
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Sequence

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
import temp_workspace_guard  # noqa: E402  (S2-B4 Q16 pre-Result gate)
from agent_governance import work_control_v2 as wc  # noqa: E402

_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")
STATUS_WAITING_REVIEW = "waiting-review"


class ResultV2Error(RuntimeError):
    pass


def _now() -> str:
    return datetime.now(timezone.utc).isoformat()


def _canonical_semantics(result: dict[str, Any]) -> tuple[Any, ...]:
    evidence_canon = json.dumps(result.get("evidence"), ensure_ascii=False, sort_keys=True)
    return (
        result.get("issue"), result.get("work_goal_id"), result.get("package_id"),
        result.get("dispatch_id"), result.get("status"), result.get("active_pr"),
        result.get("head_sha"), result.get("round"), result.get("agent_id"),
        evidence_canon,
    )


def _render(result: dict[str, Any]) -> str:
    return (
        nv.RESULT_MARKER + "\n```json\n" +
        json.dumps({"huayan_result": result}, ensure_ascii=False, indent=2) +
        "\n```"
    )


def _fetch_pr(pr: int) -> dict[str, Any]:
    payload = nv._json(["gh", "api", f"repos/{nv.FULL_REPO}/pulls/{pr}"], f"PR #{pr}")
    if not isinstance(payload, dict) or payload.get("number") != pr:
        raise ResultV2Error(f"PR #{pr} identity unreadable")
    head_repo = (((payload.get("head") or {}).get("repo") or {}).get("full_name"))
    if head_repo not in (None, nv.FULL_REPO):
        raise ResultV2Error(f"PR #{pr} head repository is foreign")
    return payload


def _validate_evidence(evidence: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(evidence, dict) or not evidence:
        raise ResultV2Error("validation evidence must be a non-empty JSON object")
    for key, value in evidence.items():
        if not isinstance(key, str) or not key.strip():
            raise ResultV2Error("validation evidence keys must be non-empty strings")
        if value is None:
            raise ResultV2Error(f"validation evidence {key!r} must not be null")
    # P0-E: acceptance evidence must be dispatch-bound to the exact live PR/head;
    # free-text summaries without PR+head provenance are rejected.
    if not isinstance(evidence.get("active_pr"), int) or int(evidence["active_pr"]) <= 0:
        raise ResultV2Error("validation evidence must carry active_pr (positive int)")
    head = str(evidence.get("head_sha") or "")
    if not _SHA_RE.fullmatch(head):
        raise ResultV2Error("validation evidence must carry head_sha (exact 40-hex)")
    return evidence


def publish_waiting_review(issue: int, *, dispatch_id: str, agent_id: str,
                           active_pr: int, head_sha: str,
                           evidence: dict[str, Any],
                           repo_root: str | Path | None = None,
                           temp_base: str = "origin/main") -> dict[str, Any]:
    if not _SHA_RE.fullmatch(head_sha or ""):
        raise ResultV2Error("head_sha must be exact 40-hex")
    if active_pr <= 0:
        raise ResultV2Error("active_pr must be positive")
    if not dispatch_id or not agent_id:
        raise ResultV2Error("dispatch_id and agent_id are required")
    evidence = _validate_evidence(evidence)

    # S2-B4 (Q16): the pre-Result boundary runs the same fail-closed
    # repository-safety gate used for pre-commit/pre-push.  A tracked / staged
    # / committed (PR-diff) ``temp/`` violation prevents the Result mutation --
    # detection by a standalone checker is not sufficient.
    gate = temp_workspace_guard.safety_gate(
        Path(repo_root) if repo_root else Path.cwd(), base=temp_base)
    if not gate.get("ok"):
        raise ResultV2Error(
            "Q16 pre-Result repository-safety gate BLOCK: "
            + "; ".join(gate.get("violations") or []))

    issue_data = nv.read_issue(issue)
    if issue_data.get("state") != "open":
        raise ResultV2Error("task Issue must remain OPEN while waiting-review is published")
    control, code, diag = wc.parse_work_control(str(issue_data.get("body") or ""))
    if control is None:
        raise ResultV2Error(f"Work Control unavailable: {code}: {diag}")
    if control.issue != issue or control.dispatch_id != dispatch_id:
        raise ResultV2Error("Result generation does not match current Work Control")
    if control.state != wc.STATE_READY:
        raise ResultV2Error(f"Work Control state is not ready: {control.state}")

    open_prs = nv.fetch_open_prs()
    delivery_branch = nv.resolve_delivery_branch(issue, control.route, open_prs)
    related = nv._associated_prs(issue, delivery_branch, open_prs)
    matching = [p for p in related if p.get("number") == active_pr]
    if len(matching) != 1 or len(related) != 1:
        raise ResultV2Error("Result requires exactly one live associated delivery PR")
    live_summary = matching[0]
    if (live_summary.get("branch") != delivery_branch
            or live_summary.get("base") != nv.DEFAULT_BRANCH):
        raise ResultV2Error("Result delivery PR branch/base mismatch")
    if str(live_summary.get("head_sha") or "").lower() != head_sha.lower():
        raise ResultV2Error("Result head_sha does not equal live PR snapshot head")

    pr = _fetch_pr(active_pr)
    head = pr.get("head") or {}
    base = pr.get("base") or {}
    if str(head.get("ref") or "") != delivery_branch:
        raise ResultV2Error(
            f"PR #{active_pr} branch mismatch: expected {delivery_branch!r}, got {head.get('ref')!r}")
    if str(base.get("ref") or "") != nv.DEFAULT_BRANCH:
        raise ResultV2Error(f"PR #{active_pr} base must be {nv.DEFAULT_BRANCH}")
    if str(head.get("sha") or "").lower() != head_sha.lower():
        raise ResultV2Error("Result head_sha does not equal live PR head")

    intended = {
        "schema_version": 2,
        "result_id": str(uuid.uuid4()),
        "issue": issue,
        "work_goal_id": control.work_goal_id,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "status": STATUS_WAITING_REVIEW,
        "active_pr": active_pr,
        "head_sha": head_sha.lower(),
        "round": control.round,
        "agent_id": agent_id,
        "published_at": _now(),
        "evidence": evidence,
    }

    comments = nv.fetch_comments(issue)
    readable, results = nv._extract_blocks(comments, nv.RESULT_MARKER, "huayan_result")
    if not readable:
        raise ResultV2Error("existing Result v2 facts unreadable")
    existing, conflict = wc.current_result(results, control.dispatch_id)
    if conflict:
        raise ResultV2Error(conflict)
    if existing is not None:
        probe = dict(intended)
        probe["result_id"] = existing.get("result_id")
        probe["published_at"] = existing.get("published_at")
        if _canonical_semantics(existing) == _canonical_semantics(probe):
            return {"ok": True, "idempotent": True, "result": existing}
        raise ResultV2Error("conflicting immutable Result v2 already exists for dispatch")

    body = _render(intended)
    payload = nv._json([
        "gh", "api", f"repos/{nv.FULL_REPO}/issues/{issue}/comments",
        "-f", f"body={body}",
    ], f"publish Result v2 for Issue #{issue}")
    if not isinstance(payload, dict) or not payload.get("id"):
        raise ResultV2Error("Result v2 write did not return comment identity")

    reread = nv.fetch_comments(issue)
    readable, results = nv._extract_blocks(reread, nv.RESULT_MARKER, "huayan_result")
    if not readable:
        raise ResultV2Error("Result v2 post-write readback unreadable")
    current, conflict = wc.current_result(results, control.dispatch_id)
    if conflict or current is None:
        raise ResultV2Error(conflict or "Result v2 post-write readback missing")
    if _canonical_semantics(current) != _canonical_semantics(intended):
        raise ResultV2Error("Result v2 post-write semantic readback mismatch")
    return {"ok": True, "idempotent": False, "comment_id": payload.get("id"),
            "result": current}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--dispatch-id", required=True)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument("--active-pr", type=int, required=True)
    parser.add_argument("--head-sha", required=True)
    parser.add_argument("--evidence-json", required=True)
    args = parser.parse_args(argv)
    try:
        evidence = json.loads(args.evidence_json)
        result = publish_waiting_review(
            args.issue, dispatch_id=args.dispatch_id, agent_id=args.agent_id,
            active_pr=args.active_pr, head_sha=args.head_sha, evidence=evidence)
    except (ResultV2Error, nv.NativeV2Error, json.JSONDecodeError) as exc:
        print(json.dumps({"ok": False, "code": "RESULT-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
