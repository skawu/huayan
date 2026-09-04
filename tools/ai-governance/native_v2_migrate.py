#!/usr/bin/env python3
"""Owner-side one-way v1 -> Native-v2 migration input (RB-06).

Produces the Work Control v2 block for a legacy v1 task, preserving Work
Goal / package identity EXACTLY, with render->parse readback proof.  This is
INPUT preparation only (Owner action applies it); after migration the task
carries exactly-one v2 Authority and no executable v1 machine-state remains.
No dual executable authority is ever produced.
"""
from __future__ import annotations

import argparse
import json
import sys
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as wc  # noqa: E402


class MigrationError(RuntimeError):
    pass


#: v1 carrier markers whose continued presence would mean dual authority.
_V1_AUTHORITY_MARKERS = ("<!-- huayan-execution:v1 -->",
                         "<!-- ready-publication:v1 -->")


def build_work_control_v2(*, issue: int, work_goal_id: str, package_id: str,
                          priority: str = "P1", queue_order: int = 0,
                          route: str = "governance.native-v2",
                          executor_profile: str = "HR-DEV-01",
                          max_rounds: int = 2, planned_exit: str = "waiting-review",
                          owner_gate: str = "not-required",
                          base_policy: str = "protected-main",
                          dependencies: dict | None = None) -> wc.WorkControlV2:
    """Deterministic revision-1 WC for a migrated legacy task."""
    control = wc.WorkControlV2(
        revision=1, work_goal_id=str(work_goal_id), issue=int(issue),
        package_id=str(package_id), state=wc.STATE_READY,
        dispatch_id=uuid.uuid4().hex, round=1, max_rounds=int(max_rounds),
        mode=wc.MODE_RESUME, priority=str(priority),
        queue_order=int(queue_order), executor_profile=str(executor_profile),
        route=str(route), dependencies=dict(dependencies or {}),
        base_policy=str(base_policy), owner_gate=str(owner_gate),
        planned_exit=str(planned_exit), correction=None)
    problem = wc._validate(control)
    if problem:
        raise MigrationError(f"migrated WC invalid: {problem}")
    return control


def migration_block(body: str, control: wc.WorkControlV2) -> str:
    """Append the exact WC v2 block to the legacy body (one-way input)."""
    existing, code, diag = wc.parse_work_control(body)
    if code == wc.WC2_OK:
        raise MigrationError("issue already carries a WC v2 block")
    if code == wc.WC2_DUPLICATE:
        raise MigrationError(f"corrupt legacy body: {diag}")
    block = wc.render_work_control(control)
    sep = "" if not body or body.endswith("\n") else "\n"
    return f"{body}{sep}{block}\n"


def verify_no_dual_authority(body: str) -> dict:
    """After migration: exactly-one WC, zero executable v1 markers."""
    control, code, diag = wc.parse_work_control(body)
    if code != wc.WC2_OK or control is None:
        raise MigrationError(f"post-migration WC invalid: {code} {diag}")
    remaining = [m for m in _V1_AUTHORITY_MARKERS if m in body]
    if remaining:
        raise MigrationError(
            f"executable v1 authority markers remain: {remaining}")
    return {"ok": True, "work_goal_id": control.work_goal_id,
            "package_id": control.package_id,
            "dispatch_id": control.dispatch_id, "state": control.state}


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--work-goal-id", required=True)
    p.add_argument("--package-id", required=True)
    p.add_argument("--priority", default="P1")
    p.add_argument("--body-file", help="legacy Issue body (Owner-supplied)")
    args = p.parse_args(argv)
    body = Path(args.body_file).read_text(encoding="utf-8") \
        if args.body_file else ""
    control = build_work_control_v2(
        issue=args.issue, work_goal_id=args.work_goal_id,
        package_id=args.package_id, priority=args.priority)
    new_body = migration_block(body, control)
    fact = verify_no_dual_authority(new_body)
    print(json.dumps({"ok": True, "block": wc.render_work_control(control),
                      "readback": fact}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
