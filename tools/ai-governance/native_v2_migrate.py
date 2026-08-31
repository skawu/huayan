#!/usr/bin/env python3
"""Owner-only one-time migration from legacy v1 task authority to Native-v2.

Migration is not an ordinary Developer execution path. It requires current
Structural Admission, preserves exact package/work-goal identity, performs one
Issue-body PATCH that simultaneously removes executable v1 carriers and creates
one Work Control v2, then exact-readbacks the result.
"""
from __future__ import annotations

import argparse
import json
import subprocess
from typing import Any, Sequence

import native_v2
from agent_governance import migrate_legacy_v1 as migration
from agent_governance import work_control_v2_owner as owner

FULL_REPO = native_v2.FULL_REPO


class MigrationAdapterError(Exception):
    pass


def _run(cmd: Sequence[str], *, payload: dict[str, Any] | None = None) -> str:
    proc = subprocess.run(
        list(cmd), input=(json.dumps(payload, ensure_ascii=False) if payload is not None else None),
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise MigrationAdapterError((proc.stderr or proc.stdout or "gh failed").strip())
    return proc.stdout


def _json(cmd: Sequence[str], *, payload: dict[str, Any] | None = None) -> Any:
    raw = _run(cmd, payload=payload)
    try:
        return json.loads(raw)
    except json.JSONDecodeError as exc:
        raise MigrationAdapterError(f"invalid GitHub JSON: {exc}") from exc


def fetch_open_issue(issue: int) -> dict[str, Any]:
    data = _json(["gh", "api", f"repos/{FULL_REPO}/issues/{issue}"])
    if not isinstance(data, dict) or data.get("state") != "open":
        raise MigrationAdapterError(f"Issue #{issue} is not readable OPEN")
    if data.get("number") not in (None, issue):
        raise MigrationAdapterError(f"Issue #{issue} identity mismatch")
    return data


def patch_body(issue: int, body: str) -> None:
    _json(
        ["gh", "api", f"repos/{FULL_REPO}/issues/{issue}", "-X", "PATCH", "--input", "-"],
        payload={"body": body},
    )


def migrate(issue: int, *, dry_run: bool = False) -> dict[str, Any]:
    first = fetch_open_issue(issue)
    body = str(first.get("body") or "")
    legacy = migration.parse_legacy_execution(body)

    admission = native_v2.structural_admission(issue, body)
    if not admission.ok:
        raise MigrationAdapterError(
            f"Structural Admission BLOCK [{admission.code}]: {admission.reason}")

    expected = owner.body_fingerprint(body)
    prepared = migration.prepare_migration(
        body, issue=issue, expected_body_fingerprint=expected)

    # Immediate pre-write reread: no body, legacy identity, or v2-carrier drift.
    second = fetch_open_issue(issue)
    live_body = str(second.get("body") or "")
    if owner.body_fingerprint(live_body) != expected:
        raise MigrationAdapterError("pre-write body fingerprint drift")
    live_legacy = migration.parse_legacy_execution(live_body)
    if live_legacy != legacy:
        raise MigrationAdapterError("legacy package/work-goal contract drift")

    if dry_run:
        return {
            "ok": True,
            "dry_run": True,
            "code": "MIGRATE-V2-PLAN0",
            "issue": issue,
            "package_id": legacy.package_id,
            "work_goal_id": legacy.work_goal_id,
            "dispatch_id": prepared.new_control.dispatch_id,
        }

    patch_body(issue, prepared.new_body)
    after = fetch_open_issue(issue)
    migrated = migration.verify_migrated_body(
        str(after.get("body") or ""), prepared, legacy)
    return {
        "ok": True,
        "code": "MIGRATE-V2-0",
        "issue": issue,
        "package_id": migrated.package_id,
        "work_goal_id": migrated.work_goal_id,
        "dispatch_id": migrated.dispatch_id,
        "revision": migrated.revision,
        "round": migrated.round,
        "state": migrated.state,
        "legacy_executable_authority": 0,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args(argv)
    try:
        if args.issue <= 0:
            raise MigrationAdapterError("issue must be positive")
        result = migrate(args.issue, dry_run=args.dry_run)
    except (MigrationAdapterError, migration.LegacyMigrationError,
            owner.OwnerTransitionError, native_v2.NativeV2Error) as exc:
        print(json.dumps({"ok": False, "code": "MIGRATE-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
