#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""One-time Owner migration tool: legacy v1 -> Native v2 Work Control (#2537).

OWNER-ONLY.  This is the one-time Owner migration/bootstrap path that creates
or activates a v2 Work Control for a legacy task WITHOUT using legacy Ready as
a continuing authority (#2535 §11, §12).

For each target Issue:
  1. Read the current body; parse the v1 ``huayan-execution:v1`` block.
  2. Run Ready-independent Structural Admission (no state=ready required).
  3. On PASS, construct exactly-one v2 Work Control (fresh ``dispatch_id``).
  4. In a SINGLE Owner-controlled body mutation: inject the v2 marker + JSON
     block AND demote/remove the executable ``huayan-execution:v1`` and the
     ``machine-state/v1`` carrier so legacy authority is no longer executable.
  5. Read the body back exactly and verify the single v2 Control parses.

MUST be run by Owner (or an Owner-authorized executor).  A Developer must not
invoke it; ordinary Developer self-discovery post-cutover runs Native v2 and
never migrates bodies itself (Developer Task Issue-body PATCH = 0).
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from typing import Any

sys.path.insert(0, __file__ and __file__.rsplit("/", 1)[0] or ".")

from agent_governance import work_control_v2 as wc
import native_v2 as nv

OWNER = "skawu"
REPO = "huayan"
FULL_REPO = "skawu/huayan"

V1_MARKER = "<!-- huayan-execution:v1 -->"
MS_MARKER = "<!-- machine-state/v1 -->"


class MigrationError(Exception):
    pass


def _gh(args: list[str]) -> str:
    import subprocess
    proc = subprocess.run(["gh", "api"] + args, capture_output=True,
                          text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise MigrationError("gh api failed: %s" % (proc.stderr or proc.stdout).strip())
    return proc.stdout


def _gh_json(args: list[str]) -> Any:
    out = _gh(args)
    if not out.strip():
        return None
    return json.loads(out)


def read_body(issue: int) -> str:
    data = _gh_json(["repos/%s/%s/issues/%d" % (OWNER, REPO, issue)])
    return str((data or {}).get("body") or "")


def update_body(issue: int, new_body: str) -> None:
    import subprocess
    proc = subprocess.run(
        ["gh", "api", "--method", "PATCH", "repos/%s/%s/issues/%d" % (OWNER, REPO, issue),
         "-f", "body=" + new_body],
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise MigrationError("gh PATCH failed: %s" % (proc.stderr or proc.stdout).strip())


def _is_executable_marker(body: str, marker: str) -> bool:
    """True if ``marker`` appears NOT inside an HTML comment (i.e. executable)."""
    for line in body.splitlines():
        stripped = line.strip()
        if marker in stripped and not stripped.startswith("<!--"):
            return True
    return False


def _is_executable_v1(body: str) -> bool:
    return _is_executable_marker(body, V1_MARKER)


def _is_executable_ms(body: str) -> bool:
    return _is_executable_marker(body, MS_MARKER)


def _demote_region(lines: list[str], start: int) -> tuple[list[str], int]:
    """Comment out a legacy marker block starting at index ``start``.

    The marker line is replaced by a demotion banner; following lines (until a
    closing code fence) are HTML-commented.  Returns the new lines and the
    index just past the region.
    """
    out = []
    i = 0
    if start > 0:
        out.extend(lines[:start])
    out.append("<!-- DEMOTED-BY-NATIVE-V2-CUTOVER -->\n")
    i = start + 1
    fence_seen = False
    while i < len(lines):
        ln = lines[i]
        stripped = ln.strip()
        if not fence_seen and stripped.startswith("```"):
            fence_seen = True
            out.append("<!-- DEMOTED-BLOCK-END -->\n")
            i += 1
            break
        out.append("<!-- " + ln + " -->")
        i += 1
    out.extend(lines[i:])
    return out, i


def demote_v1_and_v2(body: str, v2_block: str) -> str:
    """Inject the single v2 Control and demote legacy v1 / machine-state/v1.

    The v1 ``huayan-execution:v1`` block and the ``machine-state/v1`` carrier
    are commented out (demoted) rather than hard-deleted, preserving audit
    history while making them non-executable.  The v2 marker is appended so the
    body contains exactly one executable v2 Work Control.
    """
    lines = body.splitlines(keepends=True)
    current = lines
    for marker in (V1_MARKER, MS_MARKER):
        idx = next((k for k, ln in enumerate(current) if marker in ln), None)
        if idx is not None:
            current, _ = _demote_region(current, idx)
    return "".join(current) + "\n" + v2_block


def migrate_issue(issue: int, *, priority: str, queue_order: int,
                  route: str, executor_profile: str,
                  profile: str | None = None,
                  dry_run: bool = False) -> dict[str, Any]:
    """One-time migration of a single legacy issue to v2 Work Control.

    ``dry_run=True`` performs all read-only analysis (structural admission, v2
    Control construction, demotion rendering) and reports what WOULD be
    written, without any GitHub PATCH.  Used for the controlled live probe.
    """
    body = read_body(issue)
    control, code, diag = wc.parse_work_control_v2(body)
    if control is not None:
        return {"issue": issue, "skipped": True,
                "reason": "already has v2 Work Control", "code": code}
    if V1_MARKER not in body:
        return {"issue": issue, "skipped": True,
                "reason": "no legacy huayan-execution:v1 block; nothing to migrate"}

    # Ready-independent structural admission (does NOT require legacy ready).
    expected = nv._parse_static_contract(body, issue)
    if expected is None:
        return {"issue": issue, "skipped": True,
                "reason": "static Owner contract fields missing/ambiguous"}
    try:
        facts = nv.collect_structural_facts(issue, expected["parent_wbs_number"])
        admission = nv.structural_admission_for_issue(issue, body, facts)
    except Exception as exc:  # noqa: BLE001
        return {"issue": issue, "skipped": True,
                "reason": "structural facts unavailable: %s" % exc}
    if not admission.ok:
        return {"issue": issue, "skipped": True,
                "reason": "structural admission FAIL: %s" % admission.reason,
                "code": admission.code}

    work_goal_id = "%s-%s" % (expected["work_type"], issue)
    package_id = "PKG-%s" % issue
    new_control = nv.owner_ready_control(
        issue, work_goal_id=work_goal_id, package_id=package_id,
        priority=priority, queue_order=queue_order, route=route,
        executor_profile=executor_profile,
        ready_epoch="migration-owner-triggered",
        owner_gate=expected["owner_gate"])
    v2_block = nv.render_work_control_block(new_control)
    migrated = demote_v1_and_v2(body, v2_block)

    if dry_run:
        rb_control, rb_code, rb_diag = wc.parse_work_control_v2(migrated)
        return {
            "issue": issue, "dry_run": True,
            "admission": admission.code,
            "v2_dispatch": new_control.dispatch_id,
            "v2_readback_code": rb_code,
            "v1_demoted": "DEMOTED-BY-NATIVE-V2-CUTOVER" in migrated
                          and _is_executable_v1(migrated) is False,
            "machine_state_demoted": "DEMOTED-BY-NATIVE-V2-CUTOVER" in migrated
                                     and _is_executable_ms(migrated) is False,
            "would_patch": True,
        }

    # Single Owner-controlled body mutation, then exact read-back.
    update_body(issue, migrated)
    readback = read_body(issue)
    rb_control, rb_code, rb_diag = wc.parse_work_control_v2(readback)
    if rb_control is None or rb_code != wc.WC_V2_OK:
        return {"issue": issue, "skipped": True,
                "reason": "migration write did not read back a single v2 Control: "
                          + rb_diag, "code": rb_code}
    if rb_control.dispatch_id != new_control.dispatch_id:
        return {"issue": issue, "skipped": True,
                "reason": "migration read-back dispatch_id mismatch"}
    return {
        "issue": issue, "migrated": True,
        "dispatch_id": new_control.dispatch_id,
        "package_id": package_id, "work_goal_id": work_goal_id,
        "admission": admission.code,
        "legacy_v1_demoted": V1_MARKER in readback,
        "machine_state_demoted": MS_MARKER in readback,
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--priority", default="P0")
    parser.add_argument("--queue-order", type=int, default=0)
    parser.add_argument("--route", default="governance.agent-assets")
    parser.add_argument("--executor-profile", default="local-senior-dev")
    parser.add_argument("--dry-run", action="store_true")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    result = migrate_issue(
        args.issue, priority=args.priority, queue_order=args.queue_order,
        route=args.route, executor_profile=args.executor_profile,
        dry_run=args.dry_run)
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        for k, v in result.items():
            print("%s: %s" % (k, v))
    return 0 if (result.get("migrated") or result.get("dry_run")) else 1


if __name__ == "__main__":
    raise SystemExit(main())
