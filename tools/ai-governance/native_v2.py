#!/usr/bin/env python3
"""Fail-closed Native-v2 production adapter.

The adapter supplies live GitHub/Project/Git facts to the IO-free Work Control
core. Repository/Project/default-branch/route facts come from the canonical
Registry-backed Native-v2 profile; missing/drifting profile data fails closed.
It never reads ``huayan-execution:v1`` or ``machine-state/v1`` as ordinary
execution Authority and never mutates a task Issue body from the Developer path.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import uuid
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
from pathlib import Path
from typing import Any, Sequence

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import transport_taxonomy as tt  # noqa: E402  (S2-B7 failure taxonomy)
from agent_governance import ready_admission as ra  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance.native_v2_profile import (  # noqa: E402
    PROFILE,
    NativeV2ProfileError,
)

FULL_REPO = PROFILE.repository
OWNER = PROFILE.owner
PROJECT_NUMBER = PROFILE.project_number
DEFAULT_BRANCH = PROFILE.default_branch
PROJECT_FIELD_TITLES = PROFILE.project_fields
CLAIM_MARKER = "<!-- huayan-claim:v2 -->"
RESULT_MARKER = "<!-- huayan-result:v2 -->"
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class NativeV2Error(Exception):
    """Shared-snapshot or mutation anomaly; ordinary execution fails closed."""


@dataclass(frozen=True)
class CandidateFacts:
    admission: wc.StructuralAdmissionResult
    dependency_facts_readable: bool
    dependencies_met: bool | None
    claim_facts_readable: bool
    claims: list[dict[str, Any]]
    result_facts_readable: bool
    results: list[dict[str, Any]]
    pr_facts_readable: bool
    open_prs: list[dict[str, Any]]
    branch_facts_readable: bool
    branch_exists: bool | None
    ancestry_facts_readable: bool
    ancestry_proven: bool | None
    delivery_branch: str
    delivery_branch_head: str | None


@dataclass(frozen=True)
class NativeSelection:
    issue: int
    package_id: str
    work_goal_id: str
    dispatch_id: str
    route: str
    executor_profile: str
    validation_profile: str
    decision: str
    mode: str
    canonical_branch: str
    claim: dict[str, Any]
    control_revision: int

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema": "huayan.native-selection/v2",
            "issue": self.issue,
            "package_id": self.package_id,
            "work_goal_id": self.work_goal_id,
            "dispatch_id": self.dispatch_id,
            "route": self.route,
            "executor_profile": self.executor_profile,
            "validation_profile": self.validation_profile,
            "decision": self.decision,
            "mode": self.mode,
            "canonical_branch": self.canonical_branch,
            "claim": dict(self.claim),
            "control_revision": self.control_revision,
        }


def _route_validation_profile(route: str) -> str:
    value = PROFILE.validation_profile_by_route.get(route)
    if not value:
        raise NativeV2Error(f"route missing Registry validation profile: {route!r}")
    return value


def _gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(list(cmd), capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def _run(cmd: Sequence[str], context: str) -> str:
    rc, out, err = _gh(cmd)
    if rc != 0:
        raise NativeV2Error(f"{context}: {(err or out or 'gh failed').strip()}")
    return out


def _json(cmd: Sequence[str], context: str) -> Any:
    raw = _run(cmd, context)
    try:
        return json.loads(raw)
    except json.JSONDecodeError as exc:
        raise NativeV2Error(f"{context}: invalid JSON: {exc}") from exc


def _paged(endpoint: str, context: str, per_page: int = 100) -> list[dict[str, Any]]:
    out: list[dict[str, Any]] = []
    page = 1
    while True:
        sep = "&" if "?" in endpoint else "?"
        payload = _json(
            ["gh", "api", f"repos/{FULL_REPO}/{endpoint}{sep}per_page={per_page}&page={page}"],
            f"{context} page={page}")
        if not isinstance(payload, list):
            raise NativeV2Error(f"{context} page={page}: payload is not list")
        out.extend(item for item in payload if isinstance(item, dict))
        if len(payload) < per_page:
            return out
        page += 1
        if page > 1000:
            raise NativeV2Error(f"{context}: pagination runaway")


def fetch_open_issues() -> list[dict[str, Any]]:
    return [item for item in _paged("issues?state=open", "open Issue snapshot")
            if "pull_request" not in item]


def read_issue(issue: int) -> dict[str, Any]:
    payload = _json(["gh", "api", f"repos/{FULL_REPO}/issues/{issue}"], f"Issue #{issue}")
    if not isinstance(payload, dict) or payload.get("number") not in (None, issue):
        raise NativeV2Error(f"Issue #{issue} identity unreadable")
    return payload


def fetch_open_prs() -> list[dict[str, Any]]:
    raw = _paged("pulls?state=open", "open PR snapshot")
    out: list[dict[str, Any]] = []
    for pr in raw:
        head = pr.get("head") or {}
        base = pr.get("base") or {}
        head_repo = (head.get("repo") or {}).get("full_name")
        if (not isinstance(pr.get("number"), int)
                or not head.get("ref") or not head.get("sha")
                or head_repo != FULL_REPO):
            raise NativeV2Error("open PR snapshot contains incomplete/foreign PR identity")
        head_sha = str(head["sha"]).lower()
        if not _SHA_RE.fullmatch(head_sha):
            raise NativeV2Error("open PR snapshot contains invalid head SHA")
        out.append({
            "number": int(pr["number"]),
            "branch": str(head["ref"]),
            "head_sha": head_sha,
            "base": str(base.get("ref") or ""),
            "body": str(pr.get("body") or ""),
        })
    return out


def fetch_branches() -> dict[str, str]:
    raw = _paged("branches", "branch snapshot")
    out: dict[str, str] = {}
    for item in raw:
        name = item.get("name")
        sha = str((item.get("commit") or {}).get("sha") or "").lower()
        if not isinstance(name, str) or not name or not _SHA_RE.fullmatch(sha):
            raise NativeV2Error("branch snapshot contains incomplete branch identity")
        if name in out and out[name] != sha:
            raise NativeV2Error(f"branch snapshot duplicate conflict: {name}")
        out[name] = sha
    return out


def fetch_remote_main_sha() -> str:
    """Compatibility name: read the configured remote default-branch tip."""
    payload = _json(
        ["gh", "api", f"repos/{FULL_REPO}/commits/{DEFAULT_BRANCH}"],
        f"remote configured default branch {DEFAULT_BRANCH!r}")
    sha = str(payload.get("sha") if isinstance(payload, dict) else "").lower()
    if not _SHA_RE.fullmatch(sha):
        raise NativeV2Error(
            f"remote configured default branch {DEFAULT_BRANCH!r} SHA unreadable")
    return sha


def fetch_comments(issue: int) -> list[dict[str, Any]]:
    return _paged(f"issues/{issue}/comments", f"Issue #{issue} comments")


def _unique_line(body: str, key: str) -> str | None:
    values: list[str] = []
    for raw in body.splitlines():
        text = raw.strip().lstrip("-").strip()
        if text.startswith(key):
            value = text[len(key):].strip().strip("`")
            if value:
                values.append(value)
    if len(values) != 1:
        return None
    return values[0]


def parse_static_contract(body: str) -> dict[str, Any] | None:
    work_type = _unique_line(body, "Work Type:")
    stage = _unique_line(body, "Product Stage:")
    version = _unique_line(body, "Product Version:")
    owner_gate = _unique_line(body, "Owner Gate:")
    parent_values: list[int] = []
    for raw in body.splitlines():
        if raw.strip().startswith("Parent WBS:"):
            found = re.findall(r"#?(\d+)", raw)
            if len(found) == 1:
                parent_values.append(int(found[0]))
            else:
                return None
    parent = parent_values[0] if len(parent_values) == 1 else None
    if not all((work_type, stage, version, owner_gate, parent)):
        return None
    # S2-B3 (Q14) static execution facts: these are plain body lines (NOT the
    # executable v1 marker), so the gate stays valid after executable-v1
    # migration removal.  Zero or ambiguous roles fail closed downstream.
    execution_roles = [value.strip() for value in
                       (_unique_line(body, "Execution Role:") or "").split(",")
                       if value.strip()]
    developer_closure = _unique_line(body, "Developer Closure:")
    return {
        "work_type": work_type,
        "product_stage": stage,
        "product_version": version,
        "owner_gate": owner_gate,
        "parent_wbs_number": parent,
        "execution_roles": execution_roles,
        "developer_closure": developer_closure,
    }


#: S2-B3 (Q14): the only execution role that may take a Native-v2 candidate
#: through the ordinary writable closure, and the only accepted closure
#: statement.  Both are static body facts, valid after executable-v1 removal.
DEVELOPER_EXECUTION_ROLE = "HR-DEV-01"
DEVELOPER_CLOSURE_STATEMENT = "Result v2 / waiting-review"


def developer_closable_contract(expected: dict[str, Any] | None) -> tuple[bool, str]:
    """Q14 static admission gate for the actual Native-v2 candidate path.

    Enforces AtomicTask + exactly one Developer execution role + the canonical
    ``Developer Closure: Result v2 / waiting-review`` statement, using static
    body facts only (Work Control v2 19-field surface untouched; valid after
    executable-v1 migration removal).
    """
    if not isinstance(expected, dict):
        return False, "Q14: static contract unreadable"
    if str(expected.get("work_type", "")).strip() != "AtomicTask":
        return False, "Q14: work type is not AtomicTask"
    roles = expected.get("execution_roles") or []
    if len(roles) != 1:
        return False, (f"Q14: expected exactly one execution role, found "
                       f"{len(roles)}")
    if roles[0] != DEVELOPER_EXECUTION_ROLE:
        return False, (f"Q14: execution role {roles[0]!r} is not "
                       f"{DEVELOPER_EXECUTION_ROLE!r}")
    if str(expected.get("developer_closure") or "").strip() != \
            DEVELOPER_CLOSURE_STATEMENT:
        return False, ("Q14: Developer Closure must be "
                       f"{DEVELOPER_CLOSURE_STATEMENT!r}")
    return True, "Q14: developer-closable"


def structural_admission(issue: int, body: str) -> wc.StructuralAdmissionResult:
    expected = parse_static_contract(body)
    if expected is None:
        return wc.StructuralAdmissionResult(False, wc.GATE_ST_UNREADABLE,
                                            "static Owner contract missing/ambiguous")
    try:
        facts = ra.collect_project_admission(
            issue, PROJECT_NUMBER, parent_issue=int(expected["parent_wbs_number"]),
            repo=FULL_REPO, gh_cmd=_gh, owner=OWNER, owner_kind="user",
            field_titles=PROJECT_FIELD_TITLES)
    except tt.TRANSPORT_EXCEPTIONS as exc:
        # S2-B7: decode/codepage/transport/tooling failures fail closed as a
        # TECHNICAL classification -- never as an Owner Gate verdict.
        report = tt.classify(exc)
        return wc.StructuralAdmissionResult(False, report["code"], report["reason"])
    except ra.ReadyAdmissionError as exc:
        report = tt.classify(exc)
        if report["class"] in (tt.CLASS_DECODE, tt.CLASS_TRANSPORT):
            return wc.StructuralAdmissionResult(False, report["code"],
                                                report["reason"])
        return wc.StructuralAdmissionResult(False, wc.GATE_ST_UNREADABLE, str(exc))
    result = wc.structural_admission(expected, facts)
    if result.code == wc.GATE_ST_OWNER_GATE:
        # canonical Owner Gate BLOCK: produced only from readable live facts
        report = tt.canonical_owner_gate_block(result.reason)
    return result


def canonical_branch(issue: int, route: str) -> str:
    """Registry-derived branch for a fresh Native-v2 delivery."""
    try:
        return PROFILE.canonical_branch(route, issue)
    except NativeV2ProfileError as exc:
        raise NativeV2Error(str(exc)) from exc


def _associated_prs(issue: int, branch: str,
                    all_open_prs: list[dict[str, Any]]) -> list[dict[str, Any]]:
    relation = re.compile(
        rf"(?i)(?:close[sd]?|fix(?:e[sd])?|resolve[sd]?|refs?)\s*#\s*{issue}\b")
    suffix = re.compile(rf"(?:^|[-_/]){issue}(?:$|[-_/])")
    return [p for p in all_open_prs
            if p["branch"] == branch
            or relation.search(p.get("body") or "")
            or suffix.search(p["branch"])]


def resolve_delivery_branch(issue: int, route: str,
                            all_open_prs: list[dict[str, Any]]) -> str:
    """Use live unique existing delivery branch, else fresh branch policy.

    This preserves an in-flight pre-cutover PR/branch without moving branch
    identity into Work Control. Multiple associated PRs remain visible to the
    resolver and fail closed.
    """
    default = canonical_branch(issue, route)
    related = _associated_prs(issue, default, all_open_prs)
    if len(related) == 1:
        return str(related[0]["branch"])
    return default


def _extract_blocks(comments: list[dict[str, Any]], marker: str,
                    object_name: str) -> tuple[bool, list[dict[str, Any]]]:
    out: list[dict[str, Any]] = []
    for comment in comments:
        body = str(comment.get("body") or "")
        if marker not in body:
            continue
        if body.count(marker) != 1:
            return False, []
        tail = body.split(marker, 1)[1]
        match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
        if not match:
            return False, []
        try:
            wrapper = json.loads(match.group(1))
        except json.JSONDecodeError:
            return False, []
        value = wrapper.get(object_name)
        if not isinstance(value, dict):
            return False, []
        normalized = dict(value)
        normalized["comment_id"] = comment.get("id")
        out.append(normalized)
    return True, out


#: S2-B2: the normal success terminal for an Issue dependency is
#: ``closed`` with ``state_reason == "completed"``.  The Work Control static
#: contract may explicitly declare additional accepted terminals via the
#: existing ``dependencies`` map (e.g. ``accepted_issue_terminals``); nothing
#: else (not_planned / duplicate / missing state_reason / unknown) satisfies a
#: normal success dependency, and unreadable facts fail closed.
NORMAL_ISSUE_DEPENDENCY_TERMINAL = "completed"


def dependency_status(control: wc.WorkControlV2) -> tuple[bool, bool | None]:
    deps = control.dependencies
    issues = deps.get("issues") or []
    prs = deps.get("prs") or []
    accepted = {str(t).strip() for t in
                (deps.get("accepted_issue_terminals") or [])
                if str(t).strip()}
    satisfied = True
    try:
        for number in issues:
            payload = _json(["gh", "api", f"repos/{FULL_REPO}/issues/{int(number)}"],
                            f"dependency Issue #{number}")
            if not isinstance(payload, dict) or "pull_request" in payload:
                return False, None
            if payload.get("state") != "closed":
                satisfied = False
                continue
            state_reason = payload.get("state_reason")
            terminal = str(state_reason).strip() if state_reason else ""
            if terminal != NORMAL_ISSUE_DEPENDENCY_TERMINAL and terminal not in accepted:
                satisfied = False
        for number in prs:
            payload = _json(["gh", "api", f"repos/{FULL_REPO}/pulls/{int(number)}"],
                            f"dependency PR #{number}")
            if not isinstance(payload, dict):
                return False, None
            satisfied = satisfied and bool(payload.get("merged_at"))
    except (NativeV2Error, TypeError, ValueError):
        return False, None
    return True, bool(satisfied)


def ancestry_status(base_sha: str, head_sha: str) -> tuple[bool, bool | None]:
    if not _SHA_RE.fullmatch(base_sha or "") or not _SHA_RE.fullmatch(head_sha or ""):
        return False, None
    try:
        payload = _json(["gh", "api", f"repos/{FULL_REPO}/compare/{base_sha}...{head_sha}"],
                        "Git ancestry compare")
    except NativeV2Error:
        return False, None
    status = payload.get("status") if isinstance(payload, dict) else None
    if status not in {"ahead", "identical", "behind", "diverged"}:
        return False, None
    return True, status in {"ahead", "identical"}


def _ancestry_base(control: wc.WorkControlV2, claims: list[dict[str, Any]],
                   branch_head: str | None, fallback_main: str) -> tuple[bool, str | None]:
    health = wc.claim_health_status(claims, control.dispatch_id)
    if health.conflict:
        return False, None
    if health.original_start_sha:
        return True, health.original_start_sha
    if control.mode == wc.MODE_CORRECTION:
        reviewed = str((control.correction or {}).get("reviewed_head") or "").lower()
        return (_SHA_RE.fullmatch(reviewed) is not None), reviewed
    if branch_head and _SHA_RE.fullmatch(str(branch_head)):
        return True, str(branch_head).lower()
    if _SHA_RE.fullmatch(fallback_main or ""):
        return True, fallback_main.lower()
    return False, None


def collect_candidate_facts(issue: dict[str, Any], control: wc.WorkControlV2,
                            *, all_open_prs: list[dict[str, Any]], branches: dict[str, str],
                            ancestry_base_sha: str) -> CandidateFacts:
    number = int(issue["number"])
    body = str(issue.get("body") or "")
    branch = resolve_delivery_branch(number, control.route, all_open_prs)
    admission = structural_admission(number, body)
    dep_readable, deps_met = dependency_status(control)
    try:
        comments = fetch_comments(number)
        claim_readable, claims = _extract_blocks(comments, CLAIM_MARKER, "huayan_claim")
        result_readable, results = _extract_blocks(comments, RESULT_MARKER, "huayan_result")
    except NativeV2Error:
        claim_readable, result_readable, claims, results = False, False, [], []
    related = _associated_prs(number, branch, all_open_prs)
    branch_exists = branch in branches
    branch_head = branches.get(branch)
    branch_readable = not related or branch_exists
    if related and branch_exists:
        if any(p.get("branch") == branch and p.get("head_sha") != branch_head for p in related):
            branch_readable = False

    base_readable, required_base = _ancestry_base(
        control, claims if claim_readable else [],
        str(branch_head) if branch_head else None, ancestry_base_sha)
    ancestry_readable, ancestry = True, True
    if branch_exists:
        if not base_readable or not required_base:
            ancestry_readable, ancestry = False, None
        else:
            ancestry_readable, ancestry = ancestry_status(required_base, str(branch_head))
    elif related:
        ancestry_readable, ancestry = False, None

    return CandidateFacts(
        admission=admission,
        dependency_facts_readable=dep_readable,
        dependencies_met=deps_met,
        claim_facts_readable=claim_readable,
        claims=claims,
        result_facts_readable=result_readable,
        results=results,
        pr_facts_readable=True,
        open_prs=related,
        branch_facts_readable=branch_readable,
        branch_exists=branch_exists,
        ancestry_facts_readable=ancestry_readable,
        ancestry_proven=ancestry,
        delivery_branch=branch,
        delivery_branch_head=str(branch_head).lower() if branch_head else None,
    )


def resolver_input(issue: dict[str, Any], control: wc.WorkControlV2,
                   facts: CandidateFacts, *, agent_id: str, profile: str | None) -> wc.ResolverInput:
    return wc.ResolverInput(
        control=control,
        control_code=wc.WC2_OK,
        control_diagnosis="",
        admission=facts.admission,
        dependency_facts_readable=facts.dependency_facts_readable,
        dependencies_met=facts.dependencies_met,
        claim_facts_readable=facts.claim_facts_readable,
        claims=facts.claims,
        result_facts_readable=facts.result_facts_readable,
        results=facts.results,
        pr_facts_readable=facts.pr_facts_readable,
        open_prs=facts.open_prs,
        branch_facts_readable=facts.branch_facts_readable,
        canonical_branch_exists=facts.branch_exists,
        ancestry_facts_readable=facts.ancestry_facts_readable,
        ancestry_proven=facts.ancestry_proven,
        canonical_branch=facts.delivery_branch,
        default_branch=DEFAULT_BRANCH,
        agent_id=agent_id,
        profile=profile,
    )


def build_native_queue(issues: list[dict[str, Any]]) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    candidates: list[dict[str, Any]] = []
    excluded: list[dict[str, Any]] = []
    for issue in issues:
        number = issue.get("number")
        body = str(issue.get("body") or "")
        control, code, diag = wc.parse_work_control(body)
        if control is None:
            if wc.V2_MARKER in body:
                excluded.append({"issue": number, "code": code, "reason": diag})
            continue
        if control.issue != number:
            excluded.append({"issue": number, "code": wc.WC2_MALFORMED,
                             "reason": "Work Control issue identity mismatch"})
            continue
        if control.state != wc.STATE_READY:
            continue
        # S2-B3 (Q14): the actual Native-v2 candidate path enforces the
        # Developer-closable static gate (AtomicTask + exactly one Developer
        # execution role + canonical closure statement) BEFORE a candidate can
        # become executable.  Static/v2 facts only; valid after executable-v1
        # migration removal.  Rejected candidates stay visible as exclusions.
        closable, q14_reason = developer_closable_contract(
            parse_static_contract(body))
        if not closable:
            excluded.append({"issue": number, "code": "GATE-Q14",
                             "reason": q14_reason})
            continue
        candidates.append({
            "issue": int(number), "priority": control.priority,
            "queue_order": control.queue_order, "control": control,
        })
    return wc.native_queue(candidates), excluded


def _comment(issue: int, body: str, context: str) -> dict[str, Any]:
    payload = _json(["gh", "api", f"repos/{FULL_REPO}/issues/{issue}/comments",
                     "-X", "POST", "-f", f"body={body}"], context)
    if not isinstance(payload, dict) or not payload.get("id"):
        raise NativeV2Error(f"{context}: comment write/readback missing id")
    return payload


def publish_claim(issue: int, control: wc.WorkControlV2, agent_id: str,
                  start_sha: str, lease_hours: int = 2) -> dict[str, Any]:
    if not _SHA_RE.fullmatch(start_sha):
        raise NativeV2Error("Claim start_sha must be exact 40-hex SHA")
    if lease_hours <= 0:
        raise NativeV2Error("Claim lease_hours must be positive")
    now = datetime.now(timezone.utc)
    claim = {
        "schema_version": 2,
        "claim_id": str(uuid.uuid4()),
        "issue": issue,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "agent_id": agent_id,
        "claimed_at": now.isoformat(),
        "lease_until": (now + timedelta(hours=lease_hours)).isoformat(),
        "round": control.round,
        "start_sha": start_sha.lower(),
    }
    body = CLAIM_MARKER + "\n```json\n" + json.dumps(
        {"huayan_claim": claim}, ensure_ascii=False, indent=2) + "\n```"
    _comment(issue, body, f"Issue #{issue} Claim v2")
    return claim


def _expected_claim_start(control: wc.WorkControlV2, decision_mode: str,
                         remote_main_sha: str, delivery_branch_head: str | None,
                         claims: list[dict[str, Any]]) -> tuple[str, bool]:
    """Return immutable current-dispatch start SHA and whether this is its first Claim."""
    health = wc.claim_health_status(claims, control.dispatch_id)
    if health.conflict:
        raise NativeV2Error(health.conflict)
    if health.original_start_sha:
        return health.original_start_sha, False
    if decision_mode == wc.MODE_CORRECTION:
        reviewed = str((control.correction or {}).get("reviewed_head") or "").lower()
        if not _SHA_RE.fullmatch(reviewed):
            raise NativeV2Error("correction Work Control lacks exact reviewed_head")
        return reviewed, True
    if decision_mode == wc.MODE_RESUME:
        head = str(delivery_branch_head or "").lower()
        if not _SHA_RE.fullmatch(head):
            raise NativeV2Error("first resume Claim requires exact live delivery branch head")
        return head, True
    if decision_mode != wc.MODE_FRESH:
        raise NativeV2Error(f"unsupported Claim start mode: {decision_mode!r}")
    if not _SHA_RE.fullmatch(remote_main_sha):
        raise NativeV2Error("fresh Claim requires exact remote default-branch SHA")
    return remote_main_sha.lower(), True


def _find_open_issue(issue_number: int, snapshot: list[dict[str, Any]]) -> dict[str, Any]:
    for issue in snapshot:
        if issue.get("number") == issue_number:
            return issue
    raise NativeV2Error(f"Issue #{issue_number} disappeared from OPEN snapshot")


def select_execution(agent_id: str, profile: str | None = None,
                     issue_filter: int | None = None, no_claim: bool = False) -> dict[str, Any]:
    """Native Queue -> pre-resolve -> Claim -> full reread -> same resolver."""
    issues = fetch_open_issues()
    queue, excluded = build_native_queue(issues)
    shared_prs = fetch_open_prs()
    branches = fetch_branches()
    remote_main = fetch_remote_main_sha()
    decisions: list[dict[str, Any]] = []

    for candidate in queue:
        number = candidate["issue"]
        if issue_filter is not None and number != issue_filter:
            continue
        control: wc.WorkControlV2 = candidate["control"]
        try:
            validation_profile = _route_validation_profile(control.route)
            issue = _find_open_issue(number, issues)
            facts = collect_candidate_facts(issue, control, all_open_prs=shared_prs,
                                            branches=branches, ancestry_base_sha=remote_main)
            pre = wc.resolve(resolver_input(issue, control, facts,
                                            agent_id=agent_id, profile=profile))
        except NativeV2Error as exc:
            decisions.append({"issue": number, "pass": "pre-claim", "decision": wc.BLOCK,
                              "code": wc.B_FACTS_UNREADABLE, "reason": str(exc)})
            continue
        decisions.append({"issue": number, "pass": "pre-claim", "decision": pre.kind,
                          "mode": pre.mode, "code": pre.code, "reason": pre.reason})
        if pre.kind != wc.EXECUTE:
            continue

        try:
            expected_start, first_claim = _expected_claim_start(
                control, pre.mode or wc.MODE_FRESH, remote_main,
                facts.delivery_branch_head, facts.claims)
        except NativeV2Error as exc:
            decisions[-1].update(decision=wc.BLOCK, code=wc.B_CLAIM_CONFLICT,
                                 reason=str(exc))
            continue
        health = wc.claim_health_status(facts.claims, control.dispatch_id)
        if health.conflict:
            decisions[-1].update(decision=wc.BLOCK, code=wc.B_CLAIM_CONFLICT,
                                 reason=health.conflict)
            continue
        winner = health.winner
        if winner is not None:
            if winner.get("agent_id") != agent_id:
                continue
            if str(winner.get("start_sha") or "").lower() != expected_start:
                decisions[-1].update(decision=wc.BLOCK, code=wc.B_CLAIM_CONFLICT,
                                     reason="own active Claim start_sha does not match generation start")
                continue
        elif not health.recovery_allowed:
            decisions[-1].update(decision=wc.WAIT, code=wc.B_TASK_HEALTH,
                                 reason="automatic Claim recovery is fenced by task health")
            continue

        if no_claim:
            return {"ok": True, "dry_run": True, "issue": number,
                    "decision": pre.kind, "mode": pre.mode,
                    "dispatch_id": control.dispatch_id,
                    "delivery_branch": facts.delivery_branch,
                    "validation_profile": validation_profile,
                    "start_sha": expected_start,
                    "first_claim": first_claim,
                    "health_timeout_count": health.timeout_count,
                    "excluded": excluded, "decisions": decisions}
        if winner is None:
            publish_claim(number, control, agent_id, expected_start)

        try:
            post_issues = fetch_open_issues()
            post_prs = fetch_open_prs()
            post_branches = fetch_branches()
            post_main = fetch_remote_main_sha()
            if (first_claim and (pre.mode or wc.MODE_FRESH) == wc.MODE_FRESH
                    and post_main != expected_start):
                decisions.append({
                    "issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                    "code": "STALE_BASE_AFTER_CLAIM",
                    "reason": "remote default branch moved after first fresh Claim",
                })
                continue
            post_issue = _find_open_issue(number, post_issues)
            post_control, post_code, post_diag = wc.parse_work_control(
                str(post_issue.get("body") or ""))
            if post_control is None:
                decisions.append({"issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                                  "code": post_code, "reason": post_diag})
                continue
            if (post_control.dispatch_id != control.dispatch_id
                    or post_control.revision != control.revision
                    or post_control.state != control.state):
                decisions.append({"issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                                  "code": "STALE_GENERATION",
                                  "reason": "Work Control revision/state/dispatch changed after Claim"})
                continue
            post_validation_profile = _route_validation_profile(post_control.route)
            if post_validation_profile != validation_profile:
                decisions.append({"issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                                  "code": "STALE_PROFILE_AFTER_CLAIM",
                                  "reason": "route validation profile changed after Claim"})
                continue
            post_facts = collect_candidate_facts(
                post_issue, post_control, all_open_prs=post_prs,
                branches=post_branches, ancestry_base_sha=expected_start)
            if post_facts.delivery_branch != facts.delivery_branch:
                decisions.append({"issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                                  "code": "STALE_DELIVERY_AFTER_CLAIM",
                                  "reason": "delivery branch identity changed after Claim"})
                continue
            post = wc.resolve(resolver_input(post_issue, post_control, post_facts,
                                             agent_id=agent_id, profile=profile))
        except NativeV2Error as exc:
            decisions.append({"issue": number, "pass": "post-claim", "decision": wc.BLOCK,
                              "code": wc.B_FACTS_UNREADABLE, "reason": str(exc)})
            continue

        decisions.append({"issue": number, "pass": "post-claim", "decision": post.kind,
                          "mode": post.mode, "code": post.code, "reason": post.reason})
        if post.kind != wc.EXECUTE:
            continue
        post_health = wc.claim_health_status(post_facts.claims, post_control.dispatch_id)
        if post_health.conflict or post_health.winner is None:
            decisions[-1].update(decision=wc.BLOCK, code=wc.B_CLAIM_CONFLICT,
                                 reason=post_health.conflict or "Claim disappeared after write")
            continue
        post_winner = post_health.winner
        if (post_winner.get("agent_id") != agent_id
                or str(post_winner.get("start_sha") or "").lower() != expected_start):
            decisions[-1].update(decision=wc.BLOCK, code=wc.B_CLAIM_CONFLICT,
                                 reason="post-Claim winner identity/start_sha mismatch")
            continue
        selected = NativeSelection(
            issue=number,
            package_id=post_control.package_id,
            work_goal_id=post_control.work_goal_id,
            dispatch_id=post_control.dispatch_id,
            route=post_control.route,
            executor_profile=post_control.executor_profile,
            validation_profile=post_validation_profile,
            decision=post.kind,
            mode=post.mode or wc.MODE_FRESH,
            canonical_branch=post_facts.delivery_branch,
            claim=post_winner,
            control_revision=post_control.revision,
        )
        return {"ok": True, "selected": selected.as_dict(),
                "excluded": excluded, "decisions": decisions}

    return {"ok": True, "clean_exit": True, "excluded": excluded,
            "decisions": decisions}


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--agent-id", required=True)
    parser.add_argument("--profile", default=None)
    parser.add_argument("--issue", type=int, default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)
    try:
        result = select_execution(args.agent_id, args.profile, args.issue, args.no_claim)
    except (NativeV2Error, NativeV2ProfileError) as exc:
        print(json.dumps({"ok": False, "code": "NATIVE-V2-BLOCK", "reason": str(exc)},
                         ensure_ascii=False, indent=2))
        return 2
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
