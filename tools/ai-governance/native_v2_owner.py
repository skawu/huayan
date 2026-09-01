#!/usr/bin/env python3
"""Owner-only production mutation adapter for Native-v2 Work Control.

Owner Ready is derived from explicit static Issue contract fields after Structural
Admission. CLI/local/chat values cannot invent package/queue/route identity.
Subsequent transitions mutate the same Work Control with an optimistic
fingerprint+revision+state+dispatch guard and exact readback.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
from typing import Any, Sequence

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
        ctl.state if ctl else None,
        ctl.dispatch_id if ctl else None,
    )


def _unique_line(body: str, key: str) -> str:
    values: list[str] = []
    for raw in body.splitlines():
        text = raw.strip().lstrip("-").strip()
        if text.startswith(key):
            value = text[len(key):].strip().strip("`")
            if value:
                values.append(value)
    if len(values) != 1:
        raise OwnerAdapterError(f"static task contract requires exactly one {key}")
    return values[0]


def _number(value: str, field: str) -> int:
    text = value.strip().lstrip("#")
    if not text.isdigit() or int(text) <= 0:
        raise OwnerAdapterError(f"{field} must be a positive integer")
    return int(text)


def _number_list(value: str, field: str) -> list[int]:
    text = value.strip()
    if text.lower() in {"none", "[]", "-"}:
        return []
    tokens = [t.strip().lstrip("#") for t in re.split(r"[,;]", text) if t.strip()]
    if not tokens or any(not t.isdigit() or int(t) <= 0 for t in tokens):
        raise OwnerAdapterError(f"{field} must be none/[] or comma-separated positive numbers")
    values = [int(t) for t in tokens]
    if len(values) != len(set(values)):
        raise OwnerAdapterError(f"{field} contains duplicates")
    return values


def parse_ready_static_contract(body: str) -> dict[str, Any]:
    """Parse post-cutover static task facts; missing/ambiguous facts BLOCK."""
    project = _unique_line(body, "Project:")
    project_number = _number(project.replace("Project #", "").replace("#", ""), "Project")
    if project_number != native_v2.PROJECT_NUMBER:
        raise OwnerAdapterError(
            f"static task contract Project must be canonical Project #{native_v2.PROJECT_NUMBER}")
    max_rounds = _number(_unique_line(body, "Max Rounds:"), "Max Rounds")
    if max_rounds > 5:
        raise OwnerAdapterError("Max Rounds must be <= 5")
    contract = {
        "work_goal_id": _unique_line(body, "Work Goal ID:"),
        "package_id": _unique_line(body, "Package ID:"),
        "priority": _unique_line(body, "Priority:"),
        "queue_order": _number(_unique_line(body, "Queue Order:"), "Queue Order"),
        "executor_profile": _unique_line(body, "Executor Profile:"),
        "route": _unique_line(body, "Route:"),
        "dependencies": {
            "issues": _number_list(_unique_line(body, "Dependency Issues:"), "Dependency Issues"),
            "prs": _number_list(_unique_line(body, "Dependency PRs:"), "Dependency PRs"),
        },
        "base_policy": _unique_line(body, "Base Policy:"),
        "owner_gate": _unique_line(body, "Owner Gate:"),
        "max_rounds": max_rounds,
        "planned_exit": _unique_line(body, "Planned Exit:"),
    }
    if set(contract["dependencies"]["issues"]) & set(contract["dependencies"]["prs"]):
        raise OwnerAdapterError("dependency number cannot be both Issue and PR")
    return contract


def require_live_pr_head(pr: int, reviewed_head: str) -> None:
    data = fetch_pr(pr)
    head = str(((data.get("head") or {}).get("sha") or "")).lower()
    base = str(((data.get("base") or {}).get("ref") or ""))
    expected = reviewed_head.lower()
    if (data.get("state") != "open" or not _SHA_RE.fullmatch(head)
            or head != expected or base != native_v2.DEFAULT_BRANCH):
        raise OwnerAdapterError(
            f"correction PR/head/base drift: pr={pr} state={data.get('state')} "
            f"head={head!r} base={base!r} expected_base={native_v2.DEFAULT_BRANCH!r}")


def require_merged_on_main(pr: int) -> str:
    data = fetch_pr(pr)
    merge_sha = str(data.get("merge_commit_sha") or "").lower()
    base = str(((data.get("base") or {}).get("ref") or ""))
    if (not data.get("merged_at") or not _SHA_RE.fullmatch(merge_sha)
            or base != native_v2.DEFAULT_BRANCH):
        raise OwnerAdapterError(
            f"PR #{pr} is not merged on configured base {native_v2.DEFAULT_BRANCH!r} "
            "with exact merge SHA")
    compare = _json([
        "gh", "api",
        f"repos/{FULL_REPO}/compare/{merge_sha}...{native_v2.DEFAULT_BRANCH}",
    ])
    status = compare.get("status") if isinstance(compare, dict) else None
    if status not in {"ahead", "identical"}:
        raise OwnerAdapterError(
            f"merged PR commit is not proven ancestor of configured base "
            f"{native_v2.DEFAULT_BRANCH!r}: status={status!r}")
    return merge_sha


def _require_upstream_admission_result(upstream_issue: int) -> None:
    """P0-A: ProjectAdmission must consume the upstream #2557 Result v2 before
    this Work Goal enters REVIEW. The upstream admission is considered consumed
    only when a ``project_admission: PASS`` envelope or a standard Result v2 in
    ``waiting-review``/``completed`` state exists on the upstream Issue.
    """
    comments = native_v2.fetch_comments(upstream_issue)
    for c in comments:
        body = str((c or {}).get("body") or "")
        if "project_admission: PASS" in body:
            return
        if "状态：waiting-review" in body or "状态：completed" in body:
            return
        if "status" in body and ("waiting-review" in body or '"completed"' in body):
            return
    raise OwnerAdapterError(
        f"upstream ProjectAdmission Result v2 not consumed on #{upstream_issue}; "
        f"admission REVIEW is blocked until #2557 result is published")


def _prepare(args: argparse.Namespace, body: str) -> owner.PreparedMutation:
    exp = expected_authority(body)
    if args.action == "ready":
        gate = native_v2.structural_admission(args.issue, body)
        if not gate.ok:
            raise OwnerAdapterError(f"Structural Admission BLOCK [{gate.code}]: {gate.reason}")
        # P0-A: the upstream ProjectAdmission (#2557) Result v2 must be consumed
        # before this Work Goal can transition into REVIEW.
        _require_upstream_admission_result(2557)
        contract = parse_ready_static_contract(body)
        return owner.prepare_ready(
            body, exp,
            issue=args.issue,
            work_goal_id=contract["work_goal_id"],
            package_id=contract["package_id"],
            priority=contract["priority"],
            queue_order=contract["queue_order"],
            route=contract["route"],
            executor_profile=contract["executor_profile"],
            dependencies=contract["dependencies"],
            max_rounds=contract["max_rounds"],
            planned_exit=contract["planned_exit"],
            base_policy=contract["base_policy"],
            owner_gate=contract["owner_gate"],
        )
    ctl = owner.current_control(body)
    if ctl is None:
        raise OwnerAdapterError(f"action={args.action} requires existing Work Control")
    if args.action == "correction":
        require_live_pr_head(args.pr, args.reviewed_head)
        return owner.prepare_correction(
            body, exp, pr=args.pr, reviewed_head=args.reviewed_head,
            instruction_ref=args.instruction_ref)
    if args.action == "block":
        return owner.prepare_health_stop(body, exp)
    if args.action == "completed":
        require_merged_on_main(args.pr)
        return owner.prepare_completed(body, exp)
    raise OwnerAdapterError(f"unsupported action {args.action!r}")


def apply(args: argparse.Namespace) -> dict[str, Any]:
    first = fetch_issue(args.issue)
    body = str(first.get("body") or "")
    prepared = _prepare(args, body)

    second = fetch_issue(args.issue)
    live_body = str(second.get("body") or "")
    owner.assert_expected_authority(
        live_body, expected_authority(body),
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
                   choices=["ready", "correction", "block", "completed"])
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--pr", type=int)
    p.add_argument("--reviewed-head")
    p.add_argument("--instruction-ref")
    return p


def validate_args(args: argparse.Namespace) -> None:
    if args.issue <= 0:
        raise OwnerAdapterError("issue must be positive")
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
