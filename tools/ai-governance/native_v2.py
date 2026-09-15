#!/usr/bin/env python3
"""Native-v2 live-fact adapters + pre/post-Claim resolver entry (RB-02)."""
from __future__ import annotations

import json
import re
import subprocess
import sys
import time
from datetime import datetime, timezone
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


# AER-08 (#2667) R1: bounded retry for transport-class fact reads only.
# 3 total attempts, cumulative inter-attempt backoff <= 2s. A non-zero gh exit
# or an OSError/Timeout is transport-class (retryable); a successful exit whose
# stdout is not JSON is a semantic/authority failure and must never be masked by
# a retry. Callers that need to observe failures fast still see the single
# NativeV2Error only after the bounded budget is exhausted.
_TRANSPORT_RETRY_ATTEMPTS = 3
# backoff after 1-based attempt k (sleep before attempt k+1); last entry is
# never used because the final attempt raises.  cumulative <= 2s.
_TRANSPORT_RETRY_BACKOFFS = (0.5, 1.0, 0.0)


def _retry_backoff(attempt: int) -> float:
    """Return sleep seconds before the next attempt (0 when none)."""
    idx = attempt - 1
    if 0 <= idx < len(_TRANSPORT_RETRY_BACKOFFS):
        return float(_TRANSPORT_RETRY_BACKOFFS[idx])
    return 0.0


def _gh_json(cmd: list[str], context: str) -> Any:
    """Run a gh command returning parsed JSON; bounded retry on transport.

    Only transport-class failures (gh process start error / subprocess timeout /
    non-zero gh exit) are retried, up to ``_TRANSPORT_RETRY_ATTEMPTS`` with a
    cumulative backoff capped well under 2 seconds. The final attempt raises.
    A zero-exit process whose output is not JSON is a semantic/authority
    failure and is raised immediately (never transport-masked, never retried).
    """
    for attempt in range(1, _TRANSPORT_RETRY_ATTEMPTS + 1):
        try:
            proc = subprocess.run(cmd, capture_output=True, text=True,
                                  encoding="utf-8", errors="replace", timeout=120)
        except (OSError, subprocess.TimeoutExpired) as exc:
            if attempt < _TRANSPORT_RETRY_ATTEMPTS:
                time.sleep(_retry_backoff(attempt))
                continue
            raise NativeV2Error(f"gh transport failed [{context}]: {exc}") from exc
        if proc.returncode != 0:
            if attempt < _TRANSPORT_RETRY_ATTEMPTS:
                time.sleep(_retry_backoff(attempt))
                continue
            raise NativeV2Error(
                f"gh failed [{context}]: {(proc.stderr or proc.stdout or '').strip()[:300]}")
        try:
            return json.loads(proc.stdout)
        except json.JSONDecodeError as exc:
            raise NativeV2Error(f"gh JSON invalid [{context}]: {exc}") from exc
    raise NativeV2Error(f"gh transport failed [{context}]")


def read_issue(issue: int, gh_json: Callable[[list[str], str], Any]) -> dict:
    return gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")


