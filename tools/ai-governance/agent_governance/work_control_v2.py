"""Native v2 Work Control core (TD19-WBS08-07.9, Issue #2537).

Pure decision/contract core for the V3 Native v2 end-to-end control plane.
This module holds NO network/IO side effects; every function is a pure
transform over facts handed in by an adapter (see ``native_v2.py`` for the
production adapter and ``tests/`` for the production-call-path harness).

Frozen architecture contract (Issue #2535, Option A approved):

* Canonical marker stays ``<!-- huayan-work-control:v2 -->`` (exactly one).
* ONE Owner-only mutable Work Control; one ``dispatch_id`` per execution
  generation; Claim v2 = append-only occupancy evidence; Result v2 =
  immutable Developer result evidence.  No Developer Runtime carrier, no
  independent Correction Authority store, no ``machine-state/v1`` authority.
* Structural Admission is Ready-independent: it MUST NOT require legacy
  ``huayan-execution:v1`` nor any ``state=ready``; it validates only
  exactly-once Project item + Work Type/Product Stage/Product Version exact
  match + Parent WBS admitted + GitHub native parent exact match + present-
  valid executable Owner Gate.
* Native v2 Queue scans OPEN Issues and classifies Work Control v2 directly;
  legacy execution blocks are NOT Queue inputs after cutover.
* resolver_v2 is the ONLY execution-mode decision; it runs before any
  Developer task-body write or Git branch/PR mutation (ordinary Developer
  Task Issue-body PATCH count = 0).
* Top-level resolver decisions <= 4: EXECUTE / WAIT / SKIP / BLOCK.
"""
from __future__ import annotations

import re
import uuid
from dataclasses import dataclass, field as dc_field
from datetime import datetime, timezone
from typing import Any

V2_MARKER = "<!-- huayan-work-control:v2 -->"

# Resolver decision kinds (#2535 §6, top-level decisions <= 4).
EXECUTE = "EXECUTE"
WAIT = "WAIT"
SKIP = "SKIP"
BLOCK = "BLOCK"

# Execution modes within EXECUTE.
MODE_FRESH = "fresh"
MODE_RESUME = "resume"
MODE_CORRECTION = "correction"

# Work Control states (Owner-only mutable).
STATE_READY = "ready"
STATE_COMPLETED = "completed"
STATE_DEFINED = "defined"
STATE_BLOCKED = "blocked"

# Structural Admission gate codes (fresh band, distinct from v1 161..168).
GATE_ST_ADM_OK = "GATE-ST-OK"
GATE_ST_FACTS_UNREADABLE = "GATE-ST-201"
GATE_ST_NOT_ADMITTED = "GATE-ST-202"
GATE_ST_DUP_ITEM = "GATE-ST-203"
GATE_ST_WORK_TYPE = "GATE-ST-204"
GATE_ST_STAGE_VERSION = "GATE-ST-205"
GATE_ST_PARENT = "GATE-ST-206"
GATE_ST_OWNER_GATE = "GATE-ST-207"
GATE_ST_CONTRACT_MISSING = "GATE-ST-208"

# Work Control parse failure codes.
WC_V2_OK = "WC2-OK"
WC_V2_MISSING = "WC2-MISSING"
WC_V2_DUPLICATE = "WC2-DUPLICATE"
WC_V2_MALFORMED = "WC2-MALFORMED"

# Resolver BLOCK codes (#2535 §13.G must-fail).
B_CONTROL_MISSING = "CONTROL_MISSING"
B_CONTROL_MALFORMED = "CONTROL_MALFORMED"
B_CONTROL_DUPLICATE = "CONTROL_DUPLICATE"
B_ADMISSION = "ADMISSION"
B_CLAIM_FOREIGN = "CLAIM_FOREIGN"
B_RESULT_CONFLICT = "RESULT_CONFLICT"
B_STALE_RESULT = "STALE_RESULT"
B_STALE_CORRECTION = "STALE_CORRECTION"
B_WRONG_BASE_PR = "WRONG_BASE_PR"
B_DUPLICATE_PR = "DUPLICATE_PR"
B_NON_ANCESTOR_RESUME = "NON_ANCESTOR_RESUME"
B_LEGACY_ONLY = "LEGACY_ONLY"
B_FACTS_UNREADABLE = "FACTS_UNREADABLE"

# Resolver WAIT kinds.
W_REVIEW = "review"
W_OWNER_ACTION = "owner-action"

