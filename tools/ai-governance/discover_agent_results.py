#!/usr/bin/env python3
"""Discover canonical agent-result/v1 records without chat relay.

Owner-side read-only utility. It scans the COMPLETE open-Issue/comment surface,
validates result identity against each Issue's current Work Goal / Ready epoch,
and returns only validated latest results suitable for Owner review/scheduling.

All GitHub I/O and pagination delegate to the canonical Store transport. The
JSON result remains on stdout; observable lifecycle events go to stderr so
machine consumers never receive a mixed stream.
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.agent_result import (  # noqa: E402
    AgentResultError, RESULT_MARKER, context_from_issue, parse_result_comment,
)
from agent_governance.diagnostics import Reporter  # noqa: E402
from agent_governance.github_store import (  # noqa: E402
    FLAG_QUERY, GitHubStoreError, TransportPolicy, paginate, transport_json,
)


def _gh(cmd: Sequence[str], context: str = "GitHub read"):
    """Run one read through the canonical bounded transport policy."""
    return transport_json(list(cmd), context)


def _paged(
    repo: str,
    endpoint: str,
    *,
    per_page: int = 100,
    reporter: Reporter | None = None,
) -> list[dict]:
    """Read a complete REST collection through canonical bounded pagination."""
    batches = paginate(
        _gh,
        ["gh", "api", f"repos/{repo}/{endpoint}"],
        f"result discovery {endpoint}",
        per_page=per_page,
        policy=TransportPolicy(),
        page_flag=FLAG_QUERY,
    )
    out = [item for batch in batches for item in batch]
    if reporter is not None:
        reporter.progress(
            f"read {endpoint} pages={len(batches)} items={len(out)}"
        )
    return out


def discover(repo: str, reporter: Reporter | None = None) -> list[dict]:
    if reporter is not None:
        reporter.phase("read open issues")
    issues = _paged(repo, "issues?state=open", reporter=reporter)
    found: list[dict] = []
    for issue in issues:
        if "pull_request" in issue:
            continue
        number = issue.get("number")
        body = str(issue.get("body") or "")
        if not isinstance(number, int) or "<!-- huayan-execution:v1 -->" not in body:
            continue
        try:
            ctx = context_from_issue(number, body)
        except AgentResultError:
            # A malformed current execution package is not a source of trusted
            # results. Do not infer from old comments or chat.
            continue
        if reporter is not None:
            reporter.phase(f"read comments issue={number}")
        comments = _paged(repo, f"issues/{number}/comments", reporter=reporter)
        valid: list[dict] = []
        for comment in comments:
            cbody = str(comment.get("body") or "")
            if RESULT_MARKER not in cbody:
                continue
            try:
                value = parse_result_comment(cbody, context=ctx)
            except AgentResultError:
                continue
            value = dict(value)
            value["comment_id"] = comment.get("id")
            value["comment_url"] = comment.get("html_url")
            value["created_at"] = comment.get("created_at")
            valid.append(value)
        if valid:
            # REST comment order is chronological. Only the newest result that is
            # valid for the CURRENT Work Goal / Ready epoch is Owner authority.
            found.append(valid[-1])
    found.sort(
        key=lambda x: (x.get("created_at") or "", x.get("issue") or 0),
        reverse=True,
    )
    return found


def main(argv=None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo", default="skawu/huayan")
    p.add_argument("--json", action="store_true")
    args = p.parse_args(argv)
    reporter = Reporter()
    reporter.begin("agent-result discovery", stream=sys.stderr)
    try:
        results = discover(args.repo, reporter=reporter)
    except Exception as exc:
        reporter.error("RESULT-DISCOVERY-BLOCK", str(exc))
        reporter.finish(stream=sys.stderr)
        print(
            json.dumps(
                {
                    "ok": False,
                    "code": "RESULT-DISCOVERY-BLOCK",
                    "reason": str(exc),
                },
                ensure_ascii=False,
                indent=2,
            )
        )
        return 1
    reporter.info("RESULT-DISCOVERY", f"validated_results={len(results)}")
    reporter.finish(stream=sys.stderr)
    payload = {
        "ok": True,
        "code": "RESULT-DISCOVERY0",
        "count": len(results),
        "results": results,
    }
    print(json.dumps(payload, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
