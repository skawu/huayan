#!/usr/bin/env python3
"""Owner-only production mutation adapter for Native-v2 Work Control.

This is the only ordinary writer of ``huayan-work-control:v2``. It performs:
- fresh-read and optimistic body/revision/dispatch guarding;
- Structural Admission before first Ready publication;
- live PR/head checks for correction;
- merged-PR + main-ancestry checks before completion;
- one Issue-body PATCH followed by exact readback.

It never writes Developer Claim/Result records and never reads legacy v1
execution/machine-state as ordinary authority.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from typing import Any, Sequence

from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as owner
import native_v2

FULL_REPO = native_v2.FULL_REPO
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class OwnerAdapterError(Exception):
    pass


def _run(cmd: Sequence[str], *, payload: dict[str, Any] | None = None) -> str:
    proc = subprocess.run(
        list(cmd), input=(json.dumps(payload, ensure_ascii=False) if payload is not None else None),
        capture_output=True, text=True, encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise OwnerAdapterError((proc.stderr or proc.stdout or "gh failed").strip())
    return proc.stdout


def _json(cmd: Sequence[str], *, payload: dict[str, Any] | None = None) -> Any:
    raw = _run(cmd, payload=payload)
    try:
        return json.loads(raw)
    except json.JSONDecodeError as exc:
        raise OwnerAdapterError(f"invalid GitHub JSON: {exc}") from exc


def fetch_issue(issue: int) -> dict[str, Any]:
    data = _json(["gh", "api", f"repos/{FULL_REPO}/issues/{issue}"])
    if not isinstance(data, dict) or data.get("state") != "open":
        raise OwnerAdapterError(f"Issue #{issue} is not readable OPEN")
    return data


def fetch_pr(pr: int) -> dict[str, Any]:
    data = _json(["gh", "api", f"repos/{FULL_REPO}/pulls/{pr}"])
    if not isinstance(data, dict):
        raise OwnerAdapterError(f"PR #{pr} unreadable")
    return data


def patch_issue_body(issue: int, body: str) -> None:
    _json(
        ["gh", "api", f"repos/{FULL_REPO}/issues/{issue}", "-X", "PATCH", "--input", "-"],
        payload={"body": body},
    )


def expected_authority(body: str) -> owner.ExpectedAuthority:
    ctl = owner.current_control(body)
    return owner.ExpectedAuthority(
        owner.body_fingerprint(body),
        ctl.revision if ctl else None,
        ctl.dispatch_id if ctl else None,
    )


def require_live_pr_head(pr: int, reviewed_head: str) -> None:
    data = fetch_pr(pr)
    head = str(((data.get("head") or {}).get("sha") or "")).lower()
    expected = reviewed_head.lower()
    if data.get("state") != "open" or not _SHA_RE.fullmatch(head) or head != expected:
        raise OwnerAdapterError(
            f"correction PR/head drift: pr={pr} state={data.get('state')} head={head!r}")


def require_merged_on_main(pr: int) -> str:
    data = fetch_pr(pr)
    merge_sha = str(data.get("merge_commit_sha") or "").lower()
    if not data.get("merged_at") or not _SHA_RE.fullmatch(merge_sha):
        raise OwnerAdapterError(f"PR #{pr} is not merged with exact merge SHA")
    compare = _json([
        "gh", "api", f"repos/{FULL_REPO}/compare/{merge_sha}...main"
    ])
    status = compare.get("status") if isinstance(compare, dict) else None
    if status not in {"ahead", "identical"}:
        raise OwnerAdapterError(
            f"merged PR commit is not proven ancestor of main: status={status!r}")
    return merge_sha


def _prepare(args: argparse.Namespace, body: str) -> owner.PreparedMutation:
    exp = expected_authority(body)
    action = args.action
    if action == "ready":
        gate = native_v2.structural_admission(args.issue, body)
        if not gate.ok:
            raise OwnerAdapterError(f"Structural Admission BLOCK [{gate.code}]: {gate.reason}")
        return owner.prepare_ready(
            body, exp,
            issue=args.issue,
            work_goal_id=args.work_goal_id,
            package_id=args.package_id,
            priority=args.priority,
            queue_order=args.queue_order,
            route=args.route,
            executor_profile=args.executor_profile,
            ordered_children=[args.issue],
            dependencies={"issues": args.dependency_issue, "prs": args.dependency_pr},
            owner_gate=args.owner_gate,
        )
    ctl = owner.current_control(body)
    if ctl is None:
        raise OwnerAdapterError(f"action={action} requires existing Work Control")
    if action == "correction":
        require_live_pr_head(args.pr, args.reviewed_head)
        return owner.prepare_correction(
            body, exp, pr=args.pr, reviewed_head=args.reviewed_head,
            instruction_ref=args.instruction_ref)
    if action == "reclaim":
        return owner.prepare_reclaim(body, exp, reason=args.reason)
    if action == "block":
        return owner.prepare_task_health_block(body, exp, reason=args.reason)
    if action == "completed":
        require_merged_on_main(args.pr)
        return owner.prepare_completed(body, exp)
    raise OwnerAdapterError(f"unsupported action {action!r}")


def apply(args: argparse.Namespace) -> dict[str, Any]:
    first = fetch_issue(args.issue)
    body = str(first.get("body") or "")
    prepared = _prepare(args, body)

    # Re-read immediately before mutation. Any concurrent edit/revision/dispatch
    # change invalidates the prepared write before the PATCH is sent.
    second = fetch_issue(args.issue)
    live_body = str(second.get("body") or "")
    owner.assert_expected_authority(
        live_body,
        expected_authority(body),
        allow_absent=(owner.current_control(body) is None),
    )
    if owner.body_fingerprint(live_body) != prepared.before_fingerprint:
        raise OwnerAdapterError("pre-write body fingerprint drift")

    if args.dry_run:
        return {
            "ok": True, "dry_run": True, "issue": args.issue,
            "action": args.action, "control": prepared.new_control.as_dict(),
        }

    patch_issue_body(args.issue, prepared.new_body)
    after = fetch_issue(args.issue)
    readback = owner.verify_exact_readback(str(after.get("body") or ""), prepared)
    return {
        "ok": True,
        "code": "OWNER-V2-MUTATION0",
        "issue": args.issue,
        "action": args.action,
        "revision": readback.revision,
        "round": readback.round,
        "dispatch_id": readback.dispatch_id,
        "state": readback.state,
        "mode": readback.mode,
    }


def parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--action", required=True,
                   choices=["ready", "correction", "reclaim", "block", "completed"])
    p.add_argument("--dry-run", action="store_true")
    # First Ready publication only.
    p.add_argument("--work-goal-id")
    p.add_argument("--package-id")
    p.add_argument("--priority", default="P1")
    p.add_argument("--queue-order", type=int, default=100)
    p.add_argument("--route")
    p.add_argument("--executor-profile", default="local-senior-dev")
    p.add_argument("--owner-gate", default="approved")
    p.add_argument("--dependency-issue", type=int, action="append", default=[])
    p.add_argument("--dependency-pr", type=int, action="append", default=[])
    # Correction/completion/health actions.
    p.add_argument("--pr", type=int)
    p.add_argument("--reviewed-head")
    p.add_argument("--instruction-ref")
    p.add_argument("--reason", default="Owner task-health transition")
    return p


def validate_args(args: argparse.Namespace) -> None:
    if args.issue <= 0:
        raise OwnerAdapterError("issue must be positive")
    if args.action == "ready":
        required = {
            "work_goal_id": args.work_goal_id,
            "package_id": args.package_id,
            "route": args.route,
        }
        missing = [k for k, v in required.items() if not isinstance(v, str) or not v.strip()]
        if missing:
            raise OwnerAdapterError("ready missing: " + ", ".join(missing))
    if args.action == "correction":
        if not args.pr or not args.reviewed_head or not args.instruction_ref:
            raise OwnerAdapterError("correction requires --pr --reviewed-head --instruction-ref")
        if not _SHA_RE.fullmatch(args.reviewed_head.lower()):
            raise OwnerAdapterError("reviewed-head must be exact 40-hex")
    if args.action == "completed" and not args.pr:
        raise OwnerAdapterError("completed requires --pr")


def main(argv: Sequence[str] | None = None) -> int:
    args = parser().parse_args(argv)
    try:
        validate_args(args)
        result = apply(args)
    except (OwnerAdapterError, owner.OwnerTransitionError, native_v2.NativeV2Error) as exc:
        print(json.dumps({"ok": False, "code": "OWNER-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
