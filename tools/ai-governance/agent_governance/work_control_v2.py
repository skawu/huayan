"""IO-free Native-v2 Work Control core.

The core contains no repository, Project, Git or network assumptions. Ordinary
execution has exactly one mutable Owner Authority: one ``huayan-work-control:v2``
block. Claim/Result records are append-only evidence; adapter/profile facts are
supplied through ResolverInput and never become task Authority.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from datetime import datetime, timedelta, timezone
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
STATE_BLOCKED = "blocked"
STATE_NEEDS_DECISION = "needs-decision"
STATE_COMPLETED = "completed"
STATE_CANCELLED = "cancelled"
STATE_SUPERSEDED = "superseded"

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
B_TASK_HEALTH = "TASK_HEALTH"
B_FROZEN = "FROZEN_TERMINAL"

S_STATE = "state-not-ready"
S_PROFILE = "profile-mismatch"
S_ROUTE = "route-missing"
S_DEPENDENCIES = "dependencies-unmet"

W_REVIEW = "review"
W_OWNER_ACTION = "owner-action"

_PRIORITY = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
_ALLOWED_MODES = {MODE_FRESH, MODE_RESUME, MODE_CORRECTION, MODE_COMPLETED}
_ALLOWED_STATES = {
    STATE_READY, STATE_BLOCKED, STATE_NEEDS_DECISION,
    STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED,
}
_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")
HEALTH_SLA = timedelta(hours=48)

# Frozen Authority surface. schema_version is serialized, not a dataclass field.
WORK_CONTROL_FIELDS = frozenset({
    "schema_version", "revision", "work_goal_id", "issue", "package_id",
    "state", "dispatch_id", "round", "max_rounds", "mode", "priority",
    "queue_order", "executor_profile", "route", "dependencies", "base_policy",
    "owner_gate", "planned_exit", "correction",
})


@dataclass(frozen=True)
class WorkControlV2:
    revision: int
    work_goal_id: str
    issue: int
    package_id: str
    state: str
    dispatch_id: str
    round: int
    max_rounds: int
    mode: str
    priority: str
    queue_order: int
    executor_profile: str
    route: str
    dependencies: dict[str, Any]
    base_policy: str
    owner_gate: str
    planned_exit: str
    correction: dict[str, Any] | None

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema_version": 2,
            "revision": self.revision,
            "work_goal_id": self.work_goal_id,
            "issue": self.issue,
            "package_id": self.package_id,
            "state": self.state,
            "dispatch_id": self.dispatch_id,
            "round": self.round,
            "max_rounds": self.max_rounds,
            "mode": self.mode,
            "priority": self.priority,
            "queue_order": self.queue_order,
            "executor_profile": self.executor_profile,
            "route": self.route,
            "dependencies": dict(self.dependencies),
            "base_policy": self.base_policy,
            "owner_gate": self.owner_gate,
            "planned_exit": self.planned_exit,
            "correction": self.correction,
        }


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
    default_branch: str | None = None
    profile: str | None = None


@dataclass(frozen=True)
class ClaimHealth:
    winner: dict[str, Any] | None
    conflict: str | None
    timeout_count: int
    recovery_allowed: bool
    original_start_sha: str | None
    health_epoch_start: datetime | None
    health_deadline: datetime | None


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
        if set(wrapper) != {"huayan_work_control"}:
            raise ValueError("Work Control wrapper must contain exactly huayan_work_control")
        raw = wrapper["huayan_work_control"]
        if not isinstance(raw, dict):
            raise ValueError("huayan_work_control object missing")
        if set(raw) != WORK_CONTROL_FIELDS:
            missing = sorted(WORK_CONTROL_FIELDS - set(raw))
            extra = sorted(set(raw) - WORK_CONTROL_FIELDS)
            raise ValueError(f"Work Control field surface mismatch missing={missing} extra={extra}")
        if raw["schema_version"] != 2:
            raise ValueError("schema_version must equal 2")
        control = WorkControlV2(
            revision=int(raw["revision"]),
            work_goal_id=str(raw["work_goal_id"]),
            issue=int(raw["issue"]),
            package_id=str(raw["package_id"]),
            state=str(raw["state"]),
            dispatch_id=str(raw["dispatch_id"]),
            round=int(raw["round"]),
            max_rounds=int(raw["max_rounds"]),
            mode=str(raw["mode"]),
            priority=str(raw["priority"]),
            queue_order=int(raw["queue_order"]),
            executor_profile=str(raw["executor_profile"]),
            route=str(raw["route"]),
            dependencies=dict(raw["dependencies"]),
            base_policy=str(raw["base_policy"]),
            owner_gate=str(raw["owner_gate"]),
            planned_exit=str(raw["planned_exit"]),
            correction=raw["correction"],
        )
        _validate_control(control)
        return control, WC2_OK, ""
    except (ValueError, TypeError, json.JSONDecodeError, KeyError) as exc:
        return None, WC2_MALFORMED, str(exc)


def _validate_control(control: WorkControlV2) -> None:
    if control.issue <= 0:
        raise ValueError("issue must be positive")
    if control.revision <= 0:
        raise ValueError("revision must be positive")
    if control.max_rounds <= 0 or control.max_rounds > 5:
        raise ValueError("max_rounds must be in [1,5]")
    if control.round <= 0 or control.round > control.max_rounds:
        raise ValueError("round must be positive and <= max_rounds")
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
    if control.owner_gate.strip().lower() not in {"approved", "not-required"}:
        raise ValueError("owner_gate is not executable")
    for name in (
        "work_goal_id", "package_id", "dispatch_id", "route", "executor_profile",
        "base_policy", "planned_exit",
    ):
        if not getattr(control, name).strip():
            raise ValueError(f"{name} must be non-empty")
    if set(control.dependencies) != {"issues", "prs"}:
        raise ValueError("dependencies must contain exactly issues and prs")
    for key in ("issues", "prs"):
        values = control.dependencies[key]
        if not isinstance(values, list) or any(
            isinstance(v, bool) or not isinstance(v, int) or v <= 0 for v in values
        ):
            raise ValueError(f"dependencies.{key} must be positive integer list")
        if len(values) != len(set(values)):
            raise ValueError(f"dependencies.{key} contains duplicates")
    if set(control.dependencies["issues"]) & set(control.dependencies["prs"]):
        raise ValueError("dependency number cannot be both Issue and PR")
    if control.mode == MODE_CORRECTION:
        if not isinstance(control.correction, dict) or set(control.correction) != {
            "pr", "reviewed_head", "instruction_ref"
        }:
            raise ValueError("correction mode requires exact correction binding")
        if (isinstance(control.correction["pr"], bool)
                or not isinstance(control.correction["pr"], int)
                or control.correction["pr"] <= 0):
            raise ValueError("correction.pr must be positive integer")
        if not _SHA_RE.fullmatch(str(control.correction["reviewed_head"])):
            raise ValueError("correction.reviewed_head must be exact 40-hex")
        if not str(control.correction["instruction_ref"]).strip():
            raise ValueError("correction.instruction_ref must be non-empty")
    elif control.correction is not None:
        raise ValueError("non-correction mode requires correction=null")


def structural_admission(expected: dict[str, Any], facts: Any | None) -> StructuralAdmissionResult:
    if facts is None:
        return StructuralAdmissionResult(False, GATE_ST_UNREADABLE,
                                         "Project/native-parent facts unreadable")
    if str(expected.get("owner_gate", "")).strip().lower() not in {"approved", "not-required"}:
        return StructuralAdmissionResult(False, GATE_ST_OWNER_GATE, "Owner Gate is not executable")
    if getattr(facts, "item_count", 0) == 0:
        return StructuralAdmissionResult(False, GATE_ST_NOT_ADMITTED,
                                         "Issue not admitted to canonical Project")
    if getattr(facts, "item_count", 0) != 1:
        return StructuralAdmissionResult(False, GATE_ST_DUP_ITEM,
                                         "Issue has duplicate Project items")
    if (getattr(facts, "work_type", None) or "").strip() != str(expected["work_type"]).strip():
        return StructuralAdmissionResult(False, GATE_ST_WORK_TYPE, "WorkType mismatch")
    stage_ok = (getattr(facts, "product_stage", None) or "").strip() == str(expected["product_stage"]).strip()
    version_ok = (getattr(facts, "product_version", None) or "").strip() == str(expected["product_version"]).strip()
    if not (stage_ok and version_ok):
        return StructuralAdmissionResult(False, GATE_ST_STAGE_VERSION,
                                         "Product Stage/Version mismatch")
    parent = int(expected["parent_wbs_number"])
    if getattr(facts, "parent_item_count", 0) < 1:
        return StructuralAdmissionResult(False, GATE_ST_PARENT, "Parent WBS not admitted")
    if getattr(facts, "parent_issue", None) != parent or getattr(facts, "github_parent_number", None) != parent:
        return StructuralAdmissionResult(False, GATE_ST_PARENT, "native Parent WBS mismatch")
    return StructuralAdmissionResult(True, GATE_ST_OK, "structural admission PASS")


def native_queue(candidates: list[dict[str, Any]]) -> list[dict[str, Any]]:
    return sorted(
        candidates,
        key=lambda c: (
            _PRIORITY.get(str(c.get("priority")), 99),
            int(c.get("queue_order", 0)), int(c.get("issue", 0)),
        ),
    )


def _parse_time(value: str) -> datetime:
    dt = datetime.fromisoformat(value.replace("Z", "+00:00"))
    return dt if dt.tzinfo else dt.replace(tzinfo=timezone.utc)


def _claim_records(claims: list[dict[str, Any]], dispatch_id: str) -> tuple[list[dict[str, Any]], str | None]:
    by_id: dict[str, dict[str, Any]] = {}
    for claim in claims:
        if claim.get("dispatch_id") != dispatch_id:
            continue
        required = (
            "schema_version", "claim_id", "issue", "package_id", "dispatch_id",
            "agent_id", "claimed_at", "lease_until", "round", "start_sha",
        )
        if any(claim.get(k) in (None, "") for k in required):
            return [], "malformed current-dispatch Claim v2"
        if claim.get("schema_version") != 2:
            return [], "Claim v2 schema_version must equal 2"
        if "remote_main_sha" in claim:
            return [], "Claim v2 remote_main_sha alias is forbidden"
        if not _SHA_RE.fullmatch(str(claim["start_sha"])):
            return [], "current-dispatch Claim start_sha is not exact 40-hex"
        try:
            claimed = _parse_time(str(claim["claimed_at"]))
            lease = _parse_time(str(claim["lease_until"]))
        except (TypeError, ValueError):
            return [], "invalid Claim v2 timestamp"
        if lease <= claimed:
            return [], "Claim v2 lease_until must be after claimed_at"
        cid = str(claim["claim_id"])
        normalized = dict(claim)
        normalized["_claimed"] = claimed
        normalized["_lease"] = lease
        prior = by_id.get(cid)
        if prior is not None:
            p = {k: v for k, v in prior.items() if not k.startswith("_") and k != "comment_id"}
            n = {k: v for k, v in normalized.items() if not k.startswith("_") and k != "comment_id"}
            if p != n:
                return [], "conflicting duplicate claim_id"
            continue
        by_id[cid] = normalized
    ordered = sorted(by_id.values(), key=lambda c: (c["_claimed"], str(c["claim_id"])))
    return ordered, None


def claim_health_status(claims: list[dict[str, Any]], dispatch_id: str,
                        now: datetime | None = None) -> ClaimHealth:
    """Derive lease occupancy and two 48h health epochs from Claim history."""
    now = now or datetime.now(timezone.utc)
    records, conflict = _claim_records(claims, dispatch_id)
    if conflict:
        return ClaimHealth(None, conflict, 0, False, None, None, None)
    if not records:
        return ClaimHealth(None, None, 0, True, None, None, None)

    original_start = str(records[0]["start_sha"]).lower()
    if any(str(c["start_sha"]).lower() != original_start for c in records):
        return ClaimHealth(None, "same-dispatch Claim start_sha drift", 0,
                           False, original_start, None, None)

    epoch0_start = records[0]["_claimed"]
    epoch0_deadline = epoch0_start + HEALTH_SLA
    epoch1 = next((c for c in records if c["_claimed"] >= epoch0_deadline), None)

    if epoch1 is None:
        timeout_count = 1 if now >= epoch0_deadline else 0
        epoch_start = epoch0_start
        deadline = epoch0_deadline
        epoch_records = [c for c in records if c["_claimed"] < epoch0_deadline]
    else:
        epoch1_start = epoch1["_claimed"]
        epoch1_deadline = epoch1_start + HEALTH_SLA
        if any(c["_claimed"] >= epoch1_deadline for c in records):
            return ClaimHealth(None, "third automatic health-recovery Claim is forbidden",
                               2, False, original_start, epoch1_start, epoch1_deadline)
        timeout_count = 2 if now >= epoch1_deadline else 1
        epoch_start = epoch1_start
        deadline = epoch1_deadline
        epoch_records = [c for c in records if epoch1_start <= c["_claimed"] < epoch1_deadline]

    active = [c for c in epoch_records if c["_lease"] > now and now < deadline]
    winner = None
    if active:
        winner = min(active, key=lambda c: (c["_claimed"], str(c["claim_id"])))
        winner = {k: v for k, v in winner.items() if not k.startswith("_")}
    recovery_allowed = winner is None and timeout_count < 2
    return ClaimHealth(winner, None, timeout_count, recovery_allowed,
                       original_start, epoch_start, deadline)


def active_claim_winner(claims: list[dict[str, Any]], dispatch_id: str,
                        now: datetime | None = None) -> tuple[dict[str, Any] | None, str | None]:
    health = claim_health_status(claims, dispatch_id, now=now)
    return health.winner, health.conflict


def current_result(results: list[dict[str, Any]], dispatch_id: str) -> tuple[dict[str, Any] | None, str | None]:
    matching = [r for r in results if r.get("dispatch_id") == dispatch_id]
    if not matching:
        return None, None
    required = (
        "schema_version", "result_id", "issue", "work_goal_id", "package_id",
        "dispatch_id", "status", "active_pr", "head_sha", "round", "agent_id", "evidence",
    )
    for item in matching:
        if any(item.get(k) in (None, "") for k in required):
            return None, "malformed Result v2 for current dispatch"
        if item.get("schema_version") != 2 or not _SHA_RE.fullmatch(str(item.get("head_sha"))):
            return None, "malformed Result v2 schema/head"
        if not isinstance(item.get("evidence"), dict) or not item["evidence"]:
            return None, "Result v2 evidence must be non-empty object"
    canonical = matching[0]
    semantic_keys = (
        "issue", "work_goal_id", "package_id", "dispatch_id", "status", "active_pr",
        "head_sha", "round", "agent_id",
    )
    canonical_evidence = json.dumps(canonical["evidence"], ensure_ascii=False, sort_keys=True)
    for item in matching[1:]:
        if (any(item.get(k) != canonical.get(k) for k in semantic_keys)
                or json.dumps(item["evidence"], ensure_ascii=False, sort_keys=True) != canonical_evidence):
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
    if control.state in (STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED):
        # P0-B frozen closure: terminal Work Control states are immutable and
        # may never transition out. BLOCK (not SKIP) signals a hard freeze.
        return ResolverDecision(
            BLOCK, code=B_FROZEN,
            reason=f"terminal frozen state={control.state}; no transition permitted")
    if control.state != STATE_READY:
        return ResolverDecision(SKIP, code=S_STATE, reason=f"state={control.state}")
    if inp.admission is None or not inp.admission.ok:
        return ResolverDecision(BLOCK, code=B_ADMISSION,
                                reason=(inp.admission.reason if inp.admission else "admission unreadable"))
    if not control.route:
        return ResolverDecision(SKIP, code=S_ROUTE, reason="route missing")
    if inp.profile and control.executor_profile != inp.profile:
        return ResolverDecision(SKIP, code=S_PROFILE, reason="executor profile mismatch")
    if not isinstance(inp.default_branch, str) or not inp.default_branch.strip():
        return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE,
                                reason="adapter default branch profile missing")
    if not inp.dependency_facts_readable or inp.dependencies_met is None:
        return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE, reason="dependency facts unreadable")
    if not inp.dependencies_met:
        return ResolverDecision(SKIP, code=S_DEPENDENCIES, reason="dependencies unmet")
    if (not inp.claim_facts_readable or not inp.result_facts_readable
            or not inp.pr_facts_readable or not inp.branch_facts_readable):
        return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE,
                                reason="Claim/Result/PR/branch facts unreadable")

    health = claim_health_status(inp.claims, control.dispatch_id)
    if health.conflict:
        return ResolverDecision(BLOCK, code=B_CLAIM_CONFLICT, reason=health.conflict)
    winner = health.winner
    if winner:
        if (int(winner.get("issue", -1)) != control.issue
                or winner.get("package_id") != control.package_id
                or int(winner.get("round", -1)) != control.round):
            return ResolverDecision(BLOCK, code=B_CLAIM_CONFLICT,
                                    reason="Claim v2 identity does not match current Work Control")
        if winner.get("agent_id") != inp.agent_id:
            return ResolverDecision(BLOCK, code=B_CLAIM_FOREIGN,
                                    reason="foreign active Claim v2")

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
        return ResolverDecision(BLOCK, code=B_DUPLICATE_PR,
                                reason="duplicate/non-canonical open PR")
    pr = canonical[0] if canonical else None
    if pr and pr.get("base") != inp.default_branch:
        return ResolverDecision(BLOCK, code=B_WRONG_BASE_PR,
                                reason="canonical PR base differs from adapter default branch")

    correction = control.correction or {}
    if control.mode == MODE_CORRECTION:
        if not pr:
            return ResolverDecision(BLOCK, code=B_STALE_CORRECTION,
                                    reason="correction requires existing PR")
        if (correction.get("pr") != pr.get("number")
                or correction.get("reviewed_head") != pr.get("head_sha")):
            return ResolverDecision(BLOCK, code=B_STALE_CORRECTION,
                                    reason="correction is not bound to exact live PR head")
        return ResolverDecision(EXECUTE, mode=MODE_CORRECTION,
                                reason="exact-head correction dispatch")

    if result:
        if not pr:
            return ResolverDecision(BLOCK, code=B_STALE_RESULT,
                                    reason="Result exists without live PR")
        if result.get("head_sha") != pr.get("head_sha") or result.get("active_pr") != pr.get("number"):
            return ResolverDecision(BLOCK, code=B_STALE_RESULT,
                                    reason="Result not bound to exact live PR head")
        return ResolverDecision(WAIT, wait_kind=W_REVIEW,
                                reason="current Result awaits Owner review")

    if health.timeout_count >= 2 and health.winner is None:
        return ResolverDecision(WAIT, wait_kind=W_OWNER_ACTION, code=B_TASK_HEALTH,
                                reason="second 48h health epoch expired; Owner action required")

    if pr or inp.canonical_branch_exists:
        if not inp.ancestry_facts_readable or inp.ancestry_proven is None:
            return ResolverDecision(BLOCK, code=B_FACTS_UNREADABLE,
                                    reason="resume ancestry unreadable")
        if not inp.ancestry_proven:
            return ResolverDecision(BLOCK, code=B_NON_ANCESTOR_RESUME,
                                    reason="resume branch/head is not descendant of required base")
        return ResolverDecision(EXECUTE, mode=MODE_RESUME,
                                reason="resume existing canonical delivery")

    return ResolverDecision(EXECUTE, mode=MODE_FRESH, reason="fresh execution")
