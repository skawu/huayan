"""Work Control v2 — the ONE mutable execution Authority (Native-v2).

RB-01 frozen surface (#2574 packet ``5487908637`` / Stage-1 design
``5487842698``):

- exactly-one canonical WC block per task Issue (schema-exact, fail-closed);
- ``structural_admission`` is READY-INDEPENDENT: it validates static Issue
  contract + live Project/native-parent facts BEFORE any WC exists;
- state / mode constants with an exact legal surface; terminal states are
  immutable (enforced by the Owner transition module).

No GitHub I/O happens here; facts are passed in, records are rendered.
"""
from __future__ import annotations

import json
import re
from dataclasses import asdict, dataclass, field, replace
from typing import Any

#: Exact canonical marker + payload key for the Work Control v2 block.
WC_MARKER = "<!-- huayan-work-control:v2 -->"
PAYLOAD_KEY = "huayan_work_control_v2"

# --- mutable Work Control states -------------------------------------------
STATE_READY = "ready"
STATE_BLOCKED = "blocked"
STATE_NEEDS_DECISION = "needs-decision"
STATE_COMPLETED = "completed"
STATE_CANCELLED = "cancelled"
STATE_SUPERSEDED = "superseded"

#: Frozen states: immutable, can never transition back to executable.
TERMINAL_STATES = (STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED)
#: States that still allow Owner decision transitions.
DECISION_SOURCES = (STATE_BLOCKED, STATE_NEEDS_DECISION)
#: Every state the WC block may legally carry.
STATES = (STATE_READY, STATE_BLOCKED, STATE_NEEDS_DECISION,
          STATE_COMPLETED, STATE_CANCELLED, STATE_SUPERSEDED)

# --- Work Control modes ------------------------------------------------------
MODE_FRESH = "fresh"          # first execution generation
MODE_RESUME = "resume"        # new generation without material retry semantics
MODE_CORRECTION = "correction"  # same-PR bounded fix generation
MODE_COMPLETED = "completed"  # closure bookkeeping

MODES = (MODE_FRESH, MODE_RESUME, MODE_CORRECTION, MODE_COMPLETED)

# --- parse / render diagnostics ---------------------------------------------
WC2_OK = "WC2-OK"
WC2_MISSING = "WC2-MISSING"
WC2_MALFORMED = "WC2-MALFORMED"
WC2_DUPLICATE = "WC2-DUPLICATE"

_DISPATCH_RE = re.compile(r"^[0-9a-f]{32}$")
_SHA_RE = re.compile(r"^[0-9a-f]{40}$")
_MAX_REVISION = 1_000_000
_MAX_ROUNDS_LIMIT = 64


@dataclass(frozen=True)
class WorkControlV2:
    """The single mutable execution Authority for one Work Goal."""

    revision: int
    work_goal_id: str
    issue: int
    package_id: str
    state: str
    dispatch_id: str          # exact 32-hex generation token
    round: int
    max_rounds: int
    mode: str
    priority: str             # P0..P3
    queue_order: int
    executor_profile: str
    route: str
    dependencies: dict        # {"issues": [...], "prs": [...]} exact lists
    base_policy: str          # protected-branch policy label
    owner_gate: str           # not-required | approved | ...
    planned_exit: str         # waiting-review | completed | ...
    correction: dict | None = None  # {pr, reviewed_head, instruction_ref}

    def as_dict(self) -> dict[str, Any]:
        return asdict(self)

    def is_terminal(self) -> bool:
        return self.state in TERMINAL_STATES


@dataclass(frozen=True)
class StructuralAdmissionResult:
    """Ready-independent structural admission verdict."""

    ok: bool
    code: str
    reason: str
    evidence: dict = field(default_factory=dict)

    def as_dict(self) -> dict[str, Any]:
        return {"ok": self.ok, "code": self.code, "reason": self.reason,
                "evidence": dict(self.evidence)}


