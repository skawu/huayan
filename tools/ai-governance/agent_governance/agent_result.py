"""Canonical Agent result contract for AI Development System V3 (#2377).

The chat response is never task state. A Developer terminal outcome is valid only
when an ``agent-result/v1`` record is published to the canonical GitHub Issue and
can be read back and validated by Owner without human relay.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from typing import Any

RESULT_MARKER = "<!-- agent-result/v1 -->"
RESULT_SCHEMA_VERSION = 1
TERMINAL_STATUSES = frozenset({
    "completed", "blocked", "needs-decision", "waiting-review", "partial"
})

# Capture the COMPLETE fenced payload rather than trying to parse balanced JSON
# with a non-greedy brace regex. The latter truncates nested objects at the first
# inner ``}`` and was exactly the kind of production-path helper bug V3 forbids.
_EXEC_RE = re.compile(
    r"<!--\s*huayan-execution:v1\s*-->\s*```(?:json)?\s*(.*?)\s*```",
    re.DOTALL,
)
_READY_RE = re.compile(
    r"<!--\s*ready-publication:v1\s*-->\s*```(?:json)?\s*(.*?)\s*```",
    re.DOTALL,
)
_RESULT_RE = re.compile(
    r"<!--\s*agent-result/v1\s*-->\s*```(?:json)?\s*(.*?)\s*```",
    re.DOTALL,
)
#: #2926: the canonical CURRENT Local Execution Packet carried by a SOURCE PR
#: body or by a NON_SOURCE_VALIDATION canonical Issue body.
_PACKET_RE = re.compile(
    r"<!--\s*huayan-local-execution-packet:v1\s*-->\s*```(?:json)?\s*(.*?)\s*```",
    re.DOTALL,
)
PACKET_SCHEMA = "huayan-local-execution-packet/v1"


class AgentResultError(Exception):
    """Malformed, stale, or inconsistent canonical Agent result."""


@dataclass(frozen=True)
class ResultContext:
    issue: int
    work_goal_id: str
    ready_epoch: str | None
    current_round: int
    active_pr: int | None
    head_sha: str | None


def _json_block(pattern: re.Pattern[str], text: str, name: str) -> dict[str, Any] | None:
    matches = list(pattern.finditer(text or ""))
    if not matches:
        return None
    if len(matches) != 1:
        raise AgentResultError(f"expected at most one {name} block; found {len(matches)}")
    try:
        value = json.loads(matches[0].group(1))
    except json.JSONDecodeError as exc:
        raise AgentResultError(f"{name} JSON invalid: {exc}") from exc
    if not isinstance(value, dict):
        raise AgentResultError(f"{name} block must be object")
    return value


def context_from_issue(issue: int, body: str) -> ResultContext:
    wrapper = _json_block(_EXEC_RE, body, "huayan-execution")
    if wrapper is None:
        raise AgentResultError("huayan-execution carrier missing")
    execution = wrapper.get("huayan_execution")
    if not isinstance(execution, dict):
        raise AgentResultError("huayan_execution object missing")
    work_goal_id = execution.get("work_goal_id")
    if not isinstance(work_goal_id, str) or not work_goal_id:
        raise AgentResultError("work_goal_id missing")

    ready_epoch = None
    ready = _json_block(_READY_RE, body, "ready-publication")
    if ready is not None:
        value = ready.get("ready_epoch")
        if not isinstance(value, str) or not value:
            raise AgentResultError("ready-publication ready_epoch missing")
        if ready.get("issue") != int(issue) or ready.get("work_goal_id") != work_goal_id:
            raise AgentResultError("ready-publication identity mismatch")
        ready_epoch = value

    # Runtime carrier is deliberately optional here: terminal results may be
    # blocked before Claim. Callers supply round/PR/head from the live run when
    # available; publication validates identity, not invented values.
    return ResultContext(
        issue=int(issue), work_goal_id=work_goal_id, ready_epoch=ready_epoch,
        current_round=1, active_pr=None, head_sha=None,
    )


def context_from_packet(issue: int, body: str) -> ResultContext:
    """Bind the terminal result to the canonical CURRENT packet of this carrier.

    #2926: a NON_SOURCE_VALIDATION carrier is an OPEN canonical Issue body whose
    packet *is* the assignment, and the one-time SOURCE bootstrap publishes its
    result from the fresh-read carrier packet.  Identity is taken from that
    canonical packet only - never from chat, a comment, or a caller-supplied Work
    Goal - and the packet's ``issue`` must be the publication Issue.
    """
    packet = _json_block(_PACKET_RE, body, "local-execution-packet")
    if packet is None:
        raise AgentResultError("canonical local-execution packet missing")
    if packet.get("schema") != PACKET_SCHEMA:
        raise AgentResultError("local-execution packet schema mismatch")
    if packet.get("issue") != int(issue):
        raise AgentResultError("local-execution packet Issue mismatch")
    work_goal_id = packet.get("work_goal_id")
    if not isinstance(work_goal_id, str) or not work_goal_id.strip():
        raise AgentResultError("local-execution packet work_goal_id missing")
    generation = packet.get("assignment_generation")
    if isinstance(generation, bool) or not isinstance(generation, int):
        raise AgentResultError("local-execution packet assignment_generation missing")
    return ResultContext(
        issue=int(issue), work_goal_id=work_goal_id.strip(), ready_epoch=None,
        current_round=1, active_pr=None, head_sha=None,
    )


def build_result(*, context: ResultContext, status: str, summary: str,
                 result_id: str, current_round: int | None = None,
                 active_pr: int | None = None, head_sha: str | None = None,
                 reason: str | None = None, evidence: list[str] | None = None) -> dict[str, Any]:
    if status not in TERMINAL_STATUSES:
        raise AgentResultError(f"unsupported terminal status: {status!r}")
    if not isinstance(summary, str) or not summary.strip():
        raise AgentResultError("summary is required")
    if len(summary.strip()) > 1000:
        raise AgentResultError("summary too long; canonical result must stay thin")
    if reason is not None and len(reason) > 1200:
        raise AgentResultError("reason too long; put detailed evidence in Issue/PR")
    ev = list(evidence or [])
    if len(ev) > 12 or any(not isinstance(x, str) or len(x) > 400 for x in ev):
        raise AgentResultError("evidence must be <=12 concise strings")
    result = {
        "schema_version": RESULT_SCHEMA_VERSION,
        "kind": "agent-result",
        "result_id": result_id,
        "issue": context.issue,
        "work_goal_id": context.work_goal_id,
        "ready_epoch": context.ready_epoch,
        "status": status,
        "current_round": int(current_round or context.current_round),
        "active_pr": int(active_pr) if active_pr is not None else None,
        "head_sha": head_sha,
        "summary": summary.strip(),
        "reason": reason,
        "evidence": ev,
    }
    return result


def serialize_result(result: dict[str, Any]) -> str:
    validate_result(result)
    return RESULT_MARKER + "\n```json\n" + json.dumps(
        result, ensure_ascii=False, indent=2) + "\n```"


def validate_result(result: dict[str, Any], *, context: ResultContext | None = None) -> dict[str, Any]:
    if not isinstance(result, dict):
        raise AgentResultError("agent result must be object")
    if result.get("schema_version") != RESULT_SCHEMA_VERSION or result.get("kind") != "agent-result":
        raise AgentResultError("agent-result schema/kind mismatch")
    if result.get("status") not in TERMINAL_STATUSES:
        raise AgentResultError("agent-result terminal status invalid")
    for key in ("result_id", "work_goal_id", "summary"):
        if not isinstance(result.get(key), str) or not result[key]:
            raise AgentResultError(f"agent-result {key} missing")
    if not isinstance(result.get("issue"), int) or result["issue"] <= 0:
        raise AgentResultError("agent-result issue invalid")
    if not isinstance(result.get("current_round"), int) or result["current_round"] <= 0:
        raise AgentResultError("agent-result current_round invalid")
    if len(result["summary"]) > 1000:
        raise AgentResultError("agent-result summary exceeds thin-envelope limit")
    evidence = result.get("evidence")
    if not isinstance(evidence, list) or len(evidence) > 12:
        raise AgentResultError("agent-result evidence invalid")
    if context is not None:
        if result["issue"] != context.issue or result["work_goal_id"] != context.work_goal_id:
            raise AgentResultError("agent-result Issue/Work Goal identity mismatch")
        if context.ready_epoch is not None and result.get("ready_epoch") != context.ready_epoch:
            raise AgentResultError("agent-result ready_epoch stale/mismatch")
    return result


def parse_result_comment(body: str, *, context: ResultContext | None = None) -> dict[str, Any]:
    value = _json_block(_RESULT_RE, body, "agent-result")
    if value is None:
        raise AgentResultError("agent-result/v1 marker missing")
    return validate_result(value, context=context)
