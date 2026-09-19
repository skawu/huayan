#!/usr/bin/env python3
"""Publish one canonical agent-result/v1 record and exact-read it back.

This is the mandatory terminal gate for Developer execution. Chat may summarize
only after this command returns RESULT0. Publication failure is fail-closed and
must never be replaced by asking the user to relay a result.

The script uses the canonical writable Store explicitly; it does not own a
second retry, timeout, pagination, or mutation policy.
"""
from __future__ import annotations

import argparse
import json
import sys
import uuid
from pathlib import Path
from typing import Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.agent_result import (  # noqa: E402
    AgentResultError,
    build_result,
    context_from_issue,
    parse_result_comment,
    serialize_result,
)
from agent_governance.diagnostics import Reporter  # noqa: E402
from agent_governance.github_store import (  # noqa: E402
    GitHubStore,
    GitHubStoreError,
    WriteCapability,
)


class PublishError(Exception):
    pass


def publish(
    repo: str,
    issue: int,
    status: str,
    summary: str,
    *,
    current_round: int = 1,
    active_pr: int | None = None,
    head_sha: str | None = None,
    reason: str | None = None,
    evidence: list[str] | None = None,
    store: GitHubStore | None = None,
    reporter: Reporter | None = None,
) -> dict:
    own_store = store is None
    if own_store:
        store = GitHubStore(
            repo,
            write_capability=WriteCapability("publish canonical agent-result"),
        )
    assert store is not None

    if reporter is not None:
        reporter.phase(f"read Issue #{issue}")
    try:
        issue_data = store.read_issue(issue)
    except GitHubStoreError as exc:
        raise PublishError(f"Issue read failed: {exc}") from exc
    body = str(issue_data.get("body") or "")
    try:
        ctx = context_from_issue(issue, body)
        result = build_result(
            context=ctx, status=status, summary=summary,
            result_id=uuid.uuid4().hex, current_round=current_round,
            active_pr=active_pr, head_sha=head_sha, reason=reason,
            evidence=evidence,
        )
        comment_body = serialize_result(result)
    except AgentResultError as exc:
        raise PublishError(str(exc)) from exc

    if reporter is not None:
        reporter.phase(f"append canonical result Issue #{issue}")
    try:
        readback = store.create_comment(issue, comment_body)
    except GitHubStoreError as exc:
        raise PublishError(f"agent-result publication/readback failed: {exc}") from exc
    comment_id = readback.payload.get("id")
    if not isinstance(comment_id, int):
        raise PublishError("agent-result publication returned no comment id")

    if reporter is not None:
        reporter.phase(f"verify result comment={comment_id}")
    readback_body = str(readback.payload.get("body") or "")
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
    p.add_argument("--evidence", action="append", default=[])
    p.add_argument("--json", action="store_true")
    args = p.parse_args(argv)

    reporter = Reporter()
    reporter.begin("publish canonical agent-result", stream=sys.stderr)
    try:
        result = publish(
            args.repo, args.issue, args.status, args.summary,
            current_round=args.current_round, active_pr=args.active_pr,
            head_sha=args.head_sha, reason=args.reason, evidence=args.evidence,
            reporter=reporter,
        )
    except (PublishError, GitHubStoreError) as exc:
        reporter.error("RESULT-PUBLISH-BLOCK", str(exc))
        reporter.finish(stream=sys.stderr)
        out = {
            "ok": False,
            "code": "RESULT-PUBLISH-BLOCK",
            "issue": args.issue,
            "reason": str(exc),
        }
        print(json.dumps(out, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [RESULT-PUBLISH] {exc}")
        return 1
    reporter.info("RESULT0", f"Issue #{args.issue} canonical result published")
    reporter.finish(stream=sys.stderr)
    print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
          else f"PASS [RESULT0] Issue #{args.issue} canonical result published")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
