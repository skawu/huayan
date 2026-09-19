#!/usr/bin/env python3
"""Owner-side Ready Preparation / Publication Gate.

Ready is the sole ordinary Owner -> Developer dispatch event, therefore a Ready
package MUST already be admitted to the canonical GitHub Project and native WBS
hierarchy.  This command performs the Owner-owned sequence:

    defined/admission-pending
      -> Project/native-parent projection
      -> #2338 exact read-back
      -> publish Ready + ready-publication receipt

Developer execution must never use this command to repair admission after it has
received a Ready event.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import uuid
from dataclasses import replace
from pathlib import Path
from typing import Any, Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance import repository_profile  # noqa: E402
from agent_governance.ready_admission import (  # noqa: E402
    ReadyAdmissionError,
    collect_project_admission,
    evaluate_ready_admission,
    parse_expected_from_issue,
)

EXEC_MARKER = "<!-- huayan-execution:v1 -->"
READY_MARKER = "<!-- ready-publication:v1 -->"
# `_READY_RE` 原已被 profile 驱动重构删除定义、但 165-166 行仍在引用 ⇒ NameError。
# 这里按 READY_MARKER 重建（等价原语义：匹配整个 ready-publication 代码块）。
_READY_RE = re.compile(
    re.escape(READY_MARKER) + r"\s*```(?:json)?\s*.*?\s*```",
    re.DOTALL,
)

class PrepareReadyError(Exception):
    """Fail-closed Owner Ready preparation error."""


def _gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(
        list(cmd), capture_output=True, text=True, encoding="utf-8",
        errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def _run(cmd: Sequence[str], context: str) -> str:
    rc, out, err = _gh(cmd)
    if rc != 0:
        raise PrepareReadyError(
            f"{context} failed: {(err or out or 'gh failed').strip()}")
    return out


def _read_issue(repo: str, issue: int) -> dict[str, Any]:
    raw = _run(["gh", "api", f"repos/{repo}/issues/{issue}"], "Issue read")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"Issue payload invalid JSON: {exc}") from exc
    if not isinstance(payload, dict):
        raise PrepareReadyError("Issue payload unreadable")
    return payload


def _issue_url(repo: str, issue: int) -> str:
    return f"https://github.com/{repo}/issues/{issue}"


def _ensure_project_item(project: int, owner: str, url: str,
                         existing_count: int, context: str) -> None:
    if existing_count > 1:
        raise PrepareReadyError(f"{context}: duplicate Project items")
    if existing_count == 1:
        return
    _run([
        "gh", "project", "item-add", str(project),
        "--owner", owner, "--url", url, "--format", "json",
    ], f"{context} Project admission")


def _set_project_field(project: int, owner: str, url: str,
                       field: str, value: str) -> None:
    _run([
        "gh", "project", "item-edit", str(project),
        "--owner", owner, "--url", url,
        "--field", field, "--value", value,
        "--format", "json",
    ], f"set Project field {field}")


def _ensure_native_parent(repo: str, child: int, parent: int,
                          live_parent: int | None) -> None:
    if live_parent == parent:
        return
    if live_parent is not None:
        raise PrepareReadyError(
            f"native parent conflict: live={live_parent} expected={parent}")
    _run([
        "gh", "issue", "edit", str(parent), "-R", repo,
        "--add-sub-issue", str(child),
    ], "native parent projection")


def _publish_ready_body(body: str, issue: int, expected,
                        project_number: int, ready_epoch: str) -> str:
    carrier_keys = repository_profile.execution_carrier_keys()
    carrier_key = carrier_keys[0]
    marker = repository_profile.execution_carrier_marker()
    execution_re = re.compile(
        r"(" + re.escape(marker)
        + r"\s*```(?:json)?\s*)(\{.*?\})(\s*```)",
        re.DOTALL,
    )
    matches = list(execution_re.finditer(body))
    if len(matches) != 1:
        raise PrepareReadyError(
            f"expected exactly one {carrier_key} carrier, found {len(matches)}")
    match = matches[0]
    try:
        wrapper = json.loads(match.group(2))
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"{carrier_key} JSON invalid: {exc}") from exc
    execution = wrapper.get(carrier_key)
    if not isinstance(execution, dict):
        raise PrepareReadyError(f"{carrier_key} object missing")
    if execution.get("state") not in ("defined", "admission-pending"):
        raise PrepareReadyError(
            "Ready publication requires defined/admission-pending, got "
            f"{execution.get('state')!r}")
    work_goal = execution.get("work_goal_id")
    if not work_goal:
        raise PrepareReadyError("work_goal_id missing")

    execution["state"] = "ready"
    new_exec = (
        match.group(1)
        + json.dumps(wrapper, ensure_ascii=False, indent=2)
        + match.group(3)
    )
    updated = body[:match.start()] + new_exec + body[match.end():]

    receipt = {
        "schema_version": 1,
        "kind": "ready-publication",
        "issue": issue,
        "work_goal_id": work_goal,
        "project_number": project_number,
        "work_type": expected.work_type,
        "product_stage": expected.product_stage,
        "product_version": expected.product_version,
        "parent_wbs_number": expected.parent_wbs_number,
        "ready_epoch": ready_epoch,
    }
    receipt_block = (
        READY_MARKER + "\n```json\n"
        + json.dumps(receipt, ensure_ascii=False, indent=2)
        + "\n```"
    )
    if _READY_RE.search(updated):
        return _READY_RE.sub(receipt_block, updated, count=1)
    pos = updated.find(marker)
    if pos < 0:
        raise PrepareReadyError(f"{carrier_key} marker disappeared")
    return updated[:pos] + receipt_block + "\n\n" + updated[pos:]


def _publish_issue_body(repo: str, issue: int, body: str) -> dict[str, Any]:
    raw = _run([
        "gh", "api", f"repos/{repo}/issues/{issue}",
        "-X", "PATCH", "-f", f"body={body}",
    ], "Ready publication write")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(
            f"Ready publication response invalid JSON: {exc}") from exc
    if not isinstance(payload, dict):
        raise PrepareReadyError("Ready publication response unreadable")
    return payload


def prepare_ready(repo: str, issue: int, project_number: int,
                  project_owner: str) -> dict[str, Any]:
    issue_data = _read_issue(repo, issue)
    try:
        expected = parse_expected_from_issue(issue_data)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc

    if expected.owner_gate.strip().lower() != "approved":
        raise PrepareReadyError(
            f"Owner Gate must be approved, got {expected.owner_gate!r}")
    if expected.package_state not in ("defined", "admission-pending"):
        raise PrepareReadyError(
            "package must be defined/admission-pending before Ready publication, "
            f"got {expected.package_state!r}")

    # Read current admission facts first.  GATE162/GATE166 are expected during
    # preparation; duplicate/transport ambiguity remains fail-closed.
    try:
        before = collect_project_admission(
            issue, project_number,
            parent_issue=expected.parent_wbs_number,
            repo=repo, gh_cmd=_gh)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc
    if before.item_count > 1 or before.parent_item_count > 1:
        raise PrepareReadyError("duplicate Project item detected before projection")

    child_url = _issue_url(repo, issue)
    parent_url = _issue_url(repo, expected.parent_wbs_number)
    _ensure_project_item(
        project_number, project_owner, parent_url,
        before.parent_item_count, f"Parent WBS #{expected.parent_wbs_number}")
    _ensure_project_item(
        project_number, project_owner, child_url,
        before.item_count, f"Issue #{issue}")

    _set_project_field(
        project_number, project_owner, child_url,
        "WorkType", expected.work_type)
    _set_project_field(
        project_number, project_owner, child_url,
        "ProductStage", expected.product_stage)
    _set_project_field(
        project_number, project_owner, child_url,
        "产品版本", expected.product_version)
    _ensure_native_parent(
        repo, issue, expected.parent_wbs_number, before.github_parent_number)

    # #2338 remains the canonical admission verifier.  We compare against the
    # target Ready state but do not publish Ready until this exact read-back PASS.
    try:
        after = collect_project_admission(
            issue, project_number,
            parent_issue=expected.parent_wbs_number,
            repo=repo, gh_cmd=_gh)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc
    admission = evaluate_ready_admission(
        after, replace(expected, package_state="ready"))
    if not admission.get("ok"):
        raise PrepareReadyError(
            f"projection read-back failed [{admission.get('code')}]: "
            f"{admission.get('reason')}")

    ready_epoch = uuid.uuid4().hex
    new_body = _publish_ready_body(
        str(issue_data.get("body") or ""), issue, expected,
        project_number, ready_epoch)
    _publish_issue_body(repo, issue, new_body)

    # Exact post-publication read-back.  Ready is not considered emitted until
    # both the Owner state and publication receipt are visible from GitHub.
    readback = _read_issue(repo, issue)
    body = str(readback.get("body") or "")
    if READY_MARKER not in body or ready_epoch not in body:
        raise PrepareReadyError("Ready publication receipt read-back mismatch")
    if '"state": "ready"' not in body:
        raise PrepareReadyError("Ready state read-back mismatch")

    return {
        "ok": True,
        "code": "READY0",
        "issue": issue,
        "project_number": project_number,
        "ready_epoch": ready_epoch,
        "admission": admission,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="prepare_ready",
        description="Owner Ready Preparation / Publication Gate")
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--project-number", type=int, default=2)
    parser.add_argument("--project-owner", default="skawu")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    try:
        result = prepare_ready(
            args.repo, args.issue, args.project_number, args.project_owner)
    except PrepareReadyError as exc:
        result = {
            "ok": False,
            "code": "READY-PREP-BLOCK",
            "issue": args.issue,
            "reason": str(exc),
        }
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [READY-PREP] {exc}")
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
          else f"PASS [READY0] Issue #{args.issue} is executable Ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
