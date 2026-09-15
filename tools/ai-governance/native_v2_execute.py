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
import native_v2_roles as nvr_roles  # noqa: E402
import native_v2_workspace  # noqa: E402
import temp_workspace_guard  # noqa: E402
import validation_runner  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# #2687 R2: identity comes from the single governance profile, not a literal.
REPO = repository_profile.repository()

#: Patchable alias so tests can inject the bounded commit step.
commit_and_push = native_v2_workspace.commit_and_push


class ExecutionError(RuntimeError):
    """Fail-closed engine configuration error (never a fabricated gate)."""


def _publish_with_revision(result_publisher, issue: int, result: dict,
                           control: wc.WorkControlV2) -> dict:
    """Call the publisher, binding the exact prepared revision (#2687 R2-2).

    The canonical publisher requires the revision a Result was prepared against
    so a same-dispatch revision drift cannot slip through.  Test doubles with the
    legacy ``(issue, result)`` signature keep working, but a publisher that
    accepts the binding is always given it.
    """
    try:
        return result_publisher(issue, result,
                                expected_revision=int(control.revision))
    except TypeError as exc:
        if "expected_revision" not in str(exc):
            raise
        return result_publisher(issue, result)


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
                          authority_facts: dict[str, dict] | None = None,
                          ownership: dict[str, Any] | None = None,
                          base_branch: str = "main") -> dict[str, Any]:
    """Drive one implementation attempt to its canonical terminal Result."""
    ws = str(workspace)
    validation_runner_fn = validation_runner_fn or validation_runner.run_plan
    issue = control.issue

    def publish(status: str, code: str, reason: str,
                *, active_pr: int | None = None, head_sha: str | None = None,
                required_evidence: Any = None, authorized_na: Any = None,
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
            required_evidence=required_evidence, authorized_na=authorized_na,
            question_or_action=reason,
            recommended_next_action=("review" if status == nvr.STATUS_WAITING_REVIEW
                                     else "owner action per routing"))
        # #2687 R2-2: publication must carry the revision this Result was
        # prepared against.  The closure holds the exact control it executed, so
        # it binds that revision rather than letting the publisher infer one.
        published = _publish_with_revision(
            result_publisher, issue, result, control)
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

    # 5. canonical waiting-review Result bound to exact PR/head.
    # #2686 / #2674 R1-R3: the requirement manifest is a CANONICAL TASK FACT
    # (Work Control contract, Owner/authority side) — never a caller/plan
    # parameter — and each required id is evidenced by the ACTUALLY EXECUTED
    # validation check (real argv + check identity + exit code).  A publication
    # can neither define/widen/downgrade a requirement nor reconstruct
    # provenance; unsatisfied requirements reject waiting-review.
    requirements = wc.required_evidence_projection(control)
    authorized_na = nvr_roles.resolve_na_authority(
        requirements, authority_facts, ownership=ownership, issue=issue)
    executed = {str(c.get("id")): c for c in validation.get("checks", ())}
    executed_evidence: dict[str, Any] = {}
    for req in requirements:
        check = executed.get(str(req.get("assertion_id") or "")) \
            or executed.get(str(req.get("evidence_id")))
        if check is not None:
            executed_evidence[req["evidence_id"]] = {
                "kind": wc.RUNTIME_PROOF, "evidence_id": req["evidence_id"],
                "assertion": str(check.get("id") or ""),
                "command": " ".join(str(a) for a in (check.get("command") or ())),
                "exit_code": int(check.get("rc") or 0)}
    verdict = wc.evaluate_required_evidence(requirements, executed_evidence,
                                            authorized_na=authorized_na)
    if not verdict["ok"]:
        report = publish(
            nvr.STATUS_BLOCKED, "B-MANDATORY-EVIDENCE-INCOMPLETE",
            f"{verdict['verdict']}: {verdict['reason']}",
            validation=validation.get("summary"), head=head, pr=pr_number,
            required_evidence=verdict, extra=executed_evidence)
        report["blocked"] = True
        report.update({"pr": pr_number, "head": head})
        return report
    report = publish(
        nvr.STATUS_WAITING_REVIEW, "WAITING-REVIEW-PUBLISHED",
        "implementation delivered; waiting for configured review/acceptance",
        active_pr=pr_number, head_sha=head,
        validation=validation.get("summary"), pr=pr_number,
        required_evidence=requirements, authorized_na=authorized_na,
        extra=executed_evidence)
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
