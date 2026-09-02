#!/usr/bin/env python3
"""Ordinary Native-v2 Developer session orchestration.

This is the production bridge between canonical self-discovery and the coding
Agent. It performs only control-plane mechanics that must be canonical before
implementation starts:

OPEN work pool -> pre-Claim resolver -> Claim v2 append/readback/arbitration ->
post-Claim resolver -> dispatch-bound developer-execution-context.

The returned execution context is deliberately NON-terminal and is not a local
Authority. The coding Agent must continue implementation in the same Agent
session. After publishing a canonical Result that releases occupancy, the
root AGENTS contract requires self-discovery to run again until queue-empty or
a true global gate. Python does not pretend to perform AI implementation.

Resolver BLOCK decisions are task-local facts: they are recorded and the
generic queue keeps scanning. Only unreadable transport is session-global.
This prevents one malformed/stale task from starving independent Ready work.
"""
from __future__ import annotations

import argparse
import json
from typing import Any, Callable

import native_v2
import native_v2_continuation as continuation
from agent_governance import work_control_v2 as wc
from bootstrap_remote_main import native_v2_queue_candidates

REPO = "skawu/huayan"


def _live_control(issue: int, gh_json) -> wc.WorkControlV2:
    data = native_v2.read_issue(issue, gh_json)
    control, code, diagnosis = wc.parse_work_control(str(data.get("body") or ""))
    if code != wc.WC2_OK or control is None:
        raise native_v2.NativeV2Error(
            f"Issue #{issue} Work Control unreadable before Claim: {code}: {diagnosis}")
    return control


def run_native_v2_session(
        argv: list[str] | None = None, *,
        agent_id: str = "local-senior-dev",
        executor_profile: str = "HR-DEV-01",
        gh_json=None,
        resolver: Callable[..., Any] | None = None) -> int:
    """Resolve one executable generation into a canonical execution context.

    Generic mode scans the global Native-v2 work pool. Explicit ``--issue``
    limits selection to one task. ``--no-claim`` is read-only inspection only;
    ordinary execution publishes Claim v2 before returning any execution
    context.
    """
    parser = argparse.ArgumentParser(
        description="Run Native-v2 production self-discovery/Claim orchestration")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--agent-id", default=agent_id)
    parser.add_argument("--issue", type=int, default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    # #2635: the session must expose ONE effective executor profile.  The
    # explicit ``--profile`` CLI value (when given) is authoritative; the
    # function default stays the canonical fallback so callers that never pass
    # ``--profile`` keep behaving exactly as before.  ``agent_id`` is the
    # concrete claimant identity and is NEVER used as a capability profile.
    if args.profile is not None:
        executor_profile = args.profile

    transport = gh_json or native_v2._gh_json

    if resolver is None:
        def resolver(issue: int, *, stage: str):
            if stage == wc.STAGE_POST_CLAIM:
                return native_v2.resolve_post_claim(
                    issue, agent_id=args.agent_id,
                    executor_profile=executor_profile, gh_json=transport)
            return native_v2.resolve_pre_claim(
                issue, agent_id=args.agent_id,
                executor_profile=executor_profile, gh_json=transport)

    explicit = args.issue is not None
    issues = ([args.issue] if explicit else
              [item["issue"] for item in native_v2_queue_candidates(transport)])
    local_blocks: list[dict[str, Any]] = []
    session_block = None
    explicit_stop = None

    for issue in issues:
        try:
            pre = resolver(issue, stage=wc.STAGE_PRE_CLAIM)
        except native_v2.NativeV2Error as exc:
            session_block = {"issue": issue, "kind": "BLOCK",
                             "code": "B-TRANSPORT", "reason": str(exc)}
            break

        if pre.kind != wc.EXECUTE:
            stop = {"issue": issue, "kind": pre.kind,
                    "code": pre.code, "reason": pre.reason}
            if pre.kind == wc.BLOCK:
                local_blocks.append(stop)
            if explicit:
                explicit_stop = stop
                break
            continue

        if args.no_claim:
            print(json.dumps({
                "ok": True,
                "queue_empty": False,
                "v1_fallback": False,
                "selected_issue": issue,
                "decision": pre.__dict__,
                "claim_published": False,
                "read_only": True,
                "task_local_blocks": local_blocks,
            }, ensure_ascii=False))
            return 0

        try:
            control = _live_control(issue, transport)
            start_sha = native_v2.fetch_remote_main_sha(transport)
            claim = continuation.build_claim_v2(
                control, agent_id=args.agent_id, start_sha=start_sha)
            published = continuation.publish_claim_v2(
                issue, claim, repo=REPO, gh_json=transport)
            post = resolver(issue, stage=wc.STAGE_POST_CLAIM)
        except native_v2.NativeV2Error as exc:
            session_block = {"issue": issue, "kind": "BLOCK",
                             "code": "B-TRANSPORT", "reason": str(exc)}
            break
        except (continuation.ContinuationError, ValueError, TypeError) as exc:
            block = {"issue": issue, "kind": "BLOCK",
                     "code": "B-CLAIM-ORCHESTRATION", "reason": str(exc)}
            local_blocks.append(block)
            if explicit:
                explicit_stop = block
                break
            continue

        if post.kind != wc.EXECUTE:
            stop = {"issue": issue, "kind": post.kind,
                    "code": post.code, "reason": post.reason}
            if post.kind == wc.BLOCK:
                local_blocks.append(stop)
            if explicit:
                explicit_stop = stop
                break
            continue

        context = continuation.build_developer_execution_context(
            control, claim=published["claim"], start_sha=start_sha,
            agent_id=args.agent_id)
        print(json.dumps({
            "ok": True,
            "queue_empty": False,
            "v1_fallback": False,
            "selected_issue": issue,
            "pre_claim": pre.__dict__,
            "post_claim": post.__dict__,
            "claim_id": published["claim"]["claim_id"],
            "developer_execution_context": context,
            "terminal": False,
            "continue_required": True,
            "task_local_blocks": local_blocks,
            "next_action": (
                "continue implementation in the same Agent session; before "
                "mechanical closure run native_v2_continuation fresh reread; "
                "after canonical Result releases occupancy rerun self_discovery "
                "until queue-empty or a true global gate"),
        }, ensure_ascii=False))
        return 0

    if session_block is not None:
        print(json.dumps({
            "ok": False,
            "queue_empty": False,
            "v1_fallback": False,
            "session_block": session_block,
            "task_local_blocks": local_blocks,
        }, ensure_ascii=False))
        return 1

    if explicit and explicit_stop is not None:
        blocked = explicit_stop.get("kind") == wc.BLOCK
        print(json.dumps({
            "ok": not blocked,
            "queue_empty": False,
            "v1_fallback": False,
            "selected_issue": args.issue,
            "stopped": explicit_stop,
            "task_local_blocks": local_blocks,
        }, ensure_ascii=False))
        return 1 if blocked else 0

    print(json.dumps({
        "ok": True,
        "queue_empty": not local_blocks,
        "v1_fallback": False,
        "selected_issue": args.issue if explicit else None,
        "task_local_blocks": local_blocks,
        "work_remaining": bool(local_blocks),
    }, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    raise SystemExit(run_native_v2_session())