def fetch_comments(issue: int, gh_json: Callable[[list[str], str], Any]) -> list[dict]:
    comments = []
    page = 1
    while True:
        batch = gh_json(
            ["gh", "api", "--method", "GET",
             f"repos/{REPO}/issues/{issue}/comments",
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
                   gh_json: Callable[[list[str], str], Any],
                   control: wc.WorkControlV2 | None = None) -> tuple[bool, list[dict]]:
    """Open PR facts for ``issue``.

    #2673 R2: when the current Work Control is supplied, discovery is EXACT
    (canonical branch) and free-text ``<issue> in:body`` search is never used.
    The legacy signature is preserved so existing callers/tests keep working.
    """
    if control is not None:
        return fetch_open_task_prs(control, gh_json)
    try:
        data = gh_json(
            ["gh", "api", "--method", "GET", "search/issues",
             "-f", f"q=repo:{REPO} is:pr is:open {issue} in:body"],
            f"open PR search for #{issue}")
    except (NativeV2Error, ValueError, TypeError):
        return False, []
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


def branch_head_status(control: wc.WorkControlV2,
                       gh_json: Callable[[list[str], str], Any]
                       ) -> tuple[bool, bool, str]:
    """Return readable/existence/exact remote head for the canonical branch.

    An existing delivery branch is authoritative even before a PR exists.  The
    resolver must prove ``start_sha -> branch_head`` directly instead of using
    an open PR as a proxy for branch ancestry (#2687 incident / #2688 R3).
    """
    branch = canonical_branch_for(control)
    try:
        data = gh_json(
            ["gh", "api", f"repos/{REPO}/git/matching-refs/heads/{branch}"],
            f"branch refs {branch}")
    except (NativeV2Error, ValueError, TypeError):
        return False, False, ""
    if not isinstance(data, list):
        return False, False, ""
    expected_ref = f"refs/heads/{branch}"
    matches = [item for item in data
               if str((item or {}).get("ref") or "") == expected_ref]
    if not matches:
        return True, False, ""
    if len(matches) != 1:
        return False, False, ""
    head = str(((matches[0] or {}).get("object") or {}).get("sha") or "").lower()
    if len(head) != 40 or any(ch not in "0123456789abcdef" for ch in head):
        return False, False, ""
    return True, True, head


def branch_status(control: wc.WorkControlV2,
                  gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    readable, exists, _head = branch_head_status(control, gh_json)
    return readable, exists


def canonical_branch_for(control: wc.WorkControlV2) -> str:
    return f"governance/{control.issue}-{control.work_goal_id}"


def ancestry_status(start_sha: str, head_sha: str,
                    gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    """(readable, proven): is start_sha an ancestor of head_sha (remote)."""
    try:
        data = gh_json(
            ["gh", "api", f"repos/{REPO}/compare/{start_sha}...{head_sha}"],
            f"ancestry {start_sha[:12]}..{head_sha[:12]}")
    except (NativeV2Error, ValueError, TypeError):
        return False, False
    if not isinstance(data, dict):
        return False, False
    status = str(data.get("status") or "")
    return True, status in ("ahead", "identical")


def fetch_remote_main_sha(gh_json: Callable[[list[str], str], Any]) -> str:
    data = gh_json(["gh", "api", f"repos/{REPO}/branches/main"], "remote main")
    return str(((data.get("commit") or {}).get("sha")) or "").lower()


def read_pr(pr: int, gh_json: Callable[[list[str], str], Any] | None = None) -> dict:
    """Live PR delivery facts (merged flag, head sha, merge_commit_sha)."""
    gh_json = gh_json or _gh_json
    return gh_json(["gh", "api", f"repos/{REPO}/pulls/{int(pr)}"],
                   f"read PR #{pr}")


def collect_project_admission_facts(
        control: wc.WorkControlV2, expected: dict[str, Any],
        gh_json: Callable[[list[str], str], Any]) -> wc.StructuralAdmissionResult:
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
            control.issue, 2, parent_issue=expected.get("parent_issue"),
            gh_cmd=gh_cmd)
    except ready_admission.ReadyAdmissionError as exc:
        return wc.StructuralAdmissionResult(
            False, "SA-FACTS-UNREADABLE", str(exc), {})
    return wc.structural_admission(expected, collected.as_dict())


def _static_expected_from_issue(issue_data: dict[str, Any],
                                control: wc.WorkControlV2) -> dict[str, Any]:
    body = str((issue_data or {}).get("body") or "")
    if not body.strip():
        raise NativeV2Error(f"Issue #{control.issue} body unreadable")

    def line_value(marker: str) -> str | None:
        for line in body.splitlines():
            stripped = line.strip().lstrip("-").strip()
            if stripped.startswith(marker):
                value = stripped[len(marker):].strip().strip("`").strip()
                return value or None
        return None

    parent_text = line_value("Parent WBS:")
    parent_match = re.search(r"#(\d+)", parent_text or "")
    values = {
        "issue": int((issue_data or {}).get("number") or control.issue),
        "work_type": line_value("Work Type:"),
        "product_stage": line_value("Product Stage:"),
        "product_version": line_value("Product Version:"),
        "parent_issue": int(parent_match.group(1)) if parent_match else None,
        "owner_gate": control.owner_gate,
    }
    for key in ("work_type", "product_stage", "product_version", "parent_issue"):
        if values[key] in (None, ""):
            raise NativeV2Error(
                f"Issue #{control.issue} static task fact {key!r} missing/unreadable")
    if values["issue"] != control.issue:
        raise NativeV2Error(
            f"Issue identity drift: payload={values['issue']} control={control.issue}")
    return values


def _current_dispatch_claims(claims: list[dict],
                             control: wc.WorkControlV2) -> list[dict]:
    return [claim for claim in (claims or [])
            if str((claim or {}).get("dispatch_id") or "") == control.dispatch_id]


def fetch_open_task_prs(control: wc.WorkControlV2,
                        gh_json: Callable[[list[str], str], Any]
                        ) -> tuple[bool, list[dict]]:
    """#2673 R2: EXACT open delivery PR facts for one Work Control.

    Discovery is bound to ``canonical_branch_for(control)`` (branch-exact,
    paginated, fail-closed) instead of the previous free-text
    ``<issue> in:body`` search: an unrelated open PR that merely mentions the
    issue number must never enter ``open_prs``, ancestry selection, Claim
    eligibility or delivery facts.

    Zero matches is represented as zero.  More than one open PR for the same
    canonical branch is a deterministic conflict, never "take first".
    """
    branch = canonical_branch_for(control)
    owner, _, repo = REPO.partition("/")
    try:
        exact = sdc.fetch_open_prs_for_branch(owner, repo, branch)
    except Exception:
        return False, []
    # #2673 blocker 3: >1 readable exact PR is returned in full so the existing
    # ``work_control_v2.resolve()`` owns ``B-PR-DUPLICATE``.  It is NOT
    # collapsed into ``pr_facts_readable=false`` (that would hide a semantic
    # duplicate as B-PR-UNREADABLE).
    prs: list[dict] = []
    try:
        for item in exact:
            number = int(item.get("number"))
            detail = gh_json(["gh", "api", f"repos/{REPO}/pulls/{number}"],
                             f"PR #{number} detail")
            prs.append({
                "number": number,
                "base": str(((detail.get("base") or {}).get("ref")) or ""),
                "head": str(((detail.get("head") or {}).get("ref")) or ""),
                "head_sha": str(((detail.get("head") or {}).get("sha")) or "").lower(),
                "merged": detail.get("merged") is True,
                "canonical": True,
            })
    except (NativeV2Error, ValueError, TypeError):
        return False, []
    return True, prs


def build_resolver_input(issue: int, *, agent_id: str, executor_profile: str,
                         stage: str,
                         gh_json: Callable[[list[str], str], Any] | None = None,
                         expected_static: dict[str, Any] | None = None,
                         now=None) -> wc.ResolverInput:
    gh_json = gh_json or _gh_json
    data = gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")
    body = str(data.get("body") or "")
    control, control_code, control_diag = wc.parse_work_control(body)
    if control_code != wc.WC2_OK or control is None:
        return wc.ResolverInput(control=control, control_code=control_code,
                                control_diagnosis=control_diag,
                                agent_id=agent_id, executor_profile=executor_profile,
                                stage=stage, now=now)

    comments = fetch_comments(issue, gh_json)
    claim_readable, claims = sdc.extract_claim_v2_facts(comments)
    result_readable, results = sdc.extract_result_v2_facts(comments)
    if claim_readable:
        claims = _current_dispatch_claims(claims, control)
        if stage == wc.STAGE_POST_CLAIM:
            try:
                winner = cca.arbitrate_v2(
                    claims, now or datetime.now(timezone.utc))
            except cca.ClaimError:
                claim_readable, claims = False, []
            else:
                claims = [winner] if winner is not None else []

    deps_readable, deps_met = dependency_status(control, gh_json)
    # PR inventory and branch ancestry are separate facts.  A canonical branch
    # may legitimately exist before any PR is opened, so ancestry must be
    # proven against the remote branch head itself rather than gated on PR
    # existence (#2687 B-ANCESTRY incident).
    pr_readable, prs = fetch_open_prs(issue, gh_json, control=control)
    branch_readable, branch_exists, branch_head = branch_head_status(
        control, gh_json)
    default_branch = "main"
    start = fetch_remote_main_sha(gh_json)
    ancestry_readable, ancestry_proven = (True, False)
    if branch_exists:
        if not branch_head:
            ancestry_readable = False
        else:
            ancestry_readable, ancestry_proven = ancestry_status(
                start, branch_head, gh_json)

    expected = (dict(expected_static)
                if expected_static is not None
                else _static_expected_from_issue(data, control))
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
