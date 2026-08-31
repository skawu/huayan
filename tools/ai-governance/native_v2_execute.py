#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""S2-B1 authority-neutral execution closure engine (issue #2552).

After the post-Claim second-pass EXECUTE has materialized a disposable
workspace, this engine mechanically drives the frozen one-dispatch Developer
closure:

    implementation delta -> validation -> commit -> push ->
    exactly-one Draft PR -> Result v2 waiting-review

or terminates at a REAL canonical BLOCK / needs-decision.  It never terminates
at a handoff pseudostate and never synthesizes an Owner decision:

* implementation: the engine does not author product code.  A workspace with
  the continuation entry fails mechanically at ``EXECUTE-IMPLEMENTATION-EMPTY`` when the Agent declared implementation complete without a delta
  (canonical needs-decision) -- a real state, never a fabricated closure.
* validation: runs the Q17 observable runner over the task's tier plan.
* commit / push / PR: mechanical boundaries; each is preceded by the SAME
  fail-closed Q16 repository-safety gate (S2-B4), so a tracked/staged/PR-diff
  ``temp/`` violation prevents the mutation instead of merely being
  detectable afterwards.
* Result v2: published through ``native_v2_result.publish_waiting_review``,
  which itself re-runs the Q16 pre-Result gate.

All transport/tooling failures are classified by the S2-B7 taxonomy
(``TRANSPORT-TOOLING-UNREADABLE``) and never impersonate an Owner Gate verdict.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import native_v2_result as nvr  # noqa: E402
import temp_workspace_guard as twg  # noqa: E402
import transport_taxonomy as tt  # noqa: E402
import validation_runner as vr  # noqa: E402
import validation_tiers as vt  # noqa: E402

FULL_REPO = "skawu/huayan"
DEFAULT_BASE_REF = "origin/main"

#: canonical terminal codes (never a handoff pseudostate)
CODE_WAITING_REVIEW = "RESULT-V2-WAITING-REVIEW"
#: S2-B1: no-delta AFTER the coding Agent declared implementation complete is a
#: mechanical failure -- neither a Human Owner Gate nor a needs-decision.
CODE_EXECUTION_EMPTY = "EXECUTE-IMPLEMENTATION-EMPTY"
CODE_Q16_BLOCK = "Q16-GATE-BLOCK"
CODE_VALIDATION_BLOCK = "EXECUTE-VALIDATION-BLOCK"
CODE_DUPLICATE_PR = "EXECUTE-DUPLICATE-PR"
CODE_TRANSPORT = tt.TRANSPORT_BLOCK_CODE


class ExecutionError(RuntimeError):
    """Raised when a mechanical boundary cannot be established."""


