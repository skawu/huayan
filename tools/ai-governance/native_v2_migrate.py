#!/usr/bin/env python3
"""Owner-side one-way v1 -> Native-v2 migration input (RB-06 / #2945).

Produces the Work Control v2 block for a legacy v1 task, preserving Work
Goal / package identity EXACTLY, with render->parse readback proof. This is
INPUT preparation only (Owner action applies it); after migration the task
carries exactly-one v2 Authority and no executable v1 machine-state remains.
No dual executable authority is ever produced.

Role identifiers are normalized through the one canonical Role Catalog / Huayan
Project Role Manifest. Legacy aliases may be supplied as migration input, but
new Work Control output always carries a canonical Executor Profile ID.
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

from agent_governance import roles  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


class MigrationError(RuntimeError):
    pass


#: v1 carrier markers whose continued presence would mean dual authority.
_V1_AUTHORITY_MARKERS = ("<!-- huayan-execution:v1 -->",
                         "<!-- ready-publication:v1 -->")


def _canonical_executor_profile(value: str | None) -> str:
    try:
        model = roles.load_role_model()
        if value is None:
            enabled = roles.enabled_executor_profiles(model=model)
            if len(enabled) != 1:
                raise roles.RoleModelError(
                    "executor_profile is required when the Project Role Manifest enables != 1 Executor Profile"
                )
            profile = enabled[0]
        else:
            profile = roles.normalize_role_id(value, model=model)
        if roles.role_family(profile, model=model) != "executor":
            raise roles.RoleModelError(f"profile is not an Executor: {profile}")
        if not roles.is_enabled_profile(profile, model=model):
            raise roles.RoleModelError(
                f"Executor profile disabled by Project Role Manifest: {profile}"
            )
        return profile
    except roles.RoleModelError as exc:
        raise MigrationError(str(exc)) from exc


def build_work_control_v2(*, issue: int, work_goal_id: str, package_id: str,
                          priority: str = "P1", queue_order: int = 0,
                          route: str = "governance.native-v2",
                          executor_profile: str | None = None,
                          max_rounds: int = 2, planned_exit: str = "waiting-review",
                          owner_gate: str = "not-required",
                          base_policy: str = "protected-main",
                          dependencies: dict | None = None) -> wc.WorkControlV2:
    """Deterministic revision-1 WC for a migrated legacy task."""
    canonical_executor = _canonical_executor_profile(executor_profile)
    control = wc.WorkControlV2(
        revision=1, work_goal_id=str(work_goal_id), issue=int(issue),
        package_id=str(package_id), state=wc.STATE_READY,
        dispatch_id=uuid.uuid4().hex, round=1, max_rounds=int(max_rounds),
        mode=wc.MODE_RESUME, priority=str(priority),
        queue_order=int(queue_order), executor_profile=canonical_executor,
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
    try:
        canonical_executor = _canonical_executor_profile(control.executor_profile)
    except MigrationError as exc:
        raise MigrationError(f"post-migration executor profile invalid: {exc}") from exc
    if canonical_executor != control.executor_profile:
        raise MigrationError(
            "post-migration Work Control must emit canonical Executor Profile IDs"
        )
    return {"ok": True, "work_goal_id": control.work_goal_id,
            "package_id": control.package_id,
            "dispatch_id": control.dispatch_id, "state": control.state,
            "executor_profile": canonical_executor}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--work-goal-id", required=True)
    parser.add_argument("--package-id", required=True)
    parser.add_argument("--priority", default="P1")
    parser.add_argument("--executor-profile",
                        help="canonical Executor Profile; legacy alias accepted only as migration input")
    parser.add_argument("--body-file", help="legacy Issue body (Owner-supplied)")
    args = parser.parse_args(argv)
    body = Path(args.body_file).read_text(encoding="utf-8") \
        if args.body_file else ""
    try:
        control = build_work_control_v2(
            issue=args.issue, work_goal_id=args.work_goal_id,
            package_id=args.package_id, priority=args.priority,
            executor_profile=args.executor_profile)
        new_body = migration_block(body, control)
        fact = verify_no_dual_authority(new_body)
    except MigrationError as exc:
        print(json.dumps({"ok": False, "error": str(exc)}, ensure_ascii=False))
        return 1
    print(json.dumps({"ok": True, "block": wc.render_work_control(control),
                      "readback": fact}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
