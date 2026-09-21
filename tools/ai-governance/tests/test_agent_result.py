"""Focused tests for canonical Agent result contract (#2377)."""
from __future__ import annotations

import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from agent_governance.agent_result import (  # noqa: E402
    AgentResultError, ResultContext, build_result, context_from_issue,
    context_from_packet, parse_result_comment, serialize_result,
)


def _issue_body(*, epoch="epoch-1"):
    return (
        "<!-- huayan-execution:v1 -->\n```json\n"
        '{"huayan_execution":{"work_goal_id":"GOAL-1","state":"ready"}}\n```\n'
        "<!-- ready-publication:v1 -->\n```json\n"
        f'{{"kind":"ready-publication","issue":2376,"work_goal_id":"GOAL-1","ready_epoch":"{epoch}"}}\n```\n'
    )


def test_context_binds_ready_epoch():
    ctx = context_from_issue(2376, _issue_body())
    assert ctx.work_goal_id == "GOAL-1"
    assert ctx.ready_epoch == "epoch-1"


def _packet_body(*, issue=2926, work_goal_id="GOAL-2926", generation=1):
    import json

    packet = {
        "schema": "huayan-local-execution-packet/v1",
        "packet_id": "2926-NON-SOURCE-ASSIGNMENT-BOOTSTRAP-001",
        "issue": issue,
        "work_goal_id": work_goal_id,
        "assignment_generation": generation,
        "carrier_kind": "NON_SOURCE_VALIDATION",
        "allow_commit": False,
        "allow_push": False,
        "truth_ref": "develop",
        "truth_head": "a" * 40,
    }
    return ("<!-- huayan-local-execution-packet:v1 -->\n```json\n"
            + json.dumps(packet) + "\n```\n")


def test_context_binds_work_goal_from_the_canonical_packet():
    # #2926: a NON_SOURCE carrier (or the SOURCE bootstrap) binds the result
    # identity from the canonical CURRENT packet, never from chat/comment relay.
    ctx = context_from_packet(2926, _packet_body())
    assert ctx.issue == 2926
    assert ctx.work_goal_id == "GOAL-2926"
    assert ctx.ready_epoch is None


def test_context_from_packet_fails_closed():
    for body, issue in (
        ("no packet here", 2926),
        (_packet_body(issue=999), 2926),
        (_packet_body(work_goal_id=""), 2926),
        (_packet_body(generation="stale"), 2926),
    ):
        with pytest.raises(AgentResultError):
            context_from_packet(issue, body)


def test_roundtrip_result_is_thin_and_bound():
    ctx = context_from_issue(2376, _issue_body())
    result = build_result(context=ctx, status="waiting-review", summary="Draft PR ready",
                          result_id="r1", active_pr=2400, head_sha="abc")
    parsed = parse_result_comment(serialize_result(result), context=ctx)
    assert parsed["status"] == "waiting-review"
    assert parsed["ready_epoch"] == "epoch-1"
    assert parsed["active_pr"] == 2400


def test_stale_ready_epoch_is_rejected():
    ctx = context_from_issue(2376, _issue_body(epoch="new"))
    old = ResultContext(issue=2376, work_goal_id="GOAL-1", ready_epoch="old",
                        current_round=1, active_pr=None, head_sha=None)
    result = build_result(context=old, status="blocked", summary="blocked",
                          result_id="r-old")
    with pytest.raises(AgentResultError):
        parse_result_comment(serialize_result(result), context=ctx)


def test_thick_result_is_rejected():
    ctx = context_from_issue(2376, _issue_body())
    with pytest.raises(AgentResultError):
        build_result(context=ctx, status="completed", summary="x" * 1001,
                     result_id="r2")


def test_invalid_terminal_status_is_rejected():
    ctx = context_from_issue(2376, _issue_body())
    with pytest.raises(AgentResultError):
        build_result(context=ctx, status="active", summary="no", result_id="r3")
