#!/usr/bin/env python3
"""Mechanical closure engine after implementation (RB-03).

Runs the frozen bounded pipeline: Q16 hygiene -> Q17 validation -> commit/push
-> exactly-one Draft PR -> canonical Result v2 (success AND writable failure
paths).  Every side effect is injected (git runner, push_fn, PR creator, Result
publisher) so the whole engine is deterministically testable and never hides a
failure as stdout-only: when GitHub is writable every terminal attempt ends as
a canonical Result; when GitHub is unwritable the report carries a transport
block and nothing is fabricated.
"""
from __future__ import annotations

import sys
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_result as nvr  # noqa: E402
import native_v2_workspace  # noqa: E402
import temp_workspace_guard  # noqa: E402
import validation_runner  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

REPO = "skawu/huayan"

#: Patchable alias so tests can inject the bounded commit step.
commit_and_push = native_v2_workspace.commit_and_push


class ExecutionError(RuntimeError):
    """Fail-closed engine configuration error (never a fabricated gate)."""


def run_execution_closure(*, control: wc.WorkControlV2, agent_id: str,
                          workspace: str | Path, files: list[str],
                          plan: dict[str, Any],
                          commit_message: str,
                          git_runner: Callable[..., tuple[int, str, str]] | None,
                          push_fn: Callable[[str, str], tuple[int, str]],
                          pr_creator: Callable[[str, str, str, str], int],
                          pr_lister: Callable[[int], list[dict]],
                          result_publisher: Callable[[int, dict], dict],
                          validation_runner_fn: Callable[
                              [dict, str], dict] | None = None,
                          base_branch: str = "main") -> dict[str, Any]:
    """Drive one implementation attempt to its canonical terminal Result."""
    ws = str(workspace)
    validation_runner_fn = validation_runner_fn or validation_runner.run_plan
    issue = control.issue

    def publish(status: str, code: str, reason: str,
                *, active_pr: int | None = None, head_sha: str | None = None,
                mandatory_evidence: Any = None,
                extra: dict[str, Any] | None = None,
                **evidence: Any) -> dict[str, Any]:
        payload = {"stage": code, "reason": reason}
        payload.update(extra or {})
        payload.update(evidence)
        result = nvr.build_result(
            issue=issue, work_goal_id=control.work_goal_id,
            package_id=control.package_id, dispatch_id=control.dispatch_id,
            status=status, round=control.round, agent_id=agent_id,
            evidence=payload, active_pr=active_pr, head_sha=head_sha,
            mandatory_evidence=mandatory_evidence,
            question_or_action=reason,
            recommended_next_action=("review" if status == nvr.STATUS_WAITING_REVIEW
                                     else "owner action per routing"))
        published = result_publisher(issue, result)
        return {"ok": True, "code": code, "reason": reason,
                "result": published.get("result", result),
                "idempotent": published.get("idempotent", False)}

    # 1. Q16 workspace hygiene
    try:
        temp_workspace_guard.assert_clean(ws)
    except RuntimeError as exc:
        report = publish(nvr.STATUS_BLOCKED, "Q16-HYGIENE-BLOCK", str(exc))
        report["blocked"] = True
        return report

    # 2. bounded commit + push (empty implementation fails mechanically)
    try:
        pushed = commit_and_push(ws, message=commit_message,
                                 branch=f"governance/{issue}-{control.work_goal_id}",
                                 files=files, runner=git_runner, push_fn=push_fn)
    except RuntimeError as exc:
        report = publish(nvr.STATUS_FAILED_MECHANICAL,
                         "IMPLEMENTATION-MECHANICAL-FAIL", str(exc))
        report["blocked"] = True
        return report
    head = pushed["head"]

    # 3. Q17 validation (focused plan injected by the packet contract)
    validation = validation_runner_fn(plan, ws)
    if not validation.get("ok"):
        failed = [c for c in validation.get("checks", []) if not c.get("ok")]
        reason = "; ".join(f"{c['id']} rc={c['rc']}" for c in failed[:5])
        report = publish(nvr.STATUS_BLOCKED, "VALIDATION-BLOCK",
                         f"focused validation failed: {reason}",
                         validation=validation.get("summary"),
                         head=head)
        report["blocked"] = True
        return report

    # 4. exactly-one Draft PR (duplicate => canonical technical block)
    prs = pr_lister(issue)
    same_head = [p for p in prs if str(p.get("head_sha") or "") == head]
    if len(prs) > 1 or same_head:
        reason = ("duplicate delivery PRs for one attempt"
                  if len(prs) > 1 else
                  f"PR for head {head[:12]} already exists")
        report = publish(nvr.STATUS_BLOCKED, "DUPLICATE-PR-BLOCK", reason,
                         head=head)
        report["blocked"] = True
        return report
    title = f"Native-v2 {control.work_goal_id} (#{issue})"
    body = (f"Delivery for #{issue} dispatch {control.dispatch_id} "
            f"round {control.round}; head {head}.")
    try:
        pr_number = pr_creator(branch=pushed["branch"], head=head,
                               title=title, body=body)
    except RuntimeError as exc:
        report = publish(nvr.STATUS_FAILED_MECHANICAL, "PR-CREATION-FAIL",
                         str(exc), head=head)
        report["blocked"] = True
        return report

    # 5. canonical waiting-review Result bound to exact PR/head
    # #2686: the mandatory focused-validation evidence is the EXECUTED plan
    # outcome (machine proof: command + assertion + exit_code), never prose.
    assertion = str(plan.get("assertion_id") or "focused-validation")
    focused_proof = wc.runtime_proof(
        assertion,
        command="; ".join(f"{c.get('id')} rc={c.get('rc')}"
                          for c in validation.get("checks", [])) or "focused-plan",
        exit_code=0 if validation.get("ok") else 1)
    report = publish(
        nvr.STATUS_WAITING_REVIEW, "WAITING-REVIEW-PUBLISHED",
        "implementation delivered; waiting for configured review/acceptance",
        active_pr=pr_number, head_sha=head,
        validation=validation.get("summary"), pr=pr_number,
        mandatory_evidence=[wc.EvidenceRequirement("focused-validation",
                                                   assertion_id=assertion)],
        extra={"focused-validation": focused_proof})
    report.update({"pr": pr_number, "head": head})
    return report


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--agent-id", required=True)
    p.add_argument("--workspace", required=True)
    p.add_argument("--plan", required=True)
    p.add_argument("--files", nargs="+", required=True)
    p.add_argument("--message", required=True)
    args = p.parse_args(argv)
    print(json.dumps({"ok": False,
                      "error": "CLI closure requires live injected transports; "
                               "use native_v2_continuation.run_continuation"},
                     ensure_ascii=False))
    return 2


if __name__ == "__main__":
    sys.exit(main())