def _git(workspace: Path, args: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(["git"] + args, cwd=str(workspace), capture_output=True,
                          text=True, encoding="utf-8", errors="replace")


def _changed_paths(workspace: Path, start_sha: str) -> list[str]:
    out = _git(workspace, ["diff", "--name-only", f"{start_sha}...HEAD"]).stdout
    unstaged = _git(workspace, ["diff", "--name-only"]).stdout
    staged = _git(workspace, ["diff", "--cached", "--name-only"]).stdout
    untracked = _git(workspace, ["ls-files", "--others", "--exclude-standard"]).stdout
    paths = set()
    for text in (out, unstaged, staged, untracked):
        paths.update(line.strip() for line in text.splitlines() if line.strip())
    return sorted(paths)


def _profile_checks(workspace: Path, validation_profile: str) -> list[str]:
    """Read the Registry validation profile's required checks (mechanical)."""
    registry = workspace / ".agents" / "registry.json"
    try:
        data = json.loads(registry.read_bytes().decode("utf-8-sig"))
    except (OSError, ValueError):
        return []
    for item in data.get("validation_profiles") or []:
        if isinstance(item, dict) and item.get("id") == validation_profile:
            return [str(c) for c in (item.get("required_checks") or [])]
    return []


def _check_paths(entry: str) -> set[str]:
    """Paths a profile check consumes: its target script plus explicit args."""
    tokens = [t for t in entry.split() if t not in ("python", "python3",
                                                    "python.exe", "-B")]
    return {t for t in tokens if "/" in t or t.endswith(".py")}


def _plan(tiers: tuple[str, ...], changed: list[str], workspace: Path,
          base_ref: str, validation_profile: str) -> list[dict[str, Any]]:
    """Derive the observable validation plan from the Q17 tier selection.

    focused: mechanical always-on checks.  impacted-profile: Registry profile
    checks whose consumed paths intersect the changed-path set.  full-profile:
    the entire Registry profile plan.  All executed through the observable
    runner.
    """
    checks: list[dict[str, Any]] = []
    python_changed = [p for p in changed if p.endswith(".py")]
    checks.append({"check_id": "focused-pycompile-changed",
                   "cmd": [sys.executable, "-m", "py_compile", *python_changed]
                   if python_changed else
                   [sys.executable, "-c", "print('no python delta')"]})
    checks.append({"check_id": "focused-diff-check",
                   "cmd": ["git", "diff", "--check", f"{base_ref}...HEAD"]})

    profile = _profile_checks(workspace, validation_profile)
    changed_set = set(changed)

    def entry_to_check(entry: str, check_id: str) -> dict[str, Any]:
        tokens = [t for t in entry.split() if t not in ("python", "python3",
                                                        "python.exe")]
        if tokens and tokens[0] == "-B":
            tokens = tokens[1:]
        if tokens and tokens[0] in (sys.executable, "python", "python3"):
            tokens[0] = sys.executable
        return {"check_id": check_id, "cmd": tokens}

    if "impacted-profile" in tiers or "full-profile" in tiers:
        for n, entry in enumerate(profile, 1):
            if "full-profile" in tiers or (_check_paths(entry) & changed_set):
                checks.append(entry_to_check(entry, f"impacted-{n}"))
    return checks


def _default_push_fn(workspace: Path, branch: str) -> tuple[int, str]:
    proc = _git(workspace, ["-c", "http.https://github.com.proxy=", "push",
                            "origin", f"HEAD:{branch}"])
    return proc.returncode, (proc.stderr or proc.stdout or "").strip()


def _default_gh_fn(args: list[str]) -> tuple[int, str]:
    proc = subprocess.run(args, capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    return proc.returncode, (proc.stdout or "") if proc.returncode == 0 \
        else (proc.stderr or "").strip()


def run_execution_closure(*, issue: int, dispatch_id: str, work_goal_id: str,
                          package_id: str, route: str, branch: str,
                          workspace: str | Path, start_sha: str, agent_id: str,
                          validation_profile: str = "",
                          base_ref: str = DEFAULT_BASE_REF,
                          tier_facts: dict[str, Any] | None = None,
                          continuation: bool = False,
                          push_fn: Callable[..., tuple[int, str]] | None = None,
                          gh_fn: Callable[..., tuple[int, str]] | None = None,
                          result_publish_fn: Callable[..., dict[str, Any]] | None = None,
                          out=None) -> dict[str, Any]:
    """Drive the mechanical closure to its canonical terminal state.

    Returns a machine report whose ``code`` is one of the canonical terminal
    codes above; ``blocked=True`` reports carry a real, non-fabricated reason.
    """
    ws = Path(workspace)
    tier_facts = dict(tier_facts or {})
    started = tier_facts.get("start_sha") or start_sha
    if not continuation:
        # S2-B1: the engine is the CONTINUATION entry of the Developer
        # execution context.  A fresh workspace with no delta is not a closure
        # input -- implementation happens in the coding Agent session first.
        raise ExecutionError(
            "S2-B1: the closure engine is continuation-only; invoke it via "
            "native_v2_continuation.py after the developer-execution-context")
    push = push_fn or _default_push_fn
    gh = gh_fn or _default_gh_fn
    publish_result = result_publish_fn or (
        lambda **kwargs: nvr.publish_waiting_review(**kwargs))

    def terminal(code: str, *, blocked: bool, reason: str,
                 needs_decision: bool = False, **extra: Any) -> dict[str, Any]:
        report = {"ok": True, "issue": issue, "work_goal_id": work_goal_id,
                  "code": code, "blocked": blocked, "needs_decision": needs_decision,
                  "reason": reason, "branch": branch, "authority": False}
        report.update(extra)
        return report

    def pre_boundary_gate(boundary: str) -> dict[str, Any] | None:
        gate = twg.safety_gate(ws, base=base_ref)
        if not gate.get("ok"):
            return terminal(CODE_Q16_BLOCK, blocked=True,
                            reason=f"{boundary} Q16 repository-safety gate BLOCK: "
                                   + "; ".join(gate.get("violations") or []),
                            gate=gate)
        return None

    # --- pre-commit boundary (S2-B4) ---------------------------------------- #
    blocked = pre_boundary_gate("pre-commit")
    if blocked:
        return blocked

    changed = _changed_paths(ws, started)
    dirty = bool(_git(ws, ["status", "--porcelain"]).stdout.strip())
    ahead = [l for l in _git(ws, ["rev-list", f"{started}..HEAD"]).stdout.splitlines()
             if l.strip()]
    if not changed and not dirty and not ahead:
        # S2-B1: no-delta AFTER the coding Agent declared implementation
        # complete is a mechanical failure -- neither a Human Owner Gate nor a
        # needs-decision (never synthesized).
        return terminal(CODE_EXECUTION_EMPTY, blocked=True,
                        needs_decision=False,
                        reason="mechanical failure: implementation was "
                               "declared complete but the workspace has no "
                               "deliverable delta")

    # --- validation (Q17 observable runner) --------------------------------- #
    tiers = vt.select_tiers_for_task(
        is_hard_cutover=bool(tier_facts.get("is_hard_cutover")),
        is_production_control_plane=bool(tier_facts.get("is_production_control_plane")),
        is_release_final_gate=bool(tier_facts.get("is_release_final_gate")),
        shared_schema_or_contract=bool(tier_facts.get("shared_schema_or_contract")),
        security_or_toolchain=bool(tier_facts.get("security_or_toolchain")),
        unbounded_cross_module=bool(tier_facts.get("unbounded_cross_module")),
        dod_requires_full=bool(tier_facts.get("dod_requires_full")),
        evidence_gap=bool(tier_facts.get("evidence_gap")))
    plan = _plan(tiers, changed, ws, base_ref, validation_profile)
    reports = []
    total = len(plan)
    for idx, check in enumerate(plan, 1):
        rep = vr.run_check(check["cmd"], check_id=check["check_id"], index=idx,
                           total=total, cwd=str(ws), out=out or sys.stdout)
        reports.append(rep)
        if rep["outcome"] != "PASS":
            return terminal(CODE_VALIDATION_BLOCK, blocked=True,
                            reason=f"validation tier plan failed at "
                                   f"{rep['check_id']}: {rep['reason']}",
                            tiers=list(tiers), reports=reports)

    # --- commit -------------------------------------------------------------- #
    if dirty:
        _git(ws, ["add", "-A"])
        commit = _git(ws, ["commit", "-m",
                           f"chore(governance): mechanical execution closure "
                           f"for {work_goal_id}"])
        if commit.returncode != 0:
            raise ExecutionError(f"commit failed: {commit.stderr.strip()[:300]}")
    head = _git(ws, ["rev-parse", "HEAD"]).stdout.strip().lower()

    # --- pre-push boundary (S2-B4) ------------------------------------------ #
    blocked = pre_boundary_gate("pre-push")
    if blocked:
        return blocked
    push_rc, push_out = push(ws, branch)
    if push_rc != 0:
        report = tt.classify(OSError(push_out[:300] or "push failed"))
        return terminal(CODE_TRANSPORT, blocked=True, reason=report["reason"],
                        tiers=list(tiers), reports=reports)

    # --- exactly-one Draft PR ------------------------------------------------ #
    list_rc, list_out = gh(["pr", "list", "--repo", FULL_REPO, "--head", branch,
                            "--state", "open", "--json", "number,isDraft"])
    if list_rc != 0:
        report = tt.classify(OSError(list_out[:300] or "gh pr list failed"))
        return terminal(CODE_TRANSPORT, blocked=True, reason=report["reason"])
    prs = json.loads(list_out or "[]")
    if len(prs) > 1:
        return terminal(CODE_DUPLICATE_PR, blocked=True,
                        reason=f"{len(prs)} open delivery PRs on {branch}")
    if prs:
        pr_number = int(prs[0]["number"])
    else:
        create_rc, create_out = gh(
            ["pr", "create", "--draft", "--base", "main", "--head", branch,
             "--repo", FULL_REPO,
             "--title", f"[{work_goal_id}] mechanical closure delivery",
             "--body", f"Delivery for #{issue} ({work_goal_id}); "
                       "Result v2 evidence attached on the Issue."])
        if create_rc != 0:
            report = tt.classify(OSError(create_out[:300] or "gh pr create failed"))
            return terminal(CODE_TRANSPORT, blocked=True, reason=report["reason"])
        pr_number = int((create_out or "").strip().rstrip("/").split("/")[-1])

    # --- pre-Result boundary + Result v2 ------------------------------------- #
    blocked = pre_boundary_gate("pre-Result")
    if blocked:
        return blocked
    result = publish_result(
        issue=issue, dispatch_id=dispatch_id, agent_id=agent_id,
        active_pr=pr_number, head_sha=head, evidence={
            "validation_tiers": list(tiers),
            "validation_reports": [
                {k: rep[k] for k in ("check_id", "outcome", "reason")}
                for rep in reports],
            "changed_paths": changed,
        },
        repo_root=str(ws), temp_base=base_ref)
    return terminal(
        CODE_WAITING_REVIEW, blocked=False,
        reason="canonical Result v2 waiting-review published",
        active_pr=pr_number, head_sha=head, idempotent=result.get("idempotent", False),
        result=result.get("result"), tiers=list(tiers), reports=reports)


EXIT_WAITING_REVIEW = 0
EXIT_CANONICAL_BLOCK = 3
EXIT_TRANSPORT = 2


def main(argv: list[str] | None = None) -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--dispatch-id", required=True)
    parser.add_argument("--work-goal-id", required=True)
    parser.add_argument("--package-id", required=True)
    parser.add_argument("--route", required=True)
    parser.add_argument("--branch", required=True)
    parser.add_argument("--workspace", required=True)
    parser.add_argument("--start-sha", required=True)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument("--validation-profile", default="")
    parser.add_argument("--base-ref", default=DEFAULT_BASE_REF)
    args = parser.parse_args(argv)

    try:
        report = run_execution_closure(
            issue=args.issue, dispatch_id=args.dispatch_id,
            work_goal_id=args.work_goal_id, package_id=args.package_id,
            route=args.route, branch=args.branch, workspace=args.workspace,
            start_sha=args.start_sha, agent_id=args.agent_id,
            validation_profile=args.validation_profile,
            base_ref=args.base_ref, continuation=True)
    except (ExecutionError, *tt.TRANSPORT_EXCEPTIONS) as exc:
        report = tt.classify(exc)
        report["issue"] = args.issue
    print(json.dumps(report, ensure_ascii=False, indent=2))
    if report.get("code") == CODE_WAITING_REVIEW:
        return EXIT_WAITING_REVIEW
    if report.get("code") == CODE_TRANSPORT:
        return EXIT_TRANSPORT
    return EXIT_CANONICAL_BLOCK
