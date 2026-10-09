#!/usr/bin/env python3
"""Native-v2 live-fact adapters + pre/post-Claim resolver entry (RB-02 / #2945)."""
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
from agent_governance import github_store  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import roles  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# #2687 R2: repository identity is resolved from the single governance profile
# rather than embedded here, so Generic Store/consumer convergence holds and a
# second repository can be driven without editing this consumer.
REPO = repository_profile.repository()


def open_issue_inventory_endpoint() -> str:
    """The OPEN-Issue inventory endpoint for the active repository.

    Consumers that need to recognise (and page) the inventory call derive it
    here instead of repeating the repository literal.
    """
    return f"repos/{REPO}/issues?state=open&per_page=100"


class NativeV2Error(RuntimeError):
    """Raised when live-fact reading is impossible (transport/shape)."""


# #2687 R2: the bounded retry/timeout/stall classification is OWNED by the ONE
# Store boundary (``agent_governance.github_store``). This module keeps only a
# thin adapter that preserves its historical call surface and its module-local
# error type; there is no second retry/timeout/pagination policy here.
_TRANSPORT_POLICY = github_store.TransportPolicy()
# AER-08 (#2667) R1 compatibility names (values now come from the Store policy).
_TRANSPORT_RETRY_ATTEMPTS = _TRANSPORT_POLICY.attempts
_TRANSPORT_RETRY_BACKOFFS = _TRANSPORT_POLICY.backoffs


def _canonical_executor_profile(value: str | None) -> str:
    """Normalize any compatibility input to one enabled canonical Executor ID."""
    try:
        model = roles.load_role_model()
        if value is None:
            enabled = roles.enabled_executor_profiles(model=model)
            if len(enabled) != 1:
                raise roles.RoleModelError(
                    "executor_profile is required when Project Role Manifest enables != 1 Executor Profile"
                )
            profile = enabled[0]
        else:
            profile = roles.normalize_role_id(value, model=model)
        if roles.role_family(profile, model=model) != "executor":
            raise roles.RoleModelError(f"profile is not an Executor: {profile}")
        if not roles.is_enabled_profile(profile, model=model):
            raise roles.RoleModelError(
                f"Executor profile disabled by Project Role Manifest: {profile}"
            )
        return profile
    except roles.RoleModelError as exc:
        raise NativeV2Error(str(exc)) from exc


def _gh_json(cmd: list[str], context: str) -> Any:
    """Run a gh command through the ONE Store transport policy.

    Transport-class failures (gh could not start / non-zero exit) are retried by
    the Store policy. A silent stall, an exhausted wall-time and a zero-exit
    payload that is not JSON fail closed immediately and are never retried.
    """
    try:
        return github_store.transport_json(cmd, context,
                                           policy=_TRANSPORT_POLICY)
    except github_store.GitHubStoreError as exc:
        raise NativeV2Error(str(exc)) from exc


def read_issue(issue: int, gh_json: Callable[[list[str], str], Any]) -> dict:
    return gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")


def read_issue_body(issue: int, gh_json: Callable[[list[str], str], Any]) -> str:
    """The Issue body text (Work Control carrier).

    The publication boundary needs the canonical Work Control text to prove a
    Result still matches fresh facts, so the body is read explicitly rather than
    relying on whatever the metadata reader happened to request.
    """
    data = read_issue(issue, gh_json)
    if not isinstance(data, dict) or data.get("body") is None:
        raise NativeV2Error(f"issue #{issue} body unreadable")
    return str(data["body"])


def fetch_comments(issue: int, gh_json: Callable[[list[str], str], Any]) -> list[dict]:
    """All comments on one Issue.

    #2687 R2: pagination is delegated to the ONE Store paginator (monotonic
    cursor proof + hard page/item caps) instead of a second hand-rolled loop
    here. A non-advancing cursor or a cap breach fails closed rather than
    returning a silently truncated comment history.
    """
    try:
        pages = github_store.paginate(
            gh_json,
            ["gh", "api", "--method", "GET",
             f"repos/{REPO}/issues/{issue}/comments"],
            f"comments #{issue}",
            page_flag=github_store.FLAG_FIELD,
        )
    except github_store.GitHubStoreError as exc:
        raise NativeV2Error(str(exc)) from exc
    comments: list[dict] = []
    for batch in pages:
        comments.extend(batch)
    return comments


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


