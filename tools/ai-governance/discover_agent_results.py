#!/usr/bin/env python3
"""Discover canonical ``agent-result/v1`` records without chat relay.

Owner-side read-only utility. It scans open Issues, validates result identity
against each Issue's current Work Goal / Ready epoch, and returns only validated
latest results suitable for Owner review/scheduling.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path
from typing import Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.agent_result import (  # noqa: E402
    AgentResultError, RESULT_MARKER, context_from_issue, parse_result_comment,
)


def _gh(cmd: Sequence[str]):
    proc = subprocess.run(list(cmd), capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise RuntimeError((proc.stderr or proc.stdout or "gh failed").strip())
    return json.loads(proc.stdout)


def discover(repo: str) -> list[dict]:
    issues = _gh(["gh", "api", f"repos/{repo}/issues?state=open&per_page=100"])
    found: list[dict] = []
    if not isinstance(issues, list):
        raise RuntimeError("open issues payload unreadable")
    for issue in issues:
        if not isinstance(issue, dict) or "pull_request" in issue:
            continue
        number = issue.get("number")
        body = str(issue.get("body") or "")
        if not isinstance(number, int) or "<!-- huayan-execution:v1 -->" not in body:
            continue
        try:
            ctx = context_from_issue(number, body)
        except AgentResultError:
            continue
        comments = _gh(["gh", "api", f"repos/{repo}/issues/{number}/comments?per_page=100"])
        if not isinstance(comments, list):
            continue
        valid: list[dict] = []
        for comment in comments:
            cbody = str(comment.get("body") or "") if isinstance(comment, dict) else ""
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
            # GitHub comments are chronological; newest valid result is Owner input.
            found.append(valid[-1])
    found.sort(key=lambda x: (x.get("created_at") or "", x.get("issue") or 0), reverse=True)
    return found


def main(argv=None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--repo", default="skawu/huayan")
    p.add_argument("--json", action="store_true")
    args = p.parse_args(argv)
    try:
        results = discover(args.repo)
    except Exception as exc:
        print(json.dumps({"ok": False, "code": "RESULT-DISCOVERY-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 1
    payload = {"ok": True, "code": "RESULT-DISCOVERY0", "count": len(results),
               "results": results}
    print(json.dumps(payload, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
