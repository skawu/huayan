#!/usr/bin/env python3
"""Native-v2 live-fact adapters + pre/post-Claim resolver entry (RB-02).

Every live fact is read fail-closed from canonical GitHub surfaces through an
injected transport; the pure resolver in ``agent_governance.work_control_v2``
is the ONLY decision maker. Local workspace state is never an input.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_claim_arbitration as cca  # noqa: E402
import self_discovery_core as sdc  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

REPO = "skawu/huayan"


class NativeV2Error(RuntimeError):
    """Raised when live-fact reading is impossible (transport/shape)."""


def _gh_json(cmd: list[str], context: str) -> Any:
    try:
        proc = subprocess.run(cmd, capture_output=True, text=True,
                              encoding="utf-8", errors="replace", timeout=120)
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise NativeV2Error(f"gh transport failed [{context}]: {exc}") from exc
    if proc.returncode != 0:
        raise NativeV2Error(
            f"gh failed [{context}]: {(proc.stderr or proc.stdout or '').strip()[:300]}")
    try:
        return json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise NativeV2Error(f"gh JSON invalid [{context}]: {exc}") from exc


# --------------------------------------------------------------------------- #
# canonical live facts
# --------------------------------------------------------------------------- #
def read_issue(issue: int, gh_json: Callable[[list[str], str], Any]) -> dict:
    return gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")


def fetch_comments(issue: int, gh_json: Callable[[list[str], str], Any]) -> list[dict]:
    comments = []
    page = 1
    while True:
        batch = gh_json(
            ["gh", "api", f"repos/{REPO}/issues/{issue}/comments",
             "-f", f"page={page}", "-f", "per_page=100"],
            f"comments #{issue} p{page}")
        if not isinstance(batch, list):
            raise NativeV2Error(f"comments payload unreadable for #{issue}")
        comments.extend(batch)
        if len(batch) < 100:
            return comments
        page += 1


def dependency_status(control: wc.WorkControlV2,
                      gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    """(readable, met): dependency issues closed + dependency PRs merged."""
    deps = control.dependencies or {}
    try:
        for number in deps.get("issues", []):
            data = gh_json(["gh", "api", f"repos/{REPO}/issues/{int(number)}"],
                           f"dependency issue #{number}")
            if str(data.get("state")) != "closed":
                return True, False
        for number in deps.get("prs", []):
            data = gh_json(["gh", "api", f"repos/{REPO}/pulls/{int(number)}"],
                           f"dependency PR #{number}")
            if data.get("merged") is not True:
                return True, False
    except (NativeV2Error, ValueError, TypeError):
        return False, False
    return True, True


def fetch_open_prs(issue: int,
                   gh_json: Callable[[list[str], str], Any]) -> tuple[bool, list[dict]]:
    """(readable, prs): open delivery PRs associated with the Issue.

    Association rule (mechanical): the PR body or title references
    ``#<issue>``. Each entry carries number/base/head/head_sha exactly.
    """
    try:
        data = gh_json(
            ["gh", "api", "search/issues",
             "-f", f"q=repo:{REPO} is:pr is:open {issue} in:body"],
            f"open PR search for #{issue}")
    except (NativeV2Error, ValueError, TypeError):
        return False, []
    # search API returns {total_count, items:[...]}
    items = (data or {}).get("items") or []
    prs = []
    try:
        for item in items:
            number = int(item.get("number"))
            detail = gh_json(["gh", "api", f"repos/{REPO}/pulls/{number}"],
                             f"PR #{number} detail")
            prs.append({
                "number": number,
                "base": str(((detail.get("base") or {}).get("ref")) or ""),
                "head": str(((detail.get("head") or {}).get("ref")) or ""),
                "head_sha": str(((detail.get("head") or {}).get("sha")) or "").lower(),
                "merged": detail.get("merged") is True,
            })
    except (NativeV2Error, ValueError, TypeError):
        return False, []
    return True, prs


def branch_status(control: wc.WorkControlV2,
                  gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    """(readable, exists) for the canonical delivery branch."""
    branch = canonical_branch_for(control)
    try:
        data = gh_json(["gh", "api", f"repos/{REPO}/branches/{branch}"],
                       f"branch {branch}")
    except NativeV2Error:
        return True, False  # 404 => definitively absent
    except (ValueError, TypeError):
        return False, False
    return True, bool((data or {}).get("name") == branch)


def canonical_branch_for(control: wc.WorkControlV2) -> str:
    """Deterministic delivery branch name for a Work Control generation."""
    return f"governance/{control.issue}-{control.work_goal_id}"


def ancestry_status(start_sha: str, head_sha: str,
                    gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    """(readable, proven): is start_sha an ancestor of head_sha (remote)."""
    try:
        proc = subprocess.run(
            ["gh", "api", f"repos/{REPO}/compare/{start_sha}...{head_sha}"],
            capture_output=True, text=True, encoding="utf-8",
            errors="replace", timeout=120)
    except (OSError, subprocess.TimeoutExpired):
        return False, False
    if proc.returncode != 0:
        return False, False
    try:
        data = json.loads(proc.stdout)
    except json.JSONDecodeError:
        return False, False
    status = str(data.get("status") or "")
    return True, status in ("behind", "identical")


def fetch_remote_main_sha(gh_json: Callable[[list[str], str], Any]) -> str:
    data = gh_json(["gh", "api", f"repos/{REPO}/branches/main"], "remote main")
    return str(((data.get("commit") or {}).get("sha")) or "").lower()


def read_pr(pr: int, gh_json: Callable[[list[str], str], Any] | None = None) -> dict:
    """Live PR delivery facts (merged flag, head sha, merge_commit_sha)."""
    gh_json = gh_json or _gh_json
    return gh_json(["gh", "api", f"repos/{REPO}/pulls/{int(pr)}"],
                   f"read PR #{pr}")


# --------------------------------------------------------------------------- #
# resolver input assembly
# --------------------------------------------------------------------------- #
def collect_project_admission_facts(
        control: wc.WorkControlV2, expected: dict[str, Any],
        gh_json: Callable[[list[str], str], Any]) -> wc.StructuralAdmissionResult:
    """Fresh structural-admission re-proof from live Project facts."""
    from agent_governance import ready_admission

    def gh_cmd(cmd: list[str]) -> tuple[int, str, str]:
        try:
            proc = subprocess.run(cmd, capture_output=True, text=True,
                                  encoding="utf-8", errors="replace", timeout=180)
        except (OSError, subprocess.TimeoutExpired) as exc:
            return 1, "", str(exc)
        return proc.returncode, proc.stdout, proc.stderr

    try:
        collected = ready_admission.collect_project_admission(
            control.issue, 2, gh_cmd=gh_cmd)
    except ready_admission.ReadyAdmissionError as exc:
        return wc.StructuralAdmissionResult(
            False, "SA-FACTS-UNREADABLE", str(exc), {})
    return wc.structural_admission(expected, collected.as_dict())


def build_resolver_input(issue: int, *, agent_id: str, executor_profile: str,
                         stage: str,
                         gh_json: Callable[[list[str], str], Any] | None = None,
                         expected_static: dict[str, Any] | None = None,
                         now=None) -> wc.ResolverInput:
    """Fresh-read every live fact into one pure ResolverInput (fail-closed)."""
    gh_json = gh_json or _gh_json

    def _readable_issue() -> tuple[wc.WorkControlV2 | None, str, str, dict]:
        data = gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                       f"read issue #{issue}")
        body = str(data.get("body") or "")
        control, code, diag = wc.parse_work_control(body)
        return control, code, diag, data

    control, control_code, control_diag, _issue_data = _readable_issue()
    if control_code != wc.WC2_OK or control is None:
        return wc.ResolverInput(control=control, control_code=control_code,
                                control_diagnosis=control_diag,
                                agent_id=agent_id, executor_profile=executor_profile,
                                stage=stage, now=now)

    comments = fetch_comments(issue, gh_json)
    claim_readable, claims = sdc.extract_claim_v2_facts(comments)
    result_readable, results = sdc.extract_result_v2_facts(comments)

    deps_readable, deps_met = dependency_status(control, gh_json)
    pr_readable, prs = fetch_open_prs(issue, gh_json)
    branch_readable, branch_exists = branch_status(control, gh_json)
    default_branch = "main"
    start = fetch_remote_main_sha(gh_json)
    head = ""
    for pr in prs:
        if pr["base"] == default_branch:
            head = pr["head_sha"]
            break
    ancestry_readable, ancestry_proven = (True, False)
    if head:
        ancestry_readable, ancestry_proven = ancestry_status(start, head, gh_json)

    expected = dict(expected_static or {})
    if not expected:
        expected = {"issue": issue, "work_type": "", "product_stage": "",
                    "product_version": "", "parent_issue": None,
                    "owner_gate": control.owner_gate}
    admission = collect_project_admission_facts(control, expected, gh_json)

    return wc.ResolverInput(
        control=control, control_code=control_code,
        control_diagnosis=control_diag, admission=admission,
        dependency_facts_readable=deps_readable, dependencies_met=deps_met,
        claim_facts_readable=claim_readable, claims=tuple(claims),
        result_facts_readable=result_readable, results=tuple(results),
        pr_facts_readable=pr_readable, open_prs=tuple(prs),
        branch_facts_readable=branch_readable,
        canonical_branch_exists=branch_exists,
        canonical_branch=canonical_branch_for(control),
        ancestry_facts_readable=ancestry_readable,
        ancestry_proven=ancestry_proven,
        default_branch=default_branch, agent_id=agent_id,
        executor_profile=executor_profile, stage=stage, now=now)


def resolve_pre_claim(issue: int, *, agent_id: str, executor_profile: str,
                      gh_json: Callable[[list[str], str], Any] | None = None,
                      now=None) -> wc.ResolverDecision:
    inp = build_resolver_input(issue, agent_id=agent_id,
                               executor_profile=executor_profile,
                               stage=wc.STAGE_PRE_CLAIM, gh_json=gh_json, now=now)
    return wc.resolve(inp)


def resolve_post_claim(issue: int, *, agent_id: str, executor_profile: str,
                       gh_json: Callable[[list[str], str], Any] | None = None,
                       now=None) -> wc.ResolverDecision:
    inp = build_resolver_input(issue, agent_id=agent_id,
                               executor_profile=executor_profile,
                               stage=wc.STAGE_POST_CLAIM, gh_json=gh_json, now=now)
    return wc.resolve(inp)


def main(argv: list[str] | None = None) -> int:
    import argparse
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--agent-id", required=True)
    p.add_argument("--executor-profile", default="HR-DEV-01")
    p.add_argument("--stage", choices=[wc.STAGE_PRE_CLAIM, wc.STAGE_POST_CLAIM],
                   default=wc.STAGE_PRE_CLAIM)
    args = p.parse_args(argv)
    fn = resolve_pre_claim if args.stage == wc.STAGE_PRE_CLAIM else resolve_post_claim
    try:
        decision = fn(args.issue, agent_id=args.agent_id,
                      executor_profile=args.executor_profile)
    except NativeV2Error as exc:
        print(json.dumps({"ok": False, "kind": "BLOCK",
                          "code": "B-TRANSPORT", "reason": str(exc)},
                         ensure_ascii=False))
        return 1
    print(json.dumps({"ok": True, **decision.__dict__}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
