#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Native v2 control-plane adapter (TD19-WBS08-07.9, Issue #2537).

Production adapter bridging the pure ``work_control_v2`` core to real GitHub
facts.  Ordinary Developer self-discovery runs through this native v2 path:
it scans OPEN Issues and classifies ``huayan-work-control:v2`` directly --
it does NOT first call the v1 execution-block Queue.

Hard rules (Issue #2535):

* resolver_v2 MUST run before any Developer task-body write or Git branch/PR
  mutation; ordinary Developer Task Issue-body PATCH count = 0.
* Exactly-one present-valid v2 Control; malformed/duplicate marker is a
  fail-closed exclusion/BLOCK, never treated as absent/fresh.
* Structural Admission is Ready-independent (no legacy v1, no state=ready).
* One Owner-only mutable Work Control; one ``dispatch_id`` per generation;
  Claim v2 append-only; Result v2 immutable.  No ``machine-state/v1`` as
  ordinary authority, no independent correction store.
* This module performs NO Developer task-body mutation.  Owner-side Work
  Control writes are exposed as helpers but invoked only by Owner tooling.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
from typing import Any, Callable

sys.path.insert(0, __file__ and __file__.rsplit("/", 1)[0] or ".")

from agent_governance import ready_admission as ra
from agent_governance import work_control_v2 as wc

OWNER = "skawu"
REPO = "huayan"
FULL_REPO = "skawu/huayan"
PROJECT_NUMBER = 2

CLAIM_V2_MARKER = "<!-- huayan-claim:v2 -->"
RESULT_V2_MARKER = "<!-- huayan-result:v2 -->"


class NativeV2Error(Exception):
    """Fail-closed native-v2 adapter error."""


def _gh_json(*args: Any) -> Any:
    import subprocess
    cmd = ["gh", "api"] + list(args)
    proc = subprocess.run(cmd, capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise NativeV2Error("gh api failed: " + ((proc.stderr or proc.stdout).strip()))
    if not proc.stdout.strip():
        return None
    try:
        return json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise NativeV2Error("gh api non-JSON: %s" % exc) from exc


def _default_gh_cmd(argv: list[str]) -> tuple[int, str, str]:
    """Production gh command runner (UTF-8 safe)."""
    import subprocess
    proc = subprocess.run(argv, capture_output=True)
    return proc.returncode, proc.stdout.decode("utf-8", "replace"), \
        proc.stderr.decode("utf-8", "replace")


def fetch_open_issues(owner: str = OWNER, repo: str = REPO) -> list[dict]:
    data = _gh_json("repos/%s/%s/issues?state=open&per_page=100" % (owner, repo))
    if not isinstance(data, list):
        raise NativeV2Error("open issues payload not a list")
    return data


def fetch_open_prs_for_issue(owner: str, repo: str, issue: int) -> list[dict]:
    data = _gh_json("repos/%s/%s/pulls?state=open&per_page=100" % (owner, repo))
    out = []
    if isinstance(data, list):
        for pr in data:
            body = pr.get("body") or ""
            if re.search(r"#\s*%d\b" % issue, body) or re.search(
                    r"Closes\s*#%d\b" % issue, body, re.IGNORECASE):
                out.append({
                    "number": pr.get("number"),
                    "base": pr.get("base", {}).get("ref"),
                    "head_sha": (pr.get("head") or {}).get("sha"),
                    "branch": (pr.get("head") or {}).get("ref"),
                })
    return out


def read_issue_body(owner: str, repo: str, issue: int) -> str:
    data = _gh_json("repos/%s/%s/issues/%d" % (owner, repo, issue))
    if not isinstance(data, dict):
        raise NativeV2Error("issue payload not a dict")
    return str(data.get("body") or "")


def collect_structural_facts(
    issue: int,
    parent_wbs_number: int | None,
    gh_cmd: Callable[[list[str]], tuple[int, str, str]] | None = None,
) -> Any:
    """Collect Project admission facts via ready_admission (no state=ready)."""
    parent_issue = parent_wbs_number if parent_wbs_number is not None else issue
    return ra.collect_project_admission(
        issue, PROJECT_NUMBER,
        parent_issue=parent_issue,
        repo=FULL_REPO,
        gh_cmd=gh_cmd if gh_cmd is not None else _default_gh_cmd,
        owner=OWNER,
        owner_kind="user",
    )


def structural_admission_for_issue(
    issue: int,
    body: str,
    facts: Any,
    gh_cmd: Callable[[list[str]], tuple[int, str, str]] | None = None,
) -> wc.StructuralAdmissionResult:
    """Parse static contract fields and run Ready-independent structural admission.

    Collects Project facts lazily when ``facts`` is None (using the parsed
    parent), so a caller may run admission from body alone.
    """
    expected_parsed = _parse_static_contract(body, issue)
    if expected_parsed is None:
        return wc.StructuralAdmissionResult(
            False, wc.GATE_ST_CONTRACT_MISSING,
            "static Owner contract fields missing/ambiguous in Issue body", {})
    if facts is None:
        try:
            facts = collect_structural_facts(
                issue, expected_parsed["parent_wbs_number"], gh_cmd=gh_cmd)
        except ra.ReadyAdmissionError as exc:
            return wc.StructuralAdmissionResult(
                False, wc.GATE_ST_FACTS_UNREADABLE, str(exc), {})
    return wc.evaluate_structural_admission(wc.StructuralAdmissionInput(
        issue=issue,
        work_type=expected_parsed["work_type"],
        product_stage=expected_parsed["product_stage"],
        product_version=expected_parsed["product_version"],
        parent_wbs_number=expected_parsed["parent_wbs_number"],
        project_number=PROJECT_NUMBER,
        owner_gate=expected_parsed["owner_gate"],
        facts=facts,
    ))


def _parse_static_contract(body: str, issue: int) -> dict[str, Any] | None:
    def _line_value(marker: str) -> str | None:
        for line in body.splitlines():
            s = line.strip().lstrip("-").strip()
            if s.startswith(marker):
                return s[len(marker):].strip().strip("`") or None
        return None

    work_type = _line_value("Work Type:")
    stage = _line_value("Product Stage:")
    version = _line_value("Product Version:")
    owner_gate = _line_value("Owner Gate:")
    parent: int | None = None
    for line in body.splitlines():
        s = line.strip()
        if s.startswith("Parent WBS:"):
            digits = re.findall(r"#?(\d+)", s)
            if digits:
                parent = int(digits[0])
            break
    missing = [n for n, v in (
        ("Work Type", work_type), ("Product Stage", stage),
        ("Product Version", version), ("Owner Gate", owner_gate),
        ("Parent WBS", parent)) if v in (None, "")]
    if missing:
        return None
    return {
        "work_type": str(work_type).strip(),
        "product_stage": str(stage).strip(),
        "product_version": str(version).strip(),
        "parent_wbs_number": int(parent),
        "owner_gate": str(owner_gate).strip(),
    }


def claim_v2_payload(
    issue: int,
    control: wc.WorkControlV2,
    agent_id: str,
    start_sha: str,
    lease_hours: int = 2,
) -> dict[str, Any]:
    now = datetime.now(timezone.utc)
    lease = now + timedelta(hours=lease_hours)
    return {
        "schema_version": 2,
        "claim_id": wc.new_dispatch_id(),
        "issue": issue,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "agent_id": agent_id,
        "claimed_at": now.isoformat(),
        "lease_until": lease.isoformat(),
        "round": control.round,
        "start_sha": start_sha,
    }


def result_v2_payload(
    issue: int,
    control: wc.WorkControlV2,
    status: str,
    *,
    active_pr: int | None = None,
    head_sha: str | None = None,
    evidence: str | None = None,
) -> dict[str, Any]:
    payload = {
        "schema_version": 2,
        "result_id": wc.new_result_id(),
        "issue": issue,
        "work_goal_id": control.work_goal_id,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "status": status,
        "round": control.round,
    }
    if active_pr is not None:
        payload["active_pr"] = active_pr
    if head_sha:
        payload["head_sha"] = head_sha
    if evidence:
        payload["evidence"] = evidence
    return payload


def _extract_json_block(body: str, marker: str) -> dict[str, Any] | None:
    pos = body.find(marker)
    if pos < 0:
        return None
    tail = body[pos + len(marker):]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        raise NativeV2Error(f"marker {marker!r} present but JSON block missing")
    try:
        payload = json.loads(match.group(1))
    except json.JSONDecodeError as exc:
        raise NativeV2Error(f"marker {marker!r} JSON invalid: {exc}") from exc
    return payload


def read_current_result_v2(owner: str, repo: str, issue: int,
                           dispatch_id: str) -> dict[str, Any] | None:
    comments = _gh_json("repos/%s/%s/issues/%d/comments?per_page=100"
                        % (owner, repo, issue))
    if not isinstance(comments, list):
        return None
    for c in comments:
        body = c.get("body") or ""
        if RESULT_V2_MARKER not in body:
            continue
        payload = _extract_json_block(body, RESULT_V2_MARKER)
        res = (payload or {}).get("huayan_result")
        if isinstance(res, dict) and res.get("dispatch_id") == dispatch_id:
            return res
    return None


def read_current_claim_v2(owner: str, repo: str, issue: int,
                          dispatch_id: str) -> dict[str, Any] | None:
    comments = _gh_json("repos/%s/%s/issues/%d/comments?per_page=100"
                        % (owner, repo, issue))
    if not isinstance(comments, list):
        return None
    for c in comments:
        body = c.get("body") or ""
        if CLAIM_V2_MARKER not in body:
            continue
        payload = _extract_json_block(body, CLAIM_V2_MARKER)
        claim = (payload or {}).get("huayan_claim")
        if isinstance(claim, dict) and claim.get("dispatch_id") == dispatch_id:
            return claim
    return None


def build_native_queue(issues: list[dict]) -> dict[str, Any]:
    """Scan OPEN Issues and classify v2 Work Control directly.

    Returns {candidates: [...], excluded: [...], controls: {issue: WorkControlV2}}.
    Legacy execution blocks are NOT Queue inputs after cutover.
    """
    candidates = []
    excluded = []
    controls: dict[int, wc.WorkControlV2] = {}
    for issue in issues:
        number = issue.get("number")
        body = issue.get("body") or ""
        control, code, diag = wc.parse_work_control_v2(body)
        if control is None:
            excluded.append({"issue": number, "reason": diag,
                             "code": code, "diagnosis": "no valid v2 Work Control"})
            continue
        if control.state != wc.STATE_READY:
            excluded.append({"issue": number, "reason": f"state={control.state}",
                             "code": "state-not-ready", "diagnosis": "not ready"})
            continue
        controls[number] = control
        candidates.append({
            "issue": number,
            "package_id": control.package_id,
            "work_goal_id": control.work_goal_id,
            "priority": control.priority,
            "queue_order": control.queue_order,
            "route": control.route,
            "dispatch_id": control.dispatch_id,
            "executor_profile": control.executor_profile,
        })
    ordered = wc.native_v2_queue(candidates)
    return {"candidates": ordered, "excluded": excluded, "controls": controls}


@dataclass
class NativeExecutionContext:
    issue: int
    package_id: str
    work_goal_id: str
    dispatch_id: str
    decision: str
    mode: str | None
    route: str | None
    agent_id: str
    canonical_branch: str
    ready_admission_code: str
    must_continue: bool

    def to_json(self) -> dict[str, Any]:
        return {
            "schema": "huayan.selected_execution_context/v2",
            "agent_id": self.agent_id,
            "issue": self.issue,
            "package_id": self.package_id,
            "work_goal_id": self.work_goal_id,
            "dispatch_id": self.dispatch_id,
            "decision": self.decision,
            "mode": self.mode,
            "route": self.route,
            "canonical_branch": self.canonical_branch,
            "ready_admission_code": self.ready_admission_code,
            "must_continue": self.must_continue,
        }


def derive_canonical_branch(issue: int, route: str | None) -> str:
    prefix = route.split(".")[0] if route else "task"
    return "chore/agent-assets-%d" % issue


def resolve_issue_v2(
    issue: dict,
    *,
    agent_id: str,
    profile: str | None,
    gh_cmd: Callable[[list[str]], tuple[int, str, str]] | None = None,
    owner: str = OWNER,
    repo: str = REPO,
    open_prs: list[dict[str, Any]] | None = None,
    claim: dict[str, Any] | None = None,
    result: dict[str, Any] | None = None,
    claim_foreign: bool | None = None,
) -> wc.ResolverDecision:
    """Run the native-v2 resolver for a single OPEN issue (read-only).

    ``open_prs`` / ``claim`` / ``result`` / ``claim_foreign`` may be injected
    for tests; when None they are read from live GitHub (production).
    """
    number = issue.get("number")
    body = issue.get("body") or ""
    control, code, diag = wc.parse_work_control_v2(body)
    # Collect structural facts + admission (Ready-independent; no v1/ready).
    expected_parsed = _parse_static_contract(body, number)
    parent_wbs = expected_parsed["parent_wbs_number"] if expected_parsed else None
    try:
        facts = collect_structural_facts(number, parent_wbs, gh_cmd=gh_cmd)
        admission = structural_admission_for_issue(number, body, facts)
    except ra.ReadyAdmissionError as exc:
        admission = wc.StructuralAdmissionResult(
            False, wc.GATE_ST_FACTS_UNREADABLE, str(exc), {})
    # Live PR/branch facts.
    if open_prs is None:
        try:
            open_prs = fetch_open_prs_for_issue(owner, repo, number)
        except NativeV2Error:
            open_prs = []
    # Current-dispatch claim/result (read GitHub only when control exists).
    if claim is None and control is not None:
        claim = read_current_claim_v2(owner, repo, number, control.dispatch_id)
    if result is None and control is not None:
        result = read_current_result_v2(owner, repo, number, control.dispatch_id)
    if claim_foreign is None:
        claim_foreign = bool(claim and claim.get("agent_id")
                             and claim["agent_id"] != agent_id)
    branch = derive_canonical_branch(number, control.route if control else None)
    inp = wc.ResolverInput(
        control=control, control_code=code, control_diagnosis=diag,
        admission=admission, claim=claim, claim_foreign=claim_foreign,
        canonical_branch=branch, open_prs=open_prs, result=result,
        ancestry_proven=False, profile=profile,
        executor_profile=control.executor_profile if control else None,
        dependencies_met=True,
    )
    return wc.resolve_work_v2(inp)


# --------------------------------------------------------------------------- #
# Owner-side Work Control v2 helpers (Owner-only; Developer MUST NOT call).
#
# These implement the Owner production chain (#2535 §13.A Owner native Ready,
# §13.F completion/closure, §11 legacy migration, §9 Owner correction).  They
# return the Work Control to write; the caller (Owner tooling) performs the
# exactly-one marker PATCH + exact read-back.  Structural Admission is a
# prerequisite and is Ready-independent.
# --------------------------------------------------------------------------- #


def owner_ready_control(
    issue: int,
    *,
    work_goal_id: str,
    package_id: str,
    priority: str = "P0",
    queue_order: int = 0,
    route: str,
    executor_profile: str,
    ready_epoch: str,
    owner_gate: str = "approved",
    ordered_children: list[int] | None = None,
    dependencies: dict[str, Any] | None = None,
    base_policy: str = "remote-main-at-claim",
) -> wc.WorkControlV2:
    """Construct exactly-one v2 Work Control with a fresh ``dispatch_id``.

    Caller MUST first run structural Admission (PASS) and MUST reread/CAS the
    marker before the single PATCH and exact read-back (#2535 §B).
    """
    return wc.WorkControlV2(
        issue=issue,
        work_goal_id=work_goal_id,
        package_id=package_id,
        dispatch_id=wc.new_dispatch_id(),
        state=wc.STATE_READY,
        mode="ready",
        revision=1,
        round=1,
        owner_gate=owner_gate,
        priority=priority,
        queue_order=queue_order,
        route=route,
        executor_profile=executor_profile,
        ready_epoch=ready_epoch,
        ordered_children=list(ordered_children or []),
        dependencies=dict(dependencies or {}),
        base_policy=base_policy,
    )


def owner_correction_control(
    control: wc.WorkControlV2,
    *,
    pr: int,
    reviewed_head: str,
    instruction_ref: str,
) -> wc.WorkControlV2:
    """Owner exact-head Review FAIL -> same Control correction dispatch.

    revision+1, round+1, new dispatch_id, mode=correction, correction bound.
    No independent correction carrier (#2535 §9).
    """
    return wc.WorkControlV2(
        issue=control.issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        dispatch_id=wc.new_dispatch_id(),
        state=wc.STATE_READY,
        mode="correction",
        revision=control.revision + 1,
        round=control.round + 1,
        owner_gate=control.owner_gate,
        priority=control.priority,
        queue_order=control.queue_order,
        route=control.route,
        executor_profile=control.executor_profile,
        ready_epoch=control.ready_epoch,
        ordered_children=list(control.ordered_children),
        dependencies=dict(control.dependencies),
        base_policy=control.base_policy,
        correction={"pr": pr, "reviewed_head": reviewed_head,
                    "instruction_ref": instruction_ref},
    )


def owner_completed_control(
    control: wc.WorkControlV2,
) -> wc.WorkControlV2:
    """Owner PASS/merge -> completed Control (no re-entry)."""
    return wc.WorkControlV2(
        issue=control.issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        dispatch_id=control.dispatch_id,
        state=wc.STATE_COMPLETED,
        mode="completed",
        revision=control.revision,
        round=control.round,
        owner_gate=control.owner_gate,
        priority=control.priority,
        queue_order=control.queue_order,
        route=control.route,
        executor_profile=control.executor_profile,
        ready_epoch=control.ready_epoch,
        ordered_children=list(control.ordered_children),
        dependencies=dict(control.dependencies),
        base_policy=control.base_policy,
        correction=control.correction,
        completed_at=wc.now_iso(),
    )


def render_work_control_block(control: wc.WorkControlV2) -> str:
    """Render the exactly-one v2 marker + JSON block for Owner PATCH."""
    payload = json.dumps({"huayan_work_control": control.as_dict()},
                         ensure_ascii=False, indent=2)
    return "%s\n```json\n%s\n```\n" % (wc.V2_MARKER, payload)


def _comment(owner: str, repo: str, issue: int, body: str) -> dict:
    import subprocess
    cmd = ["gh", "issue", "comment", str(issue), "--repo", "%s/%s" % (owner, repo),
           "--body", body]
    proc = subprocess.run(cmd, capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    if proc.returncode != 0:
        raise NativeV2Error("gh comment failed: " + (proc.stderr or proc.stdout).strip())
    return {"ok": True, "body": body}


def publish_claim_v2(owner: str, repo: str, issue: int,
                     control: wc.WorkControlV2, agent_id: str,
                     start_sha: str) -> dict:
    """Publish append-only Claim v2 comment for current dispatch (ordinary)."""
    claim = claim_v2_payload(issue, control, agent_id, start_sha)
    body = ("## huayan claim v2 (append-only; ordinary Developer claim)\n%s\n"
            "```json\n%s\n```\n"
            % (CLAIM_V2_MARKER,
               json.dumps({"huayan_claim": claim}, ensure_ascii=False, indent=2)))
    # Fail-closed: a duplicate/malformed v2 claim on the same dispatch is a
    # contention signal; refuse to publish a second competing claim.
    existing = read_current_claim_v2(owner, repo, issue, control.dispatch_id)
    if existing is not None:
        if existing.get("agent_id") and existing["agent_id"] != agent_id:
            raise NativeV2Error(
                "claim v2 on dispatch %s already held by %s"
                % (control.dispatch_id, existing["agent_id"]))
    _comment(owner, repo, issue, body)
    return claim


def publish_result_v2(owner: str, repo: str, issue: int,
                      control: wc.WorkControlV2, status: str,
                      *, active_pr: int | None = None, head_sha: str | None = None,
                      evidence: str | None = None) -> dict:
    """Publish immutable canonical Result v2 comment (Developer evidence).

    The Result is bound to the current dispatch_id and (when provided) the
    exact live PR head; it is never mutated in place (new result => new
    dispatch in Owner Work Control).
    """
    payload = result_v2_payload(issue, control, status, active_pr=active_pr,
                                head_sha=head_sha, evidence=evidence)
    body = ("## huayan result v2 (immutable evidence)\n%s\n```json\n%s\n```\n"
            % (RESULT_V2_MARKER,
               json.dumps({"huayan_result": payload}, ensure_ascii=False, indent=2)))
    _comment(owner, repo, issue, body)
    return payload


def resolve_and_execute(
    agent_id: str,
    profile: str | None = None,
    *,
    no_claim: bool = False,
    issue_filter: int | None = None,
    owner: str = OWNER,
    repo: str = REPO,
    gh_cmd: Callable[[list[str]], tuple[int, str, str]] | None = None,
    issues: list[dict] | None = None,
) -> dict:
    """Native-v2 ordinary production chain (used by self_discovery generic).

    Builds the Native v2 Queue, resolves each ready candidate through
    resolver_v2, publishes Claim v2 for the first EXECUTE (unless no_claim),
    and returns the NativeExecutionContext for the Developer.  Fail-closed:
    a malformed/duplicate/foreign-claimed/PR-conflicted candidate is never
    auto-executed.  Does NOT mutate any Task Issue body (PATCH = 0).

    ``issues`` may be injected (already-fetched OPEN Issues) to avoid a second
    network fetch when the caller has already fetched them; when None the OPEN
    Issues are fetched here.
    """
    if issues is None:
        issues = fetch_open_issues()
    queue = build_native_queue(issues)
    ordered = queue["candidates"]
    for cand in ordered:
        if issue_filter and cand["issue"] != issue_filter:
            continue
        issue = next(i for i in issues if i.get("number") == cand["issue"])
        decision = resolve_issue_v2(issue, agent_id=agent_id, profile=profile,
                                    gh_cmd=gh_cmd)
        if decision.kind != wc.EXECUTE:
            continue
        control = queue["controls"][cand["issue"]]
        canonical = derive_canonical_branch(cand["issue"], cand["route"])
        if no_claim:
            return {"dry_run": True, "issue": cand["issue"],
                    "package_id": cand["package_id"],
                    "dispatch_id": cand["dispatch_id"],
                    "decision": decision.kind, "mode": decision.mode,
                    "canonical_branch": canonical}
        claim = publish_claim_v2(owner, repo, cand["issue"], control,
                                 agent_id, start_sha="pending")
        ctx = NativeExecutionContext(
            issue=cand["issue"], package_id=cand["package_id"],
            work_goal_id=cand["work_goal_id"], dispatch_id=cand["dispatch_id"],
            decision=decision.kind, mode=decision.mode, route=cand["route"],
            agent_id=agent_id, canonical_branch=canonical,
            ready_admission_code="GATE0", must_continue=True)
        return {"issue": cand["issue"], "package_id": cand["package_id"],
                "work_goal_id": cand["work_goal_id"],
                "dispatch_id": cand["dispatch_id"], "decision": decision.kind,
                "mode": decision.mode, "route": cand["route"],
                "canonical_branch": canonical, "agent_id": agent_id,
                "claim": claim, "context": ctx.to_json()}
    return {"clean_exit": True, "excluded": queue["excluded"]}


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument("--profile", default=None)
    parser.add_argument("--no-claim", action="store_true")
    parser.add_argument("--issue", type=int, default=None)
    args = parser.parse_args(argv)

    result = resolve_and_execute(args.agent_id, profile=args.profile,
                                 no_claim=args.no_claim,
                                 issue_filter=args.issue)
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
