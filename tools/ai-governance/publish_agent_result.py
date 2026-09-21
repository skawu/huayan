#!/usr/bin/env python3
"""Publish one canonical ``agent-result/v1`` record and exact-read it back.

This is the mandatory terminal gate for Developer execution. Chat may summarize
only after this command returns RESULT0. Publication failure is fail-closed and
must never be replaced by asking the user to relay a result.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
import uuid
from pathlib import Path
from typing import Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.agent_result import (  # noqa: E402
    AgentResultError,
    build_result,
    context_from_issue,
    context_from_packet,
    parse_result_comment,
    serialize_result,
)


class PublishError(Exception):
    pass


def _gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(list(cmd), capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def _json(cmd: Sequence[str], context: str):
    rc, out, err = _gh(cmd)
    if rc != 0:
        raise PublishError(f"{context} failed: {(err or out or 'gh failed').strip()}")
    try:
        return json.loads(out)
    except json.JSONDecodeError as exc:
        raise PublishError(f"{context} invalid JSON: {exc}") from exc


def _packet_context(repo: str, issue: int, carrier: int):
    """Bind the result to the canonical CURRENT packet of one carrier (#2926).

    The carrier is fresh-read through the ONE GitHub Store/transport surface (a
    Pull Request is an Issue resource, so the same endpoint serves both carrier
    kinds).  The Work Goal comes from that canonical packet only.
    """
    data = _json(["gh", "api", f"repos/{repo}/issues/{int(carrier)}"],
                 "canonical packet carrier read")
    body = str(data.get("body") or "") if isinstance(data, dict) else ""
    return context_from_packet(issue, body)


def publish(repo: str, issue: int, status: str, summary: str,
            *, current_round: int = 1, active_pr: int | None = None,
            head_sha: str | None = None, reason: str | None = None,
            evidence: list[str] | None = None,
            packet_carrier: int | None = None) -> dict:
    issue_data = _json(["gh", "api", f"repos/{repo}/issues/{issue}"], "Issue read")
    body = str(issue_data.get("body") or "") if isinstance(issue_data, dict) else ""
    try:
        # #2926: a NON_SOURCE_VALIDATION carrier and the one-time SOURCE bootstrap
        # bind identity from the canonical CURRENT packet instead of a
        # huayan-execution block.  Absent that flag the existing Issue-carried
        # execution context stays the only path.
        ctx = (context_from_issue(issue, body) if packet_carrier is None
               else _packet_context(repo, issue, packet_carrier))
        result = build_result(
            context=ctx, status=status, summary=summary,
            result_id=uuid.uuid4().hex, current_round=current_round,
            active_pr=active_pr, head_sha=head_sha, reason=reason,
            evidence=evidence,
        )
        comment_body = serialize_result(result)
    except AgentResultError as exc:
        raise PublishError(str(exc)) from exc

    created = _json([
        "gh", "api", f"repos/{repo}/issues/{issue}/comments",
        "-X", "POST", "-f", f"body={comment_body}",
    ], "agent-result publication")
    comment_id = created.get("id") if isinstance(created, dict) else None
    if not isinstance(comment_id, int):
        raise PublishError("agent-result publication returned no comment id")

    readback = _json([
        "gh", "api", f"repos/{repo}/issues/comments/{comment_id}"
    ], "agent-result exact read-back")
    readback_body = str(readback.get("body") or "") if isinstance(readback, dict) else ""
    try:
        verified = parse_result_comment(readback_body, context=ctx)
    except AgentResultError as exc:
        raise PublishError(f"agent-result read-back validation failed: {exc}") from exc
    if verified.get("result_id") != result.get("result_id"):
        raise PublishError("agent-result read-back result_id mismatch")

    return {
        "ok": True,
        "code": "RESULT0",
        "issue": issue,
        "comment_id": comment_id,
        "result_id": result["result_id"],
        "status": status,
        "work_goal_id": result["work_goal_id"],
        "ready_epoch": result.get("ready_epoch"),
    }


def main(argv=None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo", default="skawu/huayan")
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--status", required=True,
                   choices=("completed", "blocked", "needs-decision", "waiting-review", "partial"))
    p.add_argument("--summary", required=True)
    p.add_argument("--reason")
    p.add_argument("--round", dest="current_round", type=int, default=1)
    p.add_argument("--active-pr", type=int)
    p.add_argument("--head-sha")
    p.add_argument("--packet-carrier", type=int, default=None,
                   help="carrier number whose canonical CURRENT packet binds the "
                        "result identity (#2926 NON_SOURCE / SOURCE bootstrap)")
    p.add_argument("--evidence", action="append", default=[])
    p.add_argument("--json", action="store_true")
    args = p.parse_args(argv)
    try:
        result = publish(
            args.repo, args.issue, args.status, args.summary,
            current_round=args.current_round, active_pr=args.active_pr,
            head_sha=args.head_sha, reason=args.reason, evidence=args.evidence,
            packet_carrier=args.packet_carrier,
        )
    except PublishError as exc:
        out = {"ok": False, "code": "RESULT-PUBLISH-BLOCK",
               "issue": args.issue, "reason": str(exc)}
        print(json.dumps(out, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [RESULT-PUBLISH] {exc}")
        return 1
    print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
          else f"PASS [RESULT0] Issue #{args.issue} canonical result published")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
