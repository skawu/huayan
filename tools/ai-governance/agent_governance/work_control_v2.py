"""Native-v2 Work Control pure core for Huayan AI Development System V3.

This module is intentionally IO-free. GitHub/Project/Git facts are collected by
an adapter and handed to this core. Ordinary execution has one mutable Owner
Authority: exactly one ``huayan-work-control:v2`` block.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from datetime import datetime, timezone
from typing import Any

V2_MARKER = "<!-- huayan-work-control:v2 -->"

EXECUTE = "EXECUTE"
WAIT = "WAIT"
SKIP = "SKIP"
BLOCK = "BLOCK"

MODE_FRESH = "fresh"
MODE_RESUME = "resume"
MODE_CORRECTION = "correction"
MODE_COMPLETED = "completed"

STATE_READY = "ready"
STATE_COMPLETED = "completed"
STATE_BLOCKED = "blocked"

WC2_OK = "WC2-OK"
WC2_MISSING = "WC2-MISSING"
WC2_DUPLICATE = "WC2-DUPLICATE"
WC2_MALFORMED = "WC2-MALFORMED"

GATE_ST_OK = "GATE-ST-OK"
GATE_ST_UNREADABLE = "GATE-ST-201"
GATE_ST_NOT_ADMITTED = "GATE-ST-202"
GATE_ST_DUP_ITEM = "GATE-ST-203"
GATE_ST_WORK_TYPE = "GATE-ST-204"
GATE_ST_STAGE_VERSION = "GATE-ST-205"
GATE_ST_PARENT = "GATE-ST-206"
GATE_ST_OWNER_GATE = "GATE-ST-207"

B_CONTROL_MISSING = "CONTROL_MISSING"
B_CONTROL_MALFORMED = "CONTROL_MALFORMED"
B_CONTROL_DUPLICATE = "CONTROL_DUPLICATE"
B_ADMISSION = "ADMISSION"
B_FACTS_UNREADABLE = "FACTS_UNREADABLE"
B_CLAIM_FOREIGN = "CLAIM_FOREIGN"
B_CLAIM_CONFLICT = "CLAIM_CONFLICT"
B_RESULT_CONFLICT = "RESULT_CONFLICT"
B_STALE_RESULT = "STALE_RESULT"
B_STALE_CORRECTION = "STALE_CORRECTION"
B_WRONG_BASE_PR = "WRONG_BASE_PR"
B_DUPLICATE_PR = "DUPLICATE_PR"
B_NON_ANCESTOR_RESUME = "NON_ANCESTOR_RESUME"

S_STATE = "state-not-ready"
S_PROFILE = "profile-mismatch"
S_ROUTE = "route-missing"
S_DEPENDENCIES = "dependencies-unmet"

W_REVIEW = "review"

_PRIORITY = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
_ALLOWED_MODES = {MODE_FRESH, MODE_RESUME, MODE_CORRECTION, MODE_COMPLETED}
_ALLOWED_STATES = {STATE_READY, STATE_COMPLETED, STATE_BLOCKED}
_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")


@dataclass(frozen=True)
class WorkControlV2:
    issue: int
    work_goal_id: str
    package_id: str
    dispatch_id: str
    state: str
    mode: str
    revision: int
    round: int
    owner_gate: str
    priority: str
    queue_order: int
    route: str
    executor_profile: str
    ready_epoch: str
    ordered_children: list[int] = field(default_factory=list)
    dependencies: dict[str, Any] = field(default_factory=dict)
    base_policy: str = "remote-main-at-claim"
    correction: dict[str, Any] | None = None
    completed_at: str | None = None

    def as_dict(self) -> dict[str, Any]:
        data = {
            "schema_version": 2,
            "issue": self.issue,
            "work_goal_id": self.work_goal_id,
            "package_id": self.package_id,
            "dispatch_id": self.dispatch_id,
            "state": self.state,
            "mode": self.mode,
            "revision": self.revision,
            "round": self.round,
            "owner_gate": self.owner_gate,
            "priority": self.priority,
            "queue_order": self.queue_order,
            "route": self.route,
            "executor_profile": self.executor_profile,
            "ready_epoch": self.ready_epoch,
            "ordered_children": list(self.ordered_children),
            "dependencies": dict(self.dependencies),
            "base_policy": self.base_policy,
            "correction": self.correction,
            "completed_at": self.completed_at,
        }
        return {k: v for k, v in data.items() if v is not None}


@dataclass(frozen=True)
class StructuralAdmissionResult:
    ok: bool
    code: str
    reason: str
    evidence: dict[str, Any] = field(default_factory=dict)


@dataclass(frozen=True)
class ResolverDecision:
    kind: str
    mode: str | None = None
    wait_kind: str | None = None
    code: str | None = None
    reason: str = ""


@dataclass(frozen=True)
class ResolverInput:
    control: WorkControlV2 | None
    control_code: str
    control_diagnosis: str
    admission: StructuralAdmissionResult | None
    dependency_facts_readable: bool
    dependencies_met: bool | None
    claim_facts_readable: bool
    claims: list[dict[str, Any]]
    result_facts_readable: bool
    results: list[dict[str, Any]]
    pr_facts_readable: bool
    open_prs: list[dict[str, Any]]
    branch_facts_readable: bool
    canonical_branch_exists: bool | None
    ancestry_facts_readable: bool
    ancestry_proven: bool | None
    canonical_branch: str
    agent_id: str
    profile: str | None = None


def render_work_control(control: WorkControlV2) -> str:
    return (
        V2_MARKER + "\n```json\n" +
        json.dumps({"huayan_work_control": control.as_dict()}, ensure_ascii=False, indent=2) +
        "\n```"
    )


def parse_work_control(body: str | None) -> tuple[WorkControlV2 | None, str, str]:
    text = body or ""
    count = text.count(V2_MARKER)
    if count == 0:
        return None, WC2_MISSING, "no Work Control v2 marker"
    if count != 1:
        return None, WC2_DUPLICATE, f"expected one Work Control v2 marker, found {count}"
    tail = text.split(V2_MARKER, 1)[1]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        return None, WC2_MALFORMED, "marker present but fenced JSON missing"
    try:
        wrapper = json.loads(match.group(1))
        raw = wrapper.get("huayan_work_control")
        if not isinstance(raw, dict):
            raise ValueError("huayan_work_control object missing")
        if raw.get("schema_version") != 2:
            raise ValueError("schema_version must equal 2")
        required = (
            "issue", "work_goal_id", "package_id", "dispatch_id", "state", "mode",
            "revision", "round", "owner_gate", "priority", "queue_order", "route",
            "executor_profile", "ready_epoch", "ordered_children", "dependencies",
            "base_policy",
        )
        missing = [k for k in required if k not in raw or raw[k] in (None, "")]
        if missing:
            raise ValueError("missing fields: " + ", ".join(missing))
        control = WorkControlV2(
            issue=int(raw["issue"]),
            work_goal_id=str(raw["work_goal_id"]),
            package_id=str(raw["package_id"]),
            dispatch_id=str(raw["dispatch_id"]),
            state=str(raw["state"]),
            mode=str(raw["mode"]),
            revision=int(raw["revision"]),
            round=int(raw["round"]),
            owner_gate=str(raw["owner_gate"]),
            priority=str(raw["priority"]),
            queue_order=int(raw["queue_order"]),
            route=str(raw["route"]),
            executor_profile=str(raw["executor_profile"]),
            ready_epoch=str(raw["ready_epoch"]),
            ordered_children=[int(v) for v in raw.get("ordered_children") or []],
            dependencies=dict(raw.get("dependencies") or {}),
            base_policy=str(raw["base_policy"]),
            correction=raw.get("correction"),
            completed_at=raw.get("completed_at"),
        )
        _validate_control(control)
        return control, WC2_OK, ""
    except (ValueError, TypeError, json.JSONDecodeError) as exc:
        return None, WC2_MALFORMED, str(exc)


def _validate_control(control: WorkControlV2) -> None:
    if control.issue <= 0:
        raise ValueError("issue must be positive")
    if control.revision <= 0 or control.round <= 0:
        raise ValueError("revision and round must be positive")
    if control.state not in _ALLOWED_STATES:
        raise ValueError(f"unsupported state {control.state!r}")
    if control.mode not in _ALLOWED_MODES:
        raise ValueError(f"unsupported mode {control.mode!r}")
    if control.state == STATE_COMPLETED and control.mode != MODE_COMPLETED:
        raise ValueError("completed state requires completed mode")
    if control.state == STATE_READY and control.mode == MODE_COMPLETED:
        raise ValueError("ready state cannot use completed mode")
    if control.priority not in _PRIORITY:
        raise ValueError(f"unsupported priority {control.priority!r}")
    for name in ("work_goal_id", "package_id", "dispatch_id", "route",
                 "executor_profile", "ready_epoch", "base_policy"):
        if not getattr(control, name).strip():
            raise ValueError(f"{name} must be non-empty")


def structural_admission(expected: dict[str, Any], facts: Any | None) -> StructuralAdmissionResult:
    if facts is None:
        return StructuralAdmissionResult(False, GATE_ST_UNREADABLE, "Project/native-parent facts unreadable")
    if str(expected.get("owner_gate", "")).strip().lower() not in {"approved", "not-required"}:
        return StructuralAdmissionResult(False, GATE_ST_OWNER_GATE, "Owner Gate is not executable")
    if getattr(facts, "item_count", 0) == 0:
        return StructuralAdmissionResult(False, GATE_ST_NOT_ADMITTED, "Issue not admitted to canonical Project")
    if getattr(facts, "item_count", 0) != 1:
        return StructuralAdmissionResult(False, GATE_ST_DUP_ITEM, "Issue has duplicate Project items")
    if (getattr(facts, "work_type", None) or "").strip() != str(expected["work_type"]).strip():
        return StructuralAdmissionResult(False, GATE_ST_WORK_TYPE, "WorkType mismatch")
    stage_ok = (getattr(facts, "product_stage", None) or "").strip() == str(expected["product_stage"]).strip()
    version_ok = (getattr(facts, "product_version", None) or "").strip() == str(expected["product_version"]).strip()
    if not (stage_ok and version_ok):
        return StructuralAdmissionResult(False, GATE_ST_STAGE_VERSION, "Product Stage/Version mismatch")
    parent = int(expected["parent_wbs_number"])
    if getattr(facts, "parent_item_count", 0) < 1:
        return StructuralAdmissionResult(False, GATE_ST_PARENT, "Parent WBS not admitted")
    if getattr(facts, "parent_issue", None) != parent or getattr(facts, "github_parent_number", None) != parent:
        return StructuralAdmissionResult(False, GATE_ST_PARENT, "native Parent WBS mismatch")
    return StructuralAdmissionResult(True, GATE_ST_OK, "structural admission PASS")


def native_queue(candidates: list[dict[str, Any]]) -> list[dict[str, Any]]:
    return sorted(
        candidates,
        key=lambda c: (_PRIORITY.get(str(c.get("priority")), 99), int(c.get("queue_order", 0)), int(c.get("issue", 0))),
    )


def _parse_time(value: str) -> datetime:
    text = value.replace("Z", "+00:00")
    dt = datetime.fromisoformat(text)
    return dt if dt.tzinfo else dt.replace(tzinfo=timezone.utc)


def active_claim_winner(claims: list[dict[str, Any]], dispatch_id: str,
                        now: datetime | None = None) -> tuple[dict[str, Any] | None, str | None]:
    """Return deterministic active winner or a conflict diagnosis."""
    now = now or datetime.now(timezone.utc)
    by_id: dict[str, dict[str, Any]] = {}
    for claim in claims:
        if claim.get("dispatch_id") != dispatch_id:
            continue
        required = (
            "claim_id", "issue", "package_id", "agent_id", "claimed_at",
            "lease_until", "round", "start_sha",
        )
        if any(claim.get(k) in (None, "") for k in required):
            return None, "malformed current-dispatch claim"
        if not _SHA_RE.fullmatch(str(claim["start_sha"])):
            return None, "current-dispatch claim start_sha is not exact 40-hex"
        cid = str(claim["claim_id"])
        if cid in by_id and by_id[cid] != claim:
            return None, "conflicting duplicate claim_id"
        by_id[cid] = claim
    active = []
    for claim in by_id.values():
        try:
            if _parse_time(str(claim["lease_until"])) > now:
                active.append(claim)
        except ValueError:
            return None, "invalid claim timestamp"
    if not active:
        return None, None
    try:
        active.sort(key=lambda c: (_parse_time(str(c["claimed_at"])), str(c["claim_id"])))
    except ValueError:
        return None, "invalid claim timestamp"
    return active[0], None


def current_result(results: list[dict[str, Any]], dispatch_id: str) -> tuple[dict[str, Any] | None, str | None]:
    matching = [r for r in results if r.get("dispatch_id") == dispatch_id]
    if not matching:
        return None, None
    required = (
        "result_id", "issue", "work_goal_id", "package_id", "status", "round",
    )
    for item in matching:
        if any(item.get(k) in (None, "") for k in required):
            return None, "malformed Result v2 for current dispatch"
    canonical = matching[0]
    semantic_keys = (
        "issue", "work_goal_id", "package_id", "status", "active_pr", "head_sha", "round",
    )
    for item in matching[1:]:
        if any(item.get(k) != canonical.get(k) for k in semantic_keys):
            return None, "conflicting Result v2 for current dispatch"
    return canonical, None


def resolve(inp: ResolverInput) -> ResolverDecision:
    if inp.control is None:
        code = {
            WC2_DUPLICATE: B_CONTROL_DUPLICATE,
            WC2_MALFORMED: B_CONTROL_MALFORMED,
        }.get(inp.control_code, B_CONTROL_MISSING)
        return ResolverDecision(BLOCK, code=code, reason=inp.control_diagnosis)
    control = inp.control
    if control.state != STATE_READY:
        return ResolverDecision(SKIP, code=S_STATE, reason=f"state={control.state}")
    if inp.admission is None or not inp.admission.ok:
        return ResolverDecision(BLOCK, code=B_ADMISSION,
                                reason=(inp.admission.reason if inp.admission else "admission unreadable"))
    if not control.route:
        return ResolverDecision(SKIP, code=S_ROUTE, reason="route missing")
    if inp.profile and control.executor_profile != inp.profile:
        return ResolverDecision(SKIP, code=S_PROFILE, reason="executor profile mismatch")
    if not inp.dependency_facts_readable or inp.dependencies_met is None:
        return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE, reason="dependency facts unreadable")
    if not inp.dependencies_met:
        return ResolverDecision(SKIP, code=S_DEPENDENCIES, reason="dependencies unmet")
    if not inp.claim_facts_readable or not inp.result_facts_readable or not inp.pr_facts_readable or not inp.branch_facts_readable:
        return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE, reason="Claim/Result/PR/branch facts unreadable")

    winner, claim_error = active_claim_winner(inp.claims, control.dispatch_id)
    if claim_error:
        return ResolverDecision(BLOCK, code=B_CLAIM_CONFLICT, reason=claim_error)
    if winner:
        if (int(winner.get("issue", -1)) != control.issue
                or winner.get("package_id") != control.package_id
                or int(winner.get("round", -1)) != control.round):
            return ResolverDecision(BLOCK, code=B_CLAIM_CONFLICT,
                                    reason="Claim v2 identity does not match current Work Control")
        if winner.get("agent_id") != inp.agent_id:
            return ResolverDecision(BLOCK, code=B_CLAIM_FOREIGN, reason="foreign active Claim v2")

    result, result_error = current_result(inp.results, control.dispatch_id)
    if result_error:
        return ResolverDecision(BLOCK, code=B_RESULT_CONFLICT, reason=result_error)
    if result:
        if (int(result.get("issue", -1)) != control.issue
                or result.get("work_goal_id") != control.work_goal_id
                or result.get("package_id") != control.package_id
                or int(result.get("round", -1)) != control.round):
            return ResolverDecision(BLOCK, code=B_RESULT_CONFLICT,
                                    reason="Result v2 identity does not match current Work Control")

    canonical = [p for p in inp.open_prs if p.get("branch") == inp.canonical_branch]
    others = [p for p in inp.open_prs if p.get("branch") != inp.canonical_branch]
    if others or len(canonical) > 1:
        return ResolverDecision(BLOCK, code=B_DUPLICATE_PR, reason="duplicate/non-canonical open PR")
    pr = canonical[0] if canonical else None
    if pr and pr.get("base") != "main":
        return ResolverDecision(BLOCK, code=B_WRONG_BASE_PR, reason="canonical PR base is not main")

    correction = control.correction or {}
    if control.mode == MODE_CORRECTION:
        if not pr:
            return ResolverDecision(BLOCK, code=B_STALE_CORRECTION, reason="correction requires existing PR")
        if correction.get("pr") != pr.get("number") or correction.get("reviewed_head") != pr.get("head_sha"):
            return ResolverDecision(BLOCK, code=B_STALE_CORRECTION, reason="correction is not bound to exact live PR head")
        return ResolverDecision(EXECUTE, mode=MODE_CORRECTION, reason="exact-head correction dispatch")

    if result:
        if not pr:
            return ResolverDecision(BLOCK, code=B_STALE_RESULT, reason="Result exists without live PR")
        if result.get("head_sha") != pr.get("head_sha") or result.get("active_pr") != pr.get("number"):
            return ResolverDecision(BLOCK, code=B_STALE_RESULT, reason="Result not bound to exact live PR head")
        return ResolverDecision(WAIT, wait_kind=W_REVIEW, reason="current Result awaits Owner review")

    if pr or inp.canonical_branch_exists:
        if not inp.ancestry_facts_readable or inp.ancestry_proven is None:
            return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE, reason="resume ancestry unreadable")
        if not inp.ancestry_proven:
            return ResolverDecision(BLOCK, code=B_NON_ANCESTOR_RESUME, reason="resume branch/head is not descendant of required base")
        return ResolverDecision(EXECUTE, mode=MODE_RESUME, reason="resume existing canonical delivery")

    return ResolverDecision(EXECUTE, mode=MODE_FRESH, reason="fresh execution")