def branch_status(control: wc.WorkControlV2,
                  gh_json: Callable[[list[str], str], Any]) -> tuple[bool, bool]:
    branch = canonical_branch_for(control)
    try:
        data = gh_json(
            ["gh", "api", f"repos/{REPO}/git/matching-refs/heads/{branch}"],
            f"branch refs {branch}")
    except (NativeV2Error, ValueError, TypeError):
        return False, False
    if not isinstance(data, list):
        return False, False
    expected_ref = f"refs/heads/{branch}"
    return True, any(str((item or {}).get("ref") or "") == expected_ref
                     for item in data)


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
    from agent_governance import repository_profile

    # #2687 R2: no local transport policy. The legacy (rc, stdout, stderr)
    # adapter is provided by the canonical Store so admission shares the single
    # timeout / retry / error-classification policy instead of owning a second.
    gh_cmd = github_store.make_gh_cmd()

    try:
        collected = ready_admission.collect_project_admission(
            control.issue, repository_profile.project_number(),
            parent_issue=expected.get("parent_issue"),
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

    Zero matches is represented as zero. More than one open PR for the same
    canonical branch is a deterministic conflict, never "take first".
    """
    branch = canonical_branch_for(control)
    owner, _, repo = REPO.partition("/")
    try:
        exact = sdc.fetch_open_prs_for_branch(owner, repo, branch)
    except Exception:
        return False, []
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


def build_resolver_input(issue: int, *, agent_id: str,
                         executor_profile: str | None,
                         stage: str,
                         gh_json: Callable[[list[str], str], Any] | None = None,
                         expected_static: dict[str, Any] | None = None,
                         now=None) -> wc.ResolverInput:
    canonical_executor = _canonical_executor_profile(executor_profile)
    gh_json = gh_json or _gh_json
    data = gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")
    body = str(data.get("body") or "")
    control, control_code, control_diag = wc.parse_work_control(body)
    if control_code != wc.WC2_OK or control is None:
        return wc.ResolverInput(control=control, control_code=control_code,
                                control_diagnosis=control_diag,
                                agent_id=agent_id,
                                executor_profile=canonical_executor,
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
    pr_readable, prs = fetch_open_prs(issue, gh_json, control=control)
    branch_readable, branch_exists = branch_status(control, gh_json)
    default_branch = "main"
    start = fetch_remote_main_sha(gh_json)
    head = ""
    for pr in prs:
        if pr.get("canonical") is True or pr["base"] == default_branch:
            head = pr["head_sha"]
            break
    ancestry_readable, ancestry_proven = (True, False)
    if head:
        ancestry_readable, ancestry_proven = ancestry_status(start, head, gh_json)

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
        executor_profile=canonical_executor, stage=stage, now=now)


def resolve_pre_claim(issue: int, *, agent_id: str,
                      executor_profile: str | None,
                      gh_json: Callable[[list[str], str], Any] | None = None,
                      now=None) -> wc.ResolverDecision:
    inp = build_resolver_input(issue, agent_id=agent_id,
                               executor_profile=executor_profile,
                               stage=wc.STAGE_PRE_CLAIM, gh_json=gh_json, now=now)
    return wc.resolve(inp)


def resolve_post_claim(issue: int, *, agent_id: str,
                       executor_profile: str | None,
                       gh_json: Callable[[list[str], str], Any] | None = None,
                       now=None) -> wc.ResolverDecision:
    inp = build_resolver_input(issue, agent_id=agent_id,
                               executor_profile=executor_profile,
                               stage=wc.STAGE_POST_CLAIM, gh_json=gh_json, now=now)
    return wc.resolve(inp)


def main(argv: list[str] | None = None) -> int:
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument(
        "--executor-profile",
        default=None,
        help="canonical Executor Profile; legacy alias accepted only as compatibility input",
    )
    parser.add_argument("--stage", choices=[wc.STAGE_PRE_CLAIM, wc.STAGE_POST_CLAIM],
                        default=wc.STAGE_PRE_CLAIM)
    args = parser.parse_args(argv)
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