# Resolver SKIP reasons.
S_STATE_NOT_READY = "state-not-ready"
S_PROFILE = "profile-mismatch"
S_ROUTE = "route-missing"
S_OWNER_GATE = "owner-gate"
S_DEPENDENCIES = "dependencies-unmet"

_PRIORITY_RANK = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}


class WorkControlV2Error(Exception):
    """Raised on malformed/duplicate v2 Control or contract violation."""


def now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


def new_dispatch_id() -> str:
    """Generation token — exactly one per execution generation."""
    return str(uuid.uuid4())


def new_result_id() -> str:
    return str(uuid.uuid4())


@dataclass(frozen=True)
class WorkControlV2:
    """The single Owner-only mutable execution Authority (v2)."""

    issue: int
    work_goal_id: str
    package_id: str
    dispatch_id: str
    state: str
    mode: str | None = None
    revision: int = 1
    round: int = 1
    owner_gate: str = "approved"
    priority: str = "P0"
    queue_order: int = 0
    route: str | None = None
    executor_profile: str | None = None
    ready_epoch: str | None = None
    ordered_children: list[int] = dc_field(default_factory=list)
    dependencies: dict[str, Any] = dc_field(default_factory=dict)
    base_policy: str = "remote-main-at-claim"
    correction: dict[str, Any] | None = None  # {pr, reviewed_head, instruction_ref}
    completed_at: str | None = None

    def as_dict(self) -> dict[str, Any]:
        d = {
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
        return {k: v for k, v in d.items() if v is not None}


def parse_work_control_v2(issue_body: str | None) -> tuple[WorkControlV2 | None, str, str]:
    """Parse exactly-one ``huayan-work-control:v2`` JSON block.

    Returns ``(control, code, diagnosis)``:
    * ``(WorkControlV2, WC2-OK, "")`` on exactly-one valid control;
    * ``(None, WC2-MISSING, ...)`` when no v2 marker;
    * ``(None, WC2-DUPLICATE, ...)`` when marker appears more than once;
    * ``(None, WC2-MALFORMED, ...)`` when the block is not valid JSON or
      missing required fields.
    Fail-closed: a malformed/duplicate v2 marker can never be treated as
    absent/fresh.
    """
    body = issue_body or ""
    count = body.count(V2_MARKER)
    if count == 0:
        return None, WC_V2_MISSING, "no huayan-work-control:v2 marker"
    if count > 1:
        return None, WC_V2_DUPLICATE, f"duplicate v2 marker (count={count})"
    pos = body.find(V2_MARKER)
    tail = body[pos + len(V2_MARKER):]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        return None, WC_V2_MALFORMED, "v2 marker present but JSON block missing"
    try:
        payload = json_loads(match.group(1))
    except Exception as exc:  # noqa: BLE001 - wrapped as malformed
        return None, WC_V2_MALFORMED, f"v2 JSON invalid: {exc}"
    wc = payload.get("huayan_work_control")
    if not isinstance(wc, dict):
        wc = payload if payload.get("schema_version") == 2 else None
    if not isinstance(wc, dict):
        return None, WC_V2_MALFORMED, "v2 block lacks huayan_work_control object"
    required = ("issue", "work_goal_id", "package_id", "dispatch_id", "state")
    missing = [k for k in required if wc.get(k) in (None, "")]
    if missing:
        return None, WC_V2_MALFORMED, "v2 required fields missing: " + ", ".join(missing)
    try:
        control = WorkControlV2(
            issue=int(wc["issue"]),
            work_goal_id=str(wc["work_goal_id"]),
            package_id=str(wc["package_id"]),
            dispatch_id=str(wc["dispatch_id"]),
            state=str(wc["state"]),
            mode=wc.get("mode"),
            revision=int(wc.get("revision", 1)),
            round=int(wc.get("round", 1)),
            owner_gate=str(wc.get("owner_gate", "approved")),
            priority=str(wc.get("priority", "P0")),
            queue_order=int(wc.get("queue_order", 0)),
            route=wc.get("route"),
            executor_profile=wc.get("executor_profile"),
            ready_epoch=wc.get("ready_epoch"),
            ordered_children=list(wc.get("ordered_children") or []),
            dependencies=dict(wc.get("dependencies") or {}),
            base_policy=str(wc.get("base_policy", "remote-main-at-claim")),
            correction=wc.get("correction"),
            completed_at=wc.get("completed_at"),
        )
    except Exception as exc:  # noqa: BLE001
        return None, WC_V2_MALFORMED, f"v2 field coercion failed: {exc}"
    return control, WC_V2_OK, ""


def json_loads(text: str) -> Any:
    import json
    return json.loads(text)


@dataclass(frozen=True)
class StructuralAdmissionInput:
    """Static expected metadata from the task contract (Ready-independent)."""

    issue: int
    work_type: str
    product_stage: str
    product_version: str
    parent_wbs_number: int
    project_number: int
    owner_gate: str
    # Mechanically collected Project/native-parent facts (from ready_admission).
    facts: Any  # ProjectAdmissionFacts-like; duck-typed


@dataclass(frozen=True)
class StructuralAdmissionResult:
    ok: bool
    code: str
    reason: str
    evidence: dict[str, Any]

    def as_dict(self) -> dict[str, Any]:
        return {
            "ok": self.ok, "code": self.code,
            "reason": self.reason, "evidence": self.evidence,
        }


def _owner_gate_executable(owner_gate: str) -> bool:
    v = (owner_gate or "").strip().lower()
    return v in ("approved", "not-required")


def evaluate_structural_admission(inp: StructuralAdmissionInput) -> StructuralAdmissionResult:
    """Pure Ready-independent structural admission decision.

    Validates only: exactly-once Project item, Work Type / Product Stage /
    Product Version exact match, Parent WBS admitted + native parent exact
    match, present-valid executable Owner Gate.  It NEVER requires a v1 block
    or a ``state=ready``; it does NOT promote the task.
    """
    ev: dict[str, Any] = {
        "issue": inp.issue,
        "expected": {
            "work_type": inp.work_type,
            "product_stage": inp.product_stage,
            "product_version": inp.product_version,
            "parent_wbs_number": inp.parent_wbs_number,
            "project_number": inp.project_number,
            "owner_gate": inp.owner_gate,
        },
    }
    if not _owner_gate_executable(inp.owner_gate):
        return StructuralAdmissionResult(
            False, GATE_ST_OWNER_GATE,
            f"Owner Gate is {inp.owner_gate!r}; a non-executable gate "
            "cannot be structurally admitted",
            ev)
    facts = inp.facts
    if facts is None:
        return StructuralAdmissionResult(
            False, GATE_ST_FACTS_UNREADABLE,
            "no mechanically collected Project admission facts (fail-closed)",
            {**ev, "facts": None})
    if getattr(facts, "item_count", 0) == 0:
        return StructuralAdmissionResult(
            False, GATE_ST_NOT_ADMITTED,
            "Issue missing from canonical Project; not structurally admitted",
            {**ev, "facts": _facts_dict(facts)})
    if getattr(facts, "item_count", 0) > 1:
        return StructuralAdmissionResult(
            False, GATE_ST_DUP_ITEM,
            f"duplicate Project items (count={facts.item_count}); admission ambiguous",
            {**ev, "facts": _facts_dict(facts)})
    if (facts.work_type or "").strip() != inp.work_type:
        return StructuralAdmissionResult(
            False, GATE_ST_WORK_TYPE,
            f"Work Type mismatch: project={facts.work_type!r} "
            f"expected={inp.work_type!r}",
            {**ev, "facts": _facts_dict(facts)})
    stage_ok = (facts.product_stage or "").strip() == inp.product_stage
    version_ok = (facts.product_version or "").strip() == inp.product_version
    if not (stage_ok and version_ok):
        return StructuralAdmissionResult(
            False, GATE_ST_STAGE_VERSION,
            "Product Stage/Version mismatch: "
            f"stage={facts.product_stage!r}/{inp.product_stage!r} "
            f"version={facts.product_version!r}/{inp.product_version!r}",
            {**ev, "facts": _facts_dict(facts)})
    if getattr(facts, "parent_item_count", 0) < 1:
        return StructuralAdmissionResult(
            False, GATE_ST_PARENT,
            "Parent WBS relation ambiguous: Parent Issue not itself admitted",
            {**ev, "facts": _facts_dict(facts)})
    if getattr(facts, "parent_issue", None) != inp.parent_wbs_number:
        return StructuralAdmissionResult(
            False, GATE_ST_PARENT,
            f"Parent WBS mismatch: collected #{facts.parent_issue} != "
            f"expected #{inp.parent_wbs_number}",
            {**ev, "facts": _facts_dict(facts)})
    if getattr(facts, "github_parent_number", None) != inp.parent_wbs_number:
        return StructuralAdmissionResult(
            False, GATE_ST_PARENT,
            "native parent relation mismatch: GitHub hierarchy parent is "
            f"{facts.github_parent_number!r} but Owner declares "
            f"#{inp.parent_wbs_number} (orphan/mis-parented)",
            {**ev, "facts": _facts_dict(facts)})
    return StructuralAdmissionResult(
        True, GATE_ST_ADM_OK,
        "structural admission PASS (Ready-independent): exactly-once Project "
        "item, matching Work Type / Stage / Version, evidenced parent relation, "
        "executable Owner Gate",
        {**ev, "facts": _facts_dict(facts)})


def _facts_dict(facts: Any) -> dict[str, Any]:
    if hasattr(facts, "as_dict"):
        return facts.as_dict()
    return {"item_count": getattr(facts, "item_count", None),
            "work_type": getattr(facts, "work_type", None),
            "product_stage": getattr(facts, "product_stage", None),
            "product_version": getattr(facts, "product_version", None),
            "parent_issue": getattr(facts, "parent_issue", None),
            "parent_item_count": getattr(facts, "parent_item_count", None),
            "github_parent_number": getattr(facts, "github_parent_number", None)}


@dataclass(frozen=True)
class ResolverInput:
    """All facts handed to resolver_v2 (no IO inside resolver)."""

    control: WorkControlV2 | None
    control_code: str          # WC_V2_* code
    control_diagnosis: str
    admission: StructuralAdmissionResult | None
    claim: dict[str, Any] | None       # current-dispatch Claim v2 (normalized)
    claim_foreign: bool = False
    canonical_branch: str | None = None
    open_prs: list[dict[str, Any]] = dc_field(default_factory=list)  # [{number, base, head_sha}]
    result: dict[str, Any] | None = None  # current-dispatch Result v2
    ancestry_proven: bool = False   # live ancestry proof for resume/reclaim
    profile: str | None = None
    executor_profile: str | None = None
    dependencies_met: bool = True


@dataclass(frozen=True)
class ResolverDecision:
    kind: str                     # EXECUTE | WAIT | SKIP | BLOCK
    mode: str | None = None       # fresh | resume | correction
    wait_kind: str | None = None  # review | owner-action
    reason: str = ""
    code: str | None = None       # BLOCK/SKIP code

    def as_dict(self) -> dict[str, Any]:
        return {"kind": self.kind, "mode": self.mode,
                "wait_kind": self.wait_kind, "reason": self.reason,
                "code": self.code}


def resolve_work_v2(inp: ResolverInput) -> ResolverDecision:
    """The ONLY execution-mode decision for a native-v2 candidate.

    Runs before any Developer task-body write or Git branch/PR mutation.
    Fail-closed: unreadable/absent/duplicate Control, admission drift,
    foreign claim, stale result, stale correction head, wrong-base/duplicate
    PR, non-ancestor resume all BLOCK.
    """
    # --- Control validity (must-fail, §13.G) ---
    if inp.control is None:
        if inp.control_code == WC_V2_MALFORMED:
            return ResolverDecision(BLOCK, code=B_CONTROL_MALFORMED,
                                    reason=inp.control_diagnosis)
        if inp.control_code == WC_V2_DUPLICATE:
            return ResolverDecision(BLOCK, code=B_CONTROL_DUPLICATE,
                                    reason=inp.control_diagnosis)
        return ResolverDecision(BLOCK, code=B_CONTROL_MISSING,
                                reason="no present-valid v2 Work Control")
    control = inp.control
    if control.state == STATE_COMPLETED:
        return ResolverDecision(BLOCK, code=B_CONTROL_MISSING,
                                reason="Work Control already completed")
    if control.state != STATE_READY:
        return ResolverDecision(SKIP, code=S_STATE_NOT_READY,
                                reason=f"state={control.state}; only state=ready enters queue")

    # --- Structural admission current PASS ---
    if inp.admission is None or not inp.admission.ok:
        code = inp.admission.code if inp.admission else B_ADMISSION
        reason = inp.admission.reason if inp.admission else "structural admission unreadable"
        return ResolverDecision(BLOCK, code=B_ADMISSION,
                                reason=f"admission drift: {reason}")

    # --- Executor profile / route / owner gate / dependencies ---
    if inp.executor_profile and inp.profile and inp.executor_profile != inp.profile:
        return ResolverDecision(SKIP, code=S_PROFILE,
                                reason=f"profile mismatch: {inp.executor_profile} != {inp.profile}")
    if not control.route:
        return ResolverDecision(SKIP, code=S_ROUTE, reason="route missing in v2 Control")
    if not _owner_gate_executable(control.owner_gate):
        return ResolverDecision(SKIP, code=S_OWNER_GATE,
                                reason=f"owner_gate={control.owner_gate}")
    if not inp.dependencies_met:
        return ResolverDecision(SKIP, code=S_DEPENDENCIES,
                                reason="dependencies not mechanically satisfied")

    # --- Claim v2 occupancy ---
    if inp.claim_foreign:
        return ResolverDecision(BLOCK, code=B_CLAIM_FOREIGN,
                                reason="current-dispatch Claim is foreign; occupancy contested")

    # --- Branch/PR inventory ---
    open_prs = inp.open_prs or []
    active_pr = next((p for p in open_prs
                      if inp.canonical_branch and p.get("branch") == inp.canonical_branch), None)
    other_prs = [p for p in open_prs
                 if not (inp.canonical_branch and p.get("branch") == inp.canonical_branch)]
    if other_prs:
        return ResolverDecision(BLOCK, code=B_DUPLICATE_PR,
                                reason="open PR on a non-canonical branch for this Issue")
    if active_pr and active_pr.get("base") not in (None, "main", "master"):
        return ResolverDecision(BLOCK, code=B_WRONG_BASE_PR,
                                reason=f"active PR base {active_pr.get('base')!r} != main")
    if len([p for p in open_prs
            if inp.canonical_branch and p.get("branch") == inp.canonical_branch]) > 1:
        return ResolverDecision(BLOCK, code=B_DUPLICATE_PR,
                                reason="duplicate canonical PR")

    has_pr = active_pr is not None
    result = inp.result
    live_head = active_pr.get("head_sha") if active_pr else None

    # --- Correction authority ---
    correction = control.correction or {}
    if correction and correction.get("reviewed_head"):
        # Stale correction head (live PR head differs) => must fail closed.
        if has_pr and live_head and correction["reviewed_head"] != live_head:
            return ResolverDecision(BLOCK, code=B_STALE_CORRECTION,
                                    reason="correction reviewed_head no longer matches live PR head")
        return ResolverDecision(EXECUTE, mode=MODE_CORRECTION,
                                reason="Owner exact-head correction dispatch present")

    # --- Waiting review: Result + exact live PR/head, no mutation ---
    if has_pr:
        if result is not None and result.get("dispatch_id") == control.dispatch_id:
            if live_head and result.get("head_sha") == live_head:
                return ResolverDecision(WAIT, wait_kind=W_REVIEW,
                                        reason="Result v2 bound to current dispatch and exact live head")
            return ResolverDecision(BLOCK, code=B_STALE_RESULT,
                                    reason="Result head_sha stale vs live PR head")
        # Open PR but no matching current-dispatch Result: resume execution.
        return _resume_or_block(inp, control, active_pr)

    # No PR:
    if result is not None and result.get("dispatch_id") == control.dispatch_id:
        return ResolverDecision(BLOCK, code=B_STALE_RESULT,
                                reason="Result exists but no live PR (stale result)")
    if inp.claim is not None and inp.claim.get("dispatch_id") == control.dispatch_id:
        return _resume_or_block(inp, control, None)
    return ResolverDecision(EXECUTE, mode=MODE_FRESH,
                            reason="fresh execution: ready v2 Control, no PR/Result, current-dispatch claim")


def _resume_or_block(inp: ResolverInput, control: WorkControlV2,
                     active_pr: dict[str, Any] | None) -> ResolverDecision:
    if not inp.ancestry_proven:
        return ResolverDecision(BLOCK, code=B_NON_ANCESTOR_RESUME,
                                reason="resume/reclaim requires live ancestry proof; none provided")
    return ResolverDecision(EXECUTE, mode=MODE_RESUME,
                            reason="resume execution on current dispatch")


def native_v2_queue(
    candidates: list[dict[str, Any]],
) -> list[dict[str, Any]]:
    """Deterministic Native v2 Queue sort (P0..P3 -> queue_order -> issue)."""
    return sorted(
        candidates,
        key=lambda c: (_PRIORITY_RANK.get(c.get("priority"), 99),
                       c.get("queue_order", 0),
                       c.get("issue", 0)),
    )
