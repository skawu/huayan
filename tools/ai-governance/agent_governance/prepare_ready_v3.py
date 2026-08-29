#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- Ready migration / cutover (#2443 §7, #2446 §6).

Owner ``prepare_ready_v3`` migrates a legacy task to a SINGLE v2 Owner Control:

    1. live Project/native-parent Admission PASS first;
    2. map the legacy ``huayan-execution:v1`` planning fields to v2;
    3. DEMOTE/REMOVE the legacy executable block so the old resolver can no
       longer treat it as Ready (no v1/v2 parallel authority);
    4. create exactly one v2 Control with ONE new dispatch_id;
    5. exact read-back showing ONLY the v2 canonical control;
    6. Ready.

No one-shot full-repo migration is required -- this is lazy migration when a
task enters Ready.  A legacy-only task stays MIGRATION_REQUIRED for the v2
resolver until this runs; a v1+v2 dual body BLOCKs DUAL_AUTHORITY.
"""
from __future__ import annotations

import uuid
from dataclasses import dataclass
from typing import Any, Callable, Dict, List, Optional, Tuple

from agent_governance import work_control_v2 as WC

# Decision codes.
OK = "OK"
ALREADY_MIGRATED = "ALREADY_MIGRATED"
ADMISSION_FAILED = "ADMISSION_FAILED"
CONTROL_INVALID = "CONTROL_INVALID"
DUAL_AUTHORITY = "DUAL_AUTHORITY"
LEGACY_MISSING = "LEGACY_MISSING"
TRANSPORT = "TRANSPORT"
READBACK_MISMATCH = "READBACK_MISMATCH"

# Legacy marker(s) that carry the executable package + ready receipt.
LEGACY_EXEC_MARKER = "<!-- huayan-execution:v1 -->"
LEGACY_READY_MARKER = "<!-- ready-publication:v1 -->"

# Planning fields copied from legacy huayan-execution:v1 -> v2 Control.
LEGACY_MAPPING = (
    "package_id", "work_goal_id", "priority", "queue_order",
    "executor_profile", "route", "dependencies", "base_policy", "owner_gate",
    "max_rounds", "planned_exit",
)

# v2 Control fields NOT derived from legacy (frozen semantics).
V2_ONLY_DEFAULTS = {
    "mode": "fresh",
    "correction": None,
    "revision": 1,
}


class ReadyMigrationError(Exception):
    pass


@dataclass
class ReadyTransport:
    """GitHub-shaped transport (read_issue / write_issue), injectable."""
    read_issue: Callable[[int], str]
    write_issue: Callable[[int, str], Any]


@dataclass
class MigrationReceipt:
    ok: bool
    code: str
    reason: str
    issue: int
    dispatch_id: Optional[str] = None
    control_fingerprint: Optional[str] = None
    rewritten: bool = False


def _extract_legacy_execution(body: str) -> Optional[Dict[str, Any]]:
    """Extract the legacy huayan-execution:v1 inner dict (fail-closed).

    Balanced-brace aware (the wrapper contains nested ``huayan_execution``).
    """
    import json
    import re
    body = body or ""
    marker = "<!-- huayan-execution:v1 -->"
    start = body.find(marker)
    if start < 0:
        return None
    fence = body.find("```", start)
    open_brace = body.find("{", fence) if fence >= 0 else -1
    if open_brace < 0:
        return None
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
                    break
        i += 1
    try:
        wrapper = json.loads(body[open_brace:i + 1])
    except (json.JSONDecodeError, ValueError):
        return None
    execution = wrapper.get("huayan_execution") if isinstance(wrapper, dict) \
        else None
    return execution if isinstance(execution, dict) else None


def demote_legacy_execution(body: str) -> str:
    """Remove/neutralize the legacy executable block from ``body``.

    Replaces the legacy huayan-execution:v1 block with an explicit
    ``demoted-by-v3`` comment so the old resolver can no longer read a ready
    executable (no v1/v2 parallel authority).  Returns the cleaned body.
    """
    body = body or ""
    marker = "<!-- huayan-execution:v1 -->"
    start = body.find(marker)
    if start < 0:
        return body
    fence = body.find("```", start)
    close_fence = body.find("```", fence + 3) if fence >= 0 else -1
    if close_fence < 0:
        # No well-formed block; neutralise the marker only.
        return body.replace(marker, "<!-- huayan-execution:v1-demoted-by-v3 -->", 1)
    block_end = close_fence + 3
    demoted = ("<!-- huayan-execution:v1-demoted-by-v3 -->\n"
               "```json\n{\"demoted_by_v3\": true, "
               "\"reason\": \"migrated to work-control:v2\"}\n```")
    return body[:start] + demoted + body[block_end:]


def build_v2_control_from_legacy(execution: Dict[str, Any], issue: int,
                                 dispatch_id: str) -> Dict[str, Any]:
    """Map legacy planning fields to a COMPLETE v2 Control payload.

    Fail-closed: a missing/invalid legacy planning field is a hard error -- an
    incomplete migration must never publish a partial Authority.
    """
    mapped: Dict[str, Any] = {}
    for key in LEGACY_MAPPING:
        if key not in execution or execution.get(key) in (None, ""):
            raise ReadyMigrationError(
                "legacy huayan-execution missing required planning field %r"
                % key)
        mapped[key] = execution[key]
    max_rounds = execution.get("max_rounds")
    if not isinstance(max_rounds, int) or max_rounds < 1:
        raise ReadyMigrationError("legacy max_rounds invalid: %r" % max_rounds)
    priority = execution.get("priority")
    if priority not in WC.PRIORITIES:
        raise ReadyMigrationError("legacy priority invalid: %r" % priority)
    dependencies = execution.get("dependencies")
    if not isinstance(dependencies, dict):
        raise ReadyMigrationError("legacy dependencies must be an object")
    return WC.build_control_payload(
        work_goal_id=mapped["work_goal_id"], issue=int(issue),
        package_id=mapped["package_id"], state="ready",
        dispatch_id=dispatch_id, round_=1, max_rounds=max_rounds,
        mode="fresh", priority=priority, queue_order=mapped["queue_order"],
        executor_profile=mapped["executor_profile"], route=mapped["route"],
        dependencies=dependencies, base_policy=mapped["base_policy"],
        owner_gate=mapped["owner_gate"], planned_exit=mapped["planned_exit"],
        correction=None, revision=1)


def prepare_ready_v3(transport: ReadyTransport, issue: int,
                     admission_pass: bool) -> MigrationReceipt:
    """Run the frozen Ready migration producing exactly one v2 Control."""
    # 1. Admission must PASS first.
    if admission_pass is not True:
        return MigrationReceipt(ok=False, code=ADMISSION_FAILED, issue=issue,
                                reason="Admission not PASS before migration")

    # 2. read live + validate exactly-one v2 control (idempotent).
    try:
        body = transport.read_issue(issue)
    except Exception as exc:  # noqa: BLE001
        return MigrationReceipt(ok=False, code=TRANSPORT, issue=issue,
                                reason="live read failed: %s" % exc)
    ctrl = WC.classify_control(body)
    # #2446 Round-2 blocker 7: DUAL_AUTHORITY must be checked BEFORE any
    # ALREADY_MIGRATED success.  A valid v2 Control coexisting with an
    # executable legacy block is v1+v2 parallel authority -- NEVER a successful
    # (or idempotent) migration.
    if ctrl.state == "VALID":
        if WC.has_dual_authority(body, ctrl):
            return MigrationReceipt(ok=False, code=DUAL_AUTHORITY, issue=issue,
                                    reason="valid v2 Control coexists with "
                                           "executable legacy Authority "
                                           "(v1+v2 dual); BLOCK, not migrated")
        return MigrationReceipt(ok=True, code=ALREADY_MIGRATED, issue=issue,
                                dispatch_id=ctrl.payload.get("dispatch_id"),
                                control_fingerprint=ctrl.fingerprint,
                                rewritten=False,
                                reason="v2 Control already present; no rewrite")
    if ctrl.hard_block:
        return MigrationReceipt(ok=False, code=CONTROL_INVALID, issue=issue,
                                reason="v2 Control %s: %s"
                                       % (ctrl.state, ctrl.error))

    # 3. ensure no dual authority (v1 + v2) at migration time.
    # ``ctrl`` above is ABSENT/non-hard-blocked, so no VALID v2 exists here; a
    # dual authority (valid v2 Control + legacy) must never be migrated over.
    if ctrl.is_valid:
        return MigrationReceipt(ok=False, code=DUAL_AUTHORITY, issue=issue,
                                reason="v1+v2 dual authority present")

    # 4. extract legacy planning fields.
    execution = _extract_legacy_execution(body)
    if execution is None:
        return MigrationReceipt(ok=False, code=LEGACY_MISSING, issue=issue,
                                reason="no legacy huayan-execution:v1 to "
                                       "migrate")
    try:
        dispatch_id = uuid.uuid4().hex
        desired = build_v2_control_from_legacy(execution, issue, dispatch_id)
    except ReadyMigrationError as exc:
        return MigrationReceipt(ok=False, code=CONTROL_INVALID, issue=issue,
                                reason=str(exc))

    # 5. demote legacy executable block + append the v2 Control.
    desired_body = demote_legacy_execution(body)
    desired_body = WC.upsert_for_update(desired_body, desired)

    # 5b. #2446 Round-2 blocker 9: pre-write live-drift guard.  A stale Owner
    # snapshot must never overwrite a concurrent body change, so re-read and
    # compare before the single PATCH.
    try:
        fresh = transport.read_issue(issue)
    except Exception as exc:  # noqa: BLE001
        return MigrationReceipt(ok=False, code=TRANSPORT, issue=issue,
                                reason="pre-write reread failed: %s" % exc)
    if fresh != body:
        return MigrationReceipt(ok=False, code=TRANSPORT, issue=issue,
                                reason="live body changed between read and "
                                       "write (concurrent edit); zero write")
    body = fresh

    # 6. PATCH once.
    try:
        transport.write_issue(issue, desired_body)
    except Exception as exc:  # noqa: BLE001
        return MigrationReceipt(ok=False, code=TRANSPORT, issue=issue,
                                reason="migration PATCH failed: %s" % exc)

    # 7. exact read-back showing ONLY v2.
    try:
        readback = transport.read_issue(issue)
    except Exception as exc:  # noqa: BLE001
        return MigrationReceipt(ok=False, code=TRANSPORT, issue=issue,
                                reason="post-write read-back failed: %s" % exc)
    if readback != desired_body:
        return MigrationReceipt(ok=False, code=READBACK_MISMATCH, issue=issue,
                                reason="exact read-back != desired body")
    post = WC.classify_control(readback)
    if not post.is_valid:
        return MigrationReceipt(ok=False, code=READBACK_MISMATCH, issue=issue,
                                reason="read-back Control not VALID: %s"
                                       % post.error)
    if WC.has_dual_authority(readback, post):
        return MigrationReceipt(ok=False, code=READBACK_MISMATCH, issue=issue,
                                reason="legacy executable still present after "
                                       "demotion")
    return MigrationReceipt(ok=True, code=OK, issue=issue,
                            dispatch_id=post.payload.get("dispatch_id"),
                            control_fingerprint=post.fingerprint, rewritten=True,
                            reason="v2 Control migrated and exact read-back "
                                   "verified; legacy executable demoted")


# --------------------------------------------------------------------------- #
# #2446 Round-2 blocker 2: Owner Ready cutover entry (CLI)
# --------------------------------------------------------------------------- #
# The standard remote-main Owner actuator must produce/migrate exactly one v2
# Control BEFORE Developer resolution, so a legacy-only Ready can never
# deadlock at MIGRATION_REQUIRED.  This CLI is the v2 replacement for the
# legacy prepare_ready_v2.py actuator: it collects live Admission (tuple-correct
# gh_cmd), runs the v2 migration, and emits READY0 with the new dispatch_id.


def _gh_tuple_call(cmd) -> Tuple[int, str, str]:
    import subprocess
    proc = subprocess.run(list(cmd), capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def main(argv: Optional[List[str]] = None) -> int:
    import argparse
    import json
    import subprocess

    parser = argparse.ArgumentParser(
        prog="prepare_ready_v3",
        description="Owner v2 Ready migration (produces exactly one v2 Control)")
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--project-number", type=int, default=2)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    def _read_issue(i: int) -> str:
        raw = subprocess.run(
            ["gh", "api", f"repos/{args.repo}/issues/{int(i)}"],
            capture_output=True, text=True, encoding="utf-8", errors="replace")
        if raw.returncode != 0:
            raise ReadyMigrationError(
                "live issue read failed: %s" % (raw.stderr or raw.stdout))
        data = json.loads(raw.stdout or "{}")
        return str(data.get("body") or "")

    def _write_issue(i: int, body: str) -> dict:
        raw = subprocess.run(
            ["gh", "api", f"repos/{args.repo}/issues/{int(i)}",
             "-X", "PATCH", "-f", f"body={body}"],
            capture_output=True, text=True, encoding="utf-8", errors="replace")
        if raw.returncode != 0:
            raise ReadyMigrationError(
                "migration PATCH failed: %s" % (raw.stderr or raw.stdout))
        return {"ok": True}

    transport = ReadyTransport(read_issue=_read_issue, write_issue=_write_issue)

    # Live Admission PASS first (blocker 1 tuple contract; a failed/unreadable
    # Admission is NOT a PASS and must never migrate).
    try:
        body = _read_issue(args.issue)
        from agent_governance.ready_admission import (
            collect_project_admission, evaluate_ready_admission,
            parse_expected_from_issue,
        )
        expected = parse_expected_from_issue({"number": args.issue, "body": body})
        facts = collect_project_admission(
            args.issue, args.project_number,
            parent_issue=expected.parent_wbs_number,
            repo=args.repo, gh_cmd=_gh_tuple_call)
        admission = evaluate_ready_admission(facts, expected)
        admission_pass = bool(admission.get("ok"))
    except Exception as exc:  # noqa: BLE001 -- Admission failure is NOT a PASS
        admission_pass = False

    result = prepare_ready_v3(transport, args.issue, admission_pass)
    out = {
        "ok": result.ok,
        "code": "READY0" if result.ok else result.code,
        "issue": args.issue,
        "dispatch_id": result.dispatch_id,
        "control_fingerprint": result.control_fingerprint,
        "reason": result.reason,
        "rewritten": result.rewritten,
    }
    print(json.dumps(out, ensure_ascii=False, indent=2) if args.json
          else ("PASS [READY0] Issue #%d v2 Control dispatch_id=%s"
                % (args.issue, result.dispatch_id) if result.ok
                else "BLOCK [%s] %s" % (result.code, result.reason)))
    return 0 if result.ok else 1


if __name__ == "__main__":
    import sys as _sys
    _sys.exit(main())