def render_work_control(control: WorkControlV2) -> str:
    """Render the exact canonical WC block (marker + fenced JSON payload)."""
    payload = {PAYLOAD_KEY: control.as_dict()}
    return (f"{WC_MARKER}\n```json\n"
            + json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```")


def _validate(control: WorkControlV2) -> str | None:
    """Exact schema validation; returns a diagnosis code or None."""
    fields = ("revision", "work_goal_id", "issue", "package_id", "state",
              "dispatch_id", "round", "max_rounds", "mode", "priority",
              "queue_order", "executor_profile", "route", "base_policy",
              "owner_gate", "planned_exit")
    for name in fields:
        if getattr(control, name) in (None, ""):
            return f"missing:{name}"
    if not isinstance(control.issue, int) or control.issue <= 0:
        return "bad:issue"
    if not isinstance(control.revision, int) or not (
            1 <= control.revision <= _MAX_REVISION):
        return "bad:revision"
    if not isinstance(control.round, int) or not (1 <= control.round <= 64):
        return "bad:round"
    if not isinstance(control.max_rounds, int) or not (
            1 <= control.max_rounds <= _MAX_ROUNDS_LIMIT):
        return "bad:max_rounds"
    if control.round > control.max_rounds:
        return "bad:round>max_rounds"
    if not _DISPATCH_RE.fullmatch(str(control.dispatch_id)):
        return "bad:dispatch_id"
    if control.state not in STATES:
        return "bad:state"
    if control.mode not in MODES:
        return "bad:mode"
    if control.state == STATE_READY and control.mode == MODE_COMPLETED:
        return "bad:ready+completed-mode"
    if not isinstance(control.queue_order, int) or control.queue_order < 0:
        return "bad:queue_order"
    if not isinstance(control.dependencies, dict):
        return "bad:dependencies"
    for key in control.dependencies:
        if not isinstance(key, str) or not isinstance(
                control.dependencies[key], list):
            return "bad:dependencies"
    if control.correction is not None:
        corr = control.correction
        if not isinstance(corr, dict):
            return "bad:correction"
        if not isinstance(corr.get("pr"), int) or corr["pr"] <= 0:
            return "bad:correction.pr"
        if not _SHA_RE.fullmatch(str(corr.get("reviewed_head") or "")):
            return "bad:correction.reviewed_head"
        if not str(corr.get("instruction_ref") or "").strip():
            return "bad:correction.instruction_ref"
        if control.mode != MODE_CORRECTION:
            return "bad:correction-not-correction-mode"
    if control.mode == MODE_CORRECTION and control.correction is None:
        return "bad:correction-mode-without-binding"
    return None


def parse_work_control(body: str) -> tuple[WorkControlV2 | None, str, str]:
    """Parse the exact-one WC block from an Issue body.

    Returns ``(control, code, diagnosis)``; fail-closed on missing, malformed
    or duplicate markers. Never guesses a partial control.
    """
    text = str(body or "")
    hits = [m.start() for m in re.finditer(re.escape(WC_MARKER), text)]
    if not hits:
        return None, WC2_MISSING, "no Work Control v2 block"
    if len(hits) > 1:
        return None, WC2_DUPLICATE, f"{len(hits)} WC v2 blocks found"
    block = text[hits[0]:]
    fence = re.search(r"```json\s*(\{.*?\})\s*```", block, re.DOTALL)
    if not fence:
        return None, WC2_MALFORMED, "WC block JSON fence unreadable"
    try:
        payload = json.loads(fence.group(1))
    except json.JSONDecodeError as exc:
        return None, WC2_MALFORMED, f"WC JSON invalid: {exc}"
    if not isinstance(payload, dict) or PAYLOAD_KEY not in payload:
        return None, WC2_MALFORMED, f"payload key {PAYLOAD_KEY!r} absent"
    data = payload[PAYLOAD_KEY]
    known = {f for f in WorkControlV2.__dataclass_fields__}
    unknown = set(data) - known
    if unknown:
        return None, WC2_MALFORMED, f"unknown WC fields {sorted(unknown)}"
    missing = known - set(data)
    if missing - {"correction"}:
        return None, WC2_MALFORMED, f"missing WC fields {sorted(missing)}"
    try:
        control = WorkControlV2(**data)
    except TypeError as exc:
        return None, WC2_MALFORMED, f"WC construction failed: {exc}"
    problem = _validate(control)
    if problem:
        return None, WC2_MALFORMED, problem
    return control, WC2_OK, ""


def structural_admission(expected_static: dict[str, Any],
                         project_facts: dict[str, Any]) -> StructuralAdmissionResult:
    """READY-INDEPENDENT structural admission (Stage-1 design edge 1).

    Validates the static Issue contract against mechanically collected live
    Project/native-parent facts. PASS is possible BEFORE any Work Control
    exists — that is the point of RB-01.
    """
    def _need(key: str) -> Any:
        value = (expected_static or {}).get(key)
        if value in (None, ""):
            raise ValueError(f"expected_static.{key} required")
        return value

    issue = _need("issue")
    work_type = _need("work_type")
    stage = _need("product_stage")
    version = _need("product_version")
    parent = _need("parent_issue")
    owner_gate = _need("owner_gate")

    facts = project_facts or {}
    evidence = {"issue": issue, "facts": dict(facts)}

    if facts.get("issue") != issue:
        return StructuralAdmissionResult(
            False, "SA-ISSUE-DRIFT",
            f"facts.issue={facts.get('issue')!r} != expected {issue!r}", evidence)
    if facts.get("item_count") != 1:
        return StructuralAdmissionResult(
            False, "SA-ITEM-NOT-EXACTLY-ONCE",
            f"Project item_count={facts.get('item_count')!r} (need exactly 1)",
            evidence)
    if facts.get("work_type") != work_type:
        return StructuralAdmissionResult(
            False, "SA-WORKTYPE-DRIFT",
            f"work_type={facts.get('work_type')!r} != expected {work_type!r}",
            evidence)
    if facts.get("product_stage") != stage:
        return StructuralAdmissionResult(
            False, "SA-STAGE-DRIFT",
            f"product_stage={facts.get('product_stage')!r} != {stage!r}",
            evidence)
    if facts.get("product_version") != version:
        return StructuralAdmissionResult(
            False, "SA-VERSION-DRIFT",
            f"product_version={facts.get('product_version')!r} != {version!r}",
            evidence)
    if facts.get("parent_issue") != parent:
        return StructuralAdmissionResult(
            False, "SA-PARENT-DRIFT",
            f"declared parent={facts.get('parent_issue')!r} != expected {parent!r}",
            evidence)
    if facts.get("parent_item_count", 0) < 1:
        return StructuralAdmissionResult(
            False, "SA-PARENT-ITEM-MISSING",
            "parent WBS has no Project item", evidence)
    github_parent = facts.get("github_parent_number")
    if github_parent != parent:
        return StructuralAdmissionResult(
            False, "SA-NATIVE-PARENT-DRIFT",
            f"native hierarchy parent={github_parent!r} != expected {parent!r}",
            evidence)
    if owner_gate not in EXECUTABLE_GATES:
        return StructuralAdmissionResult(
            False, "SA-OWNER-GATE-UNSET",
            f"owner_gate={owner_gate!r} is not executable", evidence)
    return StructuralAdmissionResult(
        True, "SA-PASS", "structural facts exact", evidence)


# --------------------------------------------------------------------------- #
# RB-02: pure Native queue + resolver (no GitHub I/O anywhere below)
# --------------------------------------------------------------------------- #

EXECUTE = "EXECUTE"
WAIT = "WAIT"
SKIP = "SKIP"
BLOCK = "BLOCK"
WAIT_REVIEW = "review"
WAIT_OWNER_ACTION = "owner-action"
STAGE_PRE_CLAIM = "pre-claim"
STAGE_POST_CLAIM = "post-claim"

#: Canonical Result v2 status surface (Stage-1 design §1; RB-03 publishes it).
RESULT_WAITING_REVIEW = "waiting-review"
RESULT_BLOCKED = "blocked"
RESULT_NEEDS_DECISION = "needs-decision"
RESULT_FAILED_MECHANICAL = "failed-mechanical"
RESULT_STATUSES = (RESULT_WAITING_REVIEW, RESULT_BLOCKED,
                   RESULT_NEEDS_DECISION, RESULT_FAILED_MECHANICAL)
RESULT_WAITING_PHASE = {RESULT_WAITING_REVIEW: WAIT_REVIEW,
                        RESULT_BLOCKED: WAIT_OWNER_ACTION,
                        RESULT_NEEDS_DECISION: WAIT_OWNER_ACTION,
                        RESULT_FAILED_MECHANICAL: WAIT_OWNER_ACTION}

_PRIORITY_ORDER = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
#: #2686: the ONE owner-gate surface; adapters import it, never restate it.
EXECUTABLE_GATES = ("not-required", "approved")
_EXECUTABLE_GATES = EXECUTABLE_GATES


@dataclass(frozen=True)
class ResolverInput:
    """Every live fact the pure resolver consumes (all injected, zero I/O)."""

    control: WorkControlV2 | None
    control_code: str
    control_diagnosis: str = ""
    admission: StructuralAdmissionResult | None = None
    dependency_facts_readable: bool = True
    dependencies_met: bool = False
    claim_facts_readable: bool = True
    claims: tuple[dict, ...] = ()
    result_facts_readable: bool = True
    results: tuple[dict, ...] = ()
    pr_facts_readable: bool = True
    open_prs: tuple[dict, ...] = ()   # {number, base, head, head_sha}
    branch_facts_readable: bool = True
    canonical_branch_exists: bool = False
    canonical_branch: str = ""
    ancestry_facts_readable: bool = True
    ancestry_proven: bool = False
    default_branch: str = "main"
    agent_id: str = ""
    executor_profile: str = ""
    stage: str = STAGE_PRE_CLAIM
    now: Any = None


@dataclass(frozen=True)
class ResolverDecision:
    kind: str            # EXECUTE | WAIT | SKIP | BLOCK
    mode: str = ""       # fresh | resume | correction (EXECUTE)
    phase: str = ""      # review | owner-action (WAIT)
    code: str = ""
    reason: str = ""


def current_result(results: list[dict] | tuple[dict, ...],
                   dispatch_id: str) -> tuple[dict | None, str | None]:
    """Return the current-dispatch Result (at most one) or a conflict code."""
    matches = [r for r in (results or [])
               if str(r.get("dispatch_id") or "") == dispatch_id]
    if len(matches) > 1:
        return None, "RESULT-CONFLICT"
    if not matches:
        return None, None
    result = matches[0]
    if result.get("status") not in RESULT_STATUSES:
        return None, "RESULT-UNKNOWN-STATUS"
    return result, None


def current_claim(claims: list[dict] | tuple[dict, ...],
                  dispatch_id: str) -> tuple[dict | None, str | None]:
    """Current-dispatch Claim v2 records (at most one per identity set)."""
    matches = [c for c in (claims or [])
               if str(c.get("dispatch_id") or "") == dispatch_id]
    if len(matches) > 1:
        return None, "CLAIM-CONFLICT"
    return (matches[0] if matches else None), None


def executor_matches(control: WorkControlV2, executor_profile: str) -> bool:
    """ONE canonical executor-capability predicate (RB-02 frozen semantics).

    Compares ONLY ``control.executor_profile`` against the resolver/session
    ``executor_profile``; ``agent_id`` is the concrete claimant identity and
    is never part of this capability match.  An empty/blank ``executor_profile``
    on either side is a hard mismatch (schema/fact fail-closed), never a pass.
    Both the pure resolver and :func:`native_queue` delegate to this single
    predicate so there is exactly one capability rule that cannot drift.
    """
    return bool(executor_profile and control.executor_profile
                == executor_profile)


def native_queue(items: list[dict], executor_profile: str) -> tuple[list[dict], list[dict]]:
    """Deterministic Native queue directly from Work Controls.

    Eligibility order (frozen): Issue OPEN -> exactly-one valid WC ->
    state=ready -> executor capability match -> route present -> owner_gate
    executable -> dependencies satisfied -> Structural Admission current PASS.
    Ordering: P0>P1>P2>P3, then queue_order, then issue number.
    Returns ``(eligible, excluded)``; excluded carry exact reasons.
    """
    eligible: list[dict] = []
    excluded: list[dict] = []

    def exclude(item, code):
        excluded.append({"issue": item.get("issue"), "code": code})

    for item in items:
        if not item.get("open", False):
            exclude(item, "ISSUE-NOT-OPEN")
            continue
        control = item.get("control")
        if item.get("control_code") != WC2_OK or control is None:
            if item.get("control_code") == WC2_MISSING:
                exclude(item, "NO-WORK-CONTROL")
            else:
                exclude(item, f"WC-INVALID:{item.get('control_code')}")
            continue
        if control.state != STATE_READY:
            exclude(item, f"STATE:{control.state}")
            continue
        if not executor_matches(control, executor_profile):
            exclude(item, "EXECUTOR-MISMATCH")
            continue
        if not str(control.route or "").strip():
            exclude(item, "ROUTE-MISSING")
            continue
        if control.owner_gate not in EXECUTABLE_GATES:
            exclude(item, "OWNER-GATE-NOT-EXECUTABLE")
            continue
        if not item.get("dependencies_met", False):
            exclude(item, "DEPENDENCIES-UNMET")
            continue
        admission = item.get("admission")
        if admission is None or not admission.ok:
            exclude(item, f"ADMISSION:{getattr(admission, 'code', 'MISSING')}")
            continue
        eligible.append(item)

    eligible.sort(key=lambda it: (
        _PRIORITY_ORDER.get(it["control"].priority, 9),
        it["control"].queue_order,
        it["control"].issue))
    return eligible, excluded


def resolve(inp: ResolverInput) -> ResolverDecision:
    """The ONE pure resolver for pre-Claim and post-Claim (frozen semantics).

    EXECUTE(fresh|resume|correction) | WAIT(review|owner-action) |
    SKIP(reason) | BLOCK(code, reason).  Fail-closed everywhere: unreadable
    facts are BLOCK, never defaulted.
    """
    # 1. Work Control itself
    if inp.control_code == WC2_MISSING:
        return ResolverDecision(SKIP, code="S-NO-WC", reason="no Work Control")
    if inp.control_code != WC2_OK or inp.control is None:
        return ResolverDecision(
            BLOCK, code=f"B-WC-{inp.control_code}",
            reason=f"Work Control invalid: {inp.control_diagnosis}")
    control = inp.control
    if control.is_terminal():
        return ResolverDecision(
            BLOCK, code="B-FROZEN",
            reason=f"terminal state {control.state!r} is immutable")
    if control.state != STATE_READY:
        return ResolverDecision(
            SKIP, code=f"S-STATE:{control.state}",
            reason=f"Work Control state={control.state!r} is not executable")

    # 1b. executor capability (ONE predicate, shared with native_queue).
    #     Mismatch (or empty session profile) is a deterministic task-local
    #     SKIP; it is NEVER a session-global BLOCK and NEVER an EXECUTE.
    if not executor_matches(control, inp.executor_profile):
        return ResolverDecision(
            SKIP, code="S-EXECUTOR-MISMATCH",
            reason=("control.executor_profile does not match session "
                    f"executor_profile {inp.executor_profile!r}"))

    # 2. structural admission must currently PASS
    if inp.admission is None or not inp.admission.ok:
        code = getattr(inp.admission, "code", "ADMISSION-UNREADABLE")
        return ResolverDecision(
            BLOCK, code=f"B-ADMISSION:{code}",
            reason=getattr(inp.admission, "reason", "admission facts unreadable"))

    # 3. dependencies (readable fail-closed; unmet = not executable now)
    if not inp.dependency_facts_readable:
        return ResolverDecision(
            BLOCK, code="B-DEP-UNREADABLE", reason="dependency facts unreadable")
    if not inp.dependencies_met:
        return ResolverDecision(
            SKIP, code="S-DEPS-UNMET", reason="dependencies not satisfied")

    # 4. current-dispatch Result (occupancy already released to an Owner)
    if not inp.result_facts_readable:
        return ResolverDecision(
            BLOCK, code="B-RESULT-UNREADABLE", reason="Result facts unreadable")
    result, conflict = current_result(inp.results, control.dispatch_id)
    if conflict:
        return ResolverDecision(BLOCK, code=f"B-{conflict}",
                                reason="current-dispatch Result conflict")
    if result is not None:
        phase = RESULT_WAITING_PHASE.get(result.get("status"))
        if phase == WAIT_REVIEW:
            return ResolverDecision(
                WAIT, phase=WAIT_REVIEW, code="W-REVIEW",
                reason="current Result waits for configured review/acceptance")
        return ResolverDecision(
            WAIT, phase=WAIT_OWNER_ACTION, code="W-OWNER-ACTION",
            reason=(f"current Result status={result.get('status')!r} "
                    "waits for routed Owner action"))

    # 5. claims: readability, arbitration, foreign/conflict
    if not inp.claim_facts_readable:
        return ResolverDecision(
            BLOCK, code="B-CLAIM-UNREADABLE", reason="Claim facts unreadable")
    if inp.stage == STAGE_POST_CLAIM:
        winner, conflict = current_claim(inp.claims, control.dispatch_id)
        if conflict:
            return ResolverDecision(
                BLOCK, code=f"B-{conflict}",
                reason="current-dispatch Claim conflict")
        if winner is None:
            return ResolverDecision(
                BLOCK, code="B-CLAIM-MISSING",
                reason="post-claim resolution requires the just-appended Claim")
        if str(winner.get("agent_id")) != str(inp.agent_id):
            return ResolverDecision(
                BLOCK, code="B-CLAIM-FOREIGN",
                reason=f"claim owned by {winner.get('agent_id')!r}")
        if str(winner.get("round")) != str(control.round):
            return ResolverDecision(
                BLOCK, code="B-CLAIM-STALE-ROUND",
                reason="claim round does not match current generation")
    else:
        import check_claim_arbitration as _cca  # local, v2 helpers only
        try:
            winner = _cca.arbitrate_v2(list(inp.claims or ()), inp.now)
        except _cca.ClaimError as exc:
            return ResolverDecision(
                BLOCK, code="B-CLAIM-CONFLICT", reason=str(exc))
        if winner is not None and str(winner.get("agent_id")) != str(inp.agent_id):
            return ResolverDecision(
                BLOCK, code="B-CLAIM-FOREIGN",
                reason=f"active claim owned by {winner.get('agent_id')!r}")

    # 6. PR inventory: duplicate delivery PRs / wrong base / stale correction
    if not inp.pr_facts_readable:
        return ResolverDecision(
            BLOCK, code="B-PR-UNREADABLE", reason="PR facts unreadable")
    prs = list(inp.open_prs or ())
    heads = [str(p.get("head") or "") for p in prs]
    if len(set(heads)) != len(heads):
        return ResolverDecision(
            BLOCK, code="B-PR-DUPLICATE",
            reason="multiple open PRs share a delivery head")
    for pr in prs:
        if str(pr.get("base") or "") != str(inp.default_branch):
            return ResolverDecision(
                BLOCK, code="B-PR-WRONG-BASE",
                reason=(f"PR #{pr.get('number')} base {pr.get('base')!r} "
                        f"!= {inp.default_branch!r}"))
    if control.correction is not None:
        corr = control.correction
        matching = [p for p in prs if int(p.get("number") or 0) == int(corr["pr"])]
        if not matching:
            return ResolverDecision(
                BLOCK, code="B-CORRECTION-STALE",
                reason=f"correction PR #{corr['pr']} is not open")
        if str(matching[0].get("head_sha")) != str(corr["reviewed_head"]):
            return ResolverDecision(
                BLOCK, code="B-CORRECTION-STALE",
                reason="correction binding head drifted from the live PR")

    # 7. branch + ancestry (exact per mode)
    if not inp.branch_facts_readable:
        return ResolverDecision(
            BLOCK, code="B-BRANCH-UNREADABLE", reason="branch facts unreadable")
    if control.mode == MODE_FRESH:
        if inp.canonical_branch_exists and not inp.ancestry_proven:
            return ResolverDecision(
                BLOCK, code="B-ANCESTRY",
                reason="existing branch is not a proven descendant of start")
    else:
        if not inp.canonical_branch_exists:
            return ResolverDecision(
                BLOCK, code="B-BRANCH-MISSING",
                reason=f"{control.mode} requires the delivery branch to exist")
        if not inp.ancestry_facts_readable:
            return ResolverDecision(
                BLOCK, code="B-ANCESTRY-UNREADABLE",
                reason="ancestry facts unreadable")
        if not inp.ancestry_proven:
            return ResolverDecision(
                BLOCK, code="B-ANCESTRY",
                reason=f"{control.mode} requires proven start_sha ancestry")

    return ResolverDecision(EXECUTE, mode=control.mode,
                            code=f"X-{control.mode.upper()}",
                            reason=f"generation {control.dispatch_id} may execute")


# --------------------------------------------------------------------------- #
# Mandatory evidence contract (#2686 Required end-state #3): ONE evaluator,
# consumed by Result publication (native_v2_result) and Acceptance
# (acceptance_decision).  Frozen incident semantics only:
#   #2661 required focused assertion must be present and exact;
#   #2663 an easier/other fixture may never substitute the required evidence id;
#   #2665 a required machine runtime proof may never be replaced by prose;
#   Owner-authorized N/A must be traceable (owner role + authority ref).
# The verdict is recorded inside the existing Result ``evidence`` object, so no
# new record family / lifecycle state / policy framework is introduced.
# --------------------------------------------------------------------------- #
EVIDENCE_RUNTIME_PROOF = "runtime-proof"
EVIDENCE_NA = "owner-authorized-na"
MANDATORY_EVIDENCE_KEY = "mandatory-evidence"
MANDATORY_EVIDENCE_OWNER_ROLES = ("HR-03", "HR-04", "HR-05")

EVIDENCE_OK = "EVIDENCE-OK"
EVIDENCE_NO_REQUIREMENTS = "EVIDENCE-NO-REQUIREMENTS"
EVIDENCE_MISSING = "EVIDENCE-MISSING"
EVIDENCE_SUBSTITUTED = "EVIDENCE-SUBSTITUTED"
EVIDENCE_NOT_RUNTIME_PROOF = "EVIDENCE-NOT-RUNTIME-PROOF"
EVIDENCE_ASSERTION_MISMATCH = "EVIDENCE-ASSERTION-MISMATCH"
EVIDENCE_NA_UNAUTHORIZED = "EVIDENCE-NA-UNAUTHORIZED"
EVIDENCE_DECLARATION_INVALID = "EVIDENCE-DECLARATION-INVALID"
EVIDENCE_RECORD_MISMATCH = "EVIDENCE-RECORD-MISMATCH"


@dataclass(frozen=True)
class EvidenceRequirement:
    """ONE required evidence slot of a bounded task contract."""

    evidence_id: str
    proof: str = EVIDENCE_RUNTIME_PROOF
    assertion_id: str = ""
    forbidden_substitutes: tuple = ()

    def as_dict(self) -> dict:
        return {"evidence_id": self.evidence_id, "proof": self.proof,
                "assertion_id": self.assertion_id,
                "forbidden_substitutes": list(self.forbidden_substitutes)}


@dataclass(frozen=True)
class MandatoryEvidenceVerdict:
    ok: bool
    code: str
    reason: str
    satisfied: tuple = ()
    waived: tuple = ()


def runtime_proof(assertion_id: str, *, command: str, exit_code: int = 0,
                  fixture: str = "", evidence_id: str = "") -> dict:
    """Build the ONE machine runtime-proof evidence shape (never prose)."""
    return {"kind": EVIDENCE_RUNTIME_PROOF,
            "evidence_id": evidence_id or assertion_id,
            "assertion": assertion_id, "command": command,
            "exit_code": int(exit_code), "fixture": fixture}


def evaluate_mandatory_evidence(requirements, evidence, *,
                                owner_authorized_na=None,
                                ) -> MandatoryEvidenceVerdict:
    """The ONE mandatory-evidence evaluator (pure, fail-closed, no I/O)."""
    def blocked(code: str, reason: str) -> MandatoryEvidenceVerdict:
        return MandatoryEvidenceVerdict(False, code, reason)

    try:
        reqs = tuple(r if isinstance(r, EvidenceRequirement)
                     else EvidenceRequirement(
                         evidence_id=str((r or {}).get("evidence_id") or ""),
                         proof=str((r or {}).get("proof") or EVIDENCE_RUNTIME_PROOF),
                         assertion_id=str((r or {}).get("assertion_id") or ""),
                         forbidden_substitutes=tuple(
                             (r or {}).get("forbidden_substitutes") or ()))
                     for r in (requirements or ()))
    except AttributeError as exc:
        return blocked(EVIDENCE_DECLARATION_INVALID,
                       f"evidence requirement unreadable: {exc}")
    if any(not r.evidence_id.strip() for r in reqs):
        return blocked(EVIDENCE_DECLARATION_INVALID,
                       "requirement evidence_id required")
    if not reqs:
        return MandatoryEvidenceVerdict(True, EVIDENCE_NO_REQUIREMENTS,
                                        "no mandatory evidence declared")

    ev = dict(evidence or {})
    na = dict(owner_authorized_na or {})
    satisfied: list = []
    waived: list = []
    for req in reqs:
        waiver = na.get(req.evidence_id)
        if waiver is not None:
            if str((waiver or {}).get("owner_role") or "") \
                    not in MANDATORY_EVIDENCE_OWNER_ROLES \
                    or not str((waiver or {}).get("authority_ref") or "").strip():
                return blocked(
                    EVIDENCE_NA_UNAUTHORIZED,
                    f"{req.evidence_id!r} N/A needs a traceable owner "
                    "authorization (owner_role + authority_ref)")
            waived.append(req.evidence_id)
            continue
        entry = ev.get(req.evidence_id)
        if entry is None:
            return blocked(EVIDENCE_MISSING,
                           f"required evidence {req.evidence_id!r} absent")
        if not isinstance(entry, dict):
            return blocked(EVIDENCE_NOT_RUNTIME_PROOF,
                           f"{req.evidence_id!r} is prose, not machine proof")
        if req.proof == EVIDENCE_RUNTIME_PROOF and (
                str(entry.get("kind") or "") != EVIDENCE_RUNTIME_PROOF
                or not str(entry.get("command") or "").strip()
                or not str(entry.get("assertion") or "").strip()
                or entry.get("exit_code") != 0):
            return blocked(EVIDENCE_NOT_RUNTIME_PROOF,
                           f"{req.evidence_id!r} must be an executed, passing "
                           "runtime proof (kind/command/assertion/exit_code=0)")
        if str(entry.get("evidence_id") or req.evidence_id) != req.evidence_id:
            return blocked(
                EVIDENCE_SUBSTITUTED,
                f"{req.evidence_id!r} substituted by "
                f"{entry.get('evidence_id')!r}")
        fixture = str(entry.get("fixture") or "")
        if fixture and fixture in tuple(req.forbidden_substitutes or ()):
            return blocked(EVIDENCE_SUBSTITUTED,
                           f"{req.evidence_id!r} substituted by easier fixture "
                           f"{fixture!r}")
        if req.assertion_id and str(entry.get("assertion") or "") \
                != req.assertion_id:
            return blocked(
                EVIDENCE_ASSERTION_MISMATCH,
                f"required focused assertion {req.assertion_id!r} absent "
                f"(got {entry.get('assertion')!r})")
        satisfied.append(req.evidence_id)
    return MandatoryEvidenceVerdict(True, EVIDENCE_OK,
                                    "mandatory evidence satisfied",
                                    tuple(satisfied), tuple(waived))


def mandatory_evidence_block(requirements, evidence, *,
                             owner_authorized_na=None) -> dict:
    """The append-only verdict record stored inside Result ``evidence``."""
    reqs = tuple((r.as_dict() if isinstance(r, EvidenceRequirement) else dict(r))
                 for r in (requirements or ()))
    verdict = evaluate_mandatory_evidence(reqs, evidence,
                                          owner_authorized_na=owner_authorized_na)
    return {"verdict": verdict.code, "ok": verdict.ok,
            "satisfied": list(verdict.satisfied),
            "waived": list(verdict.waived), "requirements": list(reqs),
            "owner_authorized_na": dict(owner_authorized_na or {})}


def evaluate_recorded_mandatory_evidence(evidence) -> MandatoryEvidenceVerdict:
    """Re-evaluate the recorded block with the SAME evaluator (Acceptance side).

    Historical records carry no block: that is a compatible, explicit
    ``EVIDENCE-NO-REQUIREMENTS`` — never a silent pass of an unevaluated slot.
    """
    block = (evidence or {}).get(MANDATORY_EVIDENCE_KEY)
    if not isinstance(block, dict):
        return MandatoryEvidenceVerdict(True, EVIDENCE_NO_REQUIREMENTS,
                                        "no mandatory evidence declared")
    verdict = evaluate_mandatory_evidence(
        block.get("requirements") or (), evidence,
        owner_authorized_na=block.get("owner_authorized_na"))
    if not verdict.ok:
        return verdict
    if str(block.get("verdict") or "") != verdict.code:
        return MandatoryEvidenceVerdict(
            False, EVIDENCE_RECORD_MISMATCH,
            f"recorded verdict {block.get('verdict')!r} != re-evaluated "
            f"{verdict.code!r}")
    return verdict
