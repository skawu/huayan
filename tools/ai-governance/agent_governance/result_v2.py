#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- Result v2 (the ONE Developer delivery fact, #2443 §D).

#2446: an agent-result/v2 comment is append-only and immutable, and MUST bind
``dispatch_id``.  Canonical fields:

    schema_version=2, result_id, issue, work_goal_id, package_id, dispatch_id,
    status, active_pr, head_sha, summary, evidence

``status`` = waiting-review | blocked | needs-decision | partial |
completed-execution.  ``waiting-review`` is proven by result + live PR/head,
NOT by any runtime lifecycle (v2 deletes the runtime state machine).

Same dispatch: identical duplicates collapse (idempotent RESULT0); a
conflicting payload for the same dispatch BLOCKs RESULT_CONFLICT.  Results of a
stale (previous) dispatch are history only and never authorize current
execution.
"""
from __future__ import annotations

import hashlib
import json
import re
import uuid
from dataclasses import dataclass
from typing import Any, Dict, List, Optional

SCHEMA_VERSION = 2
RESULT_STATUSES = frozenset({
    "waiting-review", "blocked", "needs-decision", "partial",
    "completed-execution",
})

REQUIRED_KEYS = (
    "schema_version", "result_id", "issue", "work_goal_id", "package_id",
    "dispatch_id", "status", "active_pr", "head_sha", "summary",
)

_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class ResultV2Error(Exception):
    pass


@dataclass(frozen=True)
class ResultRecord:
    schema_version: int
    result_id: str
    issue: int
    work_goal_id: str
    package_id: str
    dispatch_id: str
    status: str
    active_pr: Optional[int]
    head_sha: Optional[str]
    summary: str
    evidence: str
    body_fingerprint: str

    def as_dict(self) -> Dict[str, Any]:
        return {
            "schema_version": self.schema_version,
            "result_id": self.result_id,
            "issue": self.issue,
            "work_goal_id": self.work_goal_id,
            "package_id": self.package_id,
            "dispatch_id": self.dispatch_id,
            "status": self.status,
            "active_pr": self.active_pr,
            "head_sha": self.head_sha,
            "summary": self.summary,
            "evidence": self.evidence,
        }


def result_fingerprint(res: Dict[str, Any]) -> str:
    canonical = json.dumps(res, sort_keys=True, ensure_ascii=False,
                           separators=(",", ":"))
    return hashlib.sha256(canonical.encode("utf-8")).hexdigest()


def _parse_result_block(body: str):
    """Yield the inner JSON object of every canonical Result v2 comment block."""
    body = body or ""
    idx = 0
    marker = "<!-- huayan-result:v2 -->"
    while True:
        start = body.find(marker, idx)
        if start < 0:
            break
        fence = body.find("```", start)
        open_brace = body.find("{", fence) if fence >= 0 else -1
        if open_brace < 0:
            idx = (start + len(marker)) if start >= 0 else (idx + 1)
            continue
        depth = 0
        i = open_brace
        in_str = False
        esc = False
        while i < len(body):
            ch = body[i]
            if in_str:
                if esc:
                    esc = False
                elif ch == "\\":
                    esc = True
                elif ch == '"':
                    in_str = False
            else:
                if ch == '"':
                    in_str = True
                elif ch == "{":
                    depth += 1
                elif ch == "}":
                    depth -= 1
                    if depth == 0:
                        try:
                            yield json.loads(body[open_brace:i + 1])
                        except json.JSONDecodeError:
                            pass
                        break
            i += 1
        idx = open_brace + 1


def _validate(raw: Any) -> Optional[str]:
    if not isinstance(raw, dict):
        return "result payload is not an object"
    if raw.get("schema_version") != SCHEMA_VERSION:
        return "schema_version must be %d" % SCHEMA_VERSION
    for key in REQUIRED_KEYS:
        if key not in raw:
            return "required result key missing: %r" % key
    if not isinstance(raw.get("issue"), int) or raw["issue"] <= 0:
        return "issue must be a positive integer"
    status = raw.get("status")
    if status not in RESULT_STATUSES:
        return "invalid status %r" % (status,)
    active_pr = raw.get("active_pr")
    if active_pr is not None and not isinstance(active_pr, int):
        return "active_pr must be int or null"
    head_sha = raw.get("head_sha")
    if head_sha is not None and not _SHA_RE.fullmatch(str(head_sha)):
        return "head_sha must be 40 hex or null"
    return None


def parse_results(body: str) -> List[ResultRecord]:
    """Parse all canonical Result v2 records (append-only, newest last)."""
    records = []
    for raw in _parse_result_block(body):
        err = _validate(raw)
        if err:
            continue
        records.append(ResultRecord(
            schema_version=SCHEMA_VERSION, result_id=raw["result_id"],
            issue=raw["issue"], work_goal_id=raw["work_goal_id"],
            package_id=raw["package_id"], dispatch_id=raw["dispatch_id"],
            status=raw["status"], active_pr=raw.get("active_pr"),
            head_sha=raw.get("head_sha"), summary=raw.get("summary") or "",
            evidence=raw.get("evidence") or "",
            body_fingerprint=result_fingerprint(raw)))
    return records


def parse_result_comment(body: str) -> Optional[ResultRecord]:
    records = parse_results(body)
    if len(records) != 1:
        return None
    return records[0]


def new_result_id() -> str:
    return uuid.uuid4().hex


def build_result_comment(*, result_id, issue, work_goal_id, package_id,
                         dispatch_id, status, active_pr=None, head_sha=None,
                         summary="", evidence="") -> str:
    payload = {
        "schema_version": SCHEMA_VERSION,
        "result_id": result_id,
        "issue": int(issue),
        "work_goal_id": work_goal_id,
        "package_id": package_id,
        "dispatch_id": dispatch_id,
        "status": status,
        "active_pr": active_pr,
        "head_sha": head_sha,
        "summary": summary,
        "evidence": evidence,
    }
    return ("<!-- huayan-result:v2 -->\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def latest_for_dispatch(results: List[ResultRecord], dispatch_id: str,
                        package_id: str) -> Optional[ResultRecord]:
    """Latest valid result for the CURRENT dispatch (others are history)."""
    current = [r for r in results
               if r.dispatch_id == dispatch_id and r.package_id == package_id]
    if not current:
        return None
    return current[-1]


def detect_conflict(results: List[ResultRecord], dispatch_id: str,
                    package_id: str) -> Optional[str]:
    """Return a conflict description when two identical-fingerprint-disjoint
    results share the same dispatch (conflicting payloads => RESULT_CONFLICT).

    Identical duplicates (same canonical payload) collapse and are not a
    conflict; any two DIFFERENT payloads for the same dispatch are.
    """
    current = [r for r in results
               if r.dispatch_id == dispatch_id and r.package_id == package_id]
    if len(current) < 2:
        return None
    first_fp = current[0].body_fingerprint
    for rec in current[1:]:
        if rec.body_fingerprint != first_fp:
            return ("conflicting Result v2 payloads for dispatch %s "
                    "(result_ids %s, %s)" % (dispatch_id,
                                             current[0].result_id,
                                             rec.result_id))
    return None
