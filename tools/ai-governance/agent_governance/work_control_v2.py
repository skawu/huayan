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

# --- #2776 Owner-authored machine execution policy ---------------------------
#
# A READY task must be able to hand a winning Worker enough SEMANTIC execution
# bounds that the Worker needs no invention.  The policy is Owner-authored task
# Authority and therefore part of the exact Work Control schema: it is parsed and
# validated exactly like every other field, and it deliberately owns ONLY the
# semantic bounds.  Volatile live facts (the selected accepted control-plane
# commit, the live carrier head, the claim/lease, the writer/workspace identity
# and the assignment generation) MUST be fresh-read mechanically at acquisition
# time and can never be frozen into an Owner-authored task fact.
EXECUTION_POLICY_KEY = "execution_policy"
EXECUTION_POLICY_SCHEMA = "huayan.execution-policy/v1"

#: Canonical carrier kinds (single definition; the Owner Dispatcher imports it).
CARRIER_SOURCE = "SOURCE"
CARRIER_NON_SOURCE = "NON_SOURCE_VALIDATION"
CARRIER_KINDS = (CARRIER_SOURCE, CARRIER_NON_SOURCE)

#: NON_SOURCE truth refs are the maintained truth branches only.
NON_SOURCE_TRUTH_REFS = ("develop", "main")

_EXECUTION_POLICY_FIELDS = (
    "schema", "carrier_kind", "carrier_ref", "allow_commit", "allow_push",
    "stop_after_push", "temporary_helper_budget", "wall_deadline_seconds",
    "allowed_files", "allowed_maintained_tools", "edit_mechanism", "truth_ref",
)

#: Keys that are live/rotating facts and therefore NEVER Owner-frozen policy.
_EXECUTION_POLICY_VOLATILE_KEYS = (
    "accepted_control_plane_commit", "expected_remote_head", "head_sha", "branch",
    "pr", "issue", "lease_id", "claim_id", "writer_id", "workspace_id",
    "assignment_generation", "packet_id", "dispatch_id", "repository", "round",
)

_EDIT_MECHANISM = "editor|apply_patch|maintained_tool"
_MAX_WALL_DEADLINE_SECONDS = 86_400

#: #2776 round-2: a SOURCE carrier may be declared BRANCH-FIRST (``branch:<ref>``)
#: so the first authorized push creates the branch -- no pre-created PR and no
#: no-op commit are required.  Only a maintained feature branch class is legal
#: (mirrors ``.agents/registry.json`` ``git_policy.branch_patterns.feature``).
_FEATURE_BRANCH_RE = re.compile(r"^feature/[1-9][0-9]*-[a-z0-9]+(?:-[a-z0-9]+)*$")


@dataclass(frozen=True)
class ExecutionPolicy:
    """Owner-authored semantic execution bounds for one READY task (#2776).

    The policy is a task fact: the Worker consumes it read-only and may never
    synthesize, widen or re-order it.  Carrier kind/reference, allowed files and
    tools, commit/push permission and the helper budget are SEMANTIC bounds, so
    they belong here; live refs/heads/leases are acquired mechanically instead.
    """

    schema: str
    carrier_kind: str
    carrier_ref: str
    allow_commit: bool
    allow_push: bool
    stop_after_push: bool
    temporary_helper_budget: int
    wall_deadline_seconds: int
    allowed_files: tuple = ()
    allowed_maintained_tools: tuple = ()
    edit_mechanism: str = _EDIT_MECHANISM
    truth_ref: str = ""

    def as_dict(self) -> dict[str, Any]:
        return asdict(self)

    def carrier_kind_of_ref(self) -> str:
        """``pr`` / ``branch`` / ``issue`` -- the exact encoded carrier class."""
        return str(self.carrier_ref).partition(":")[0]

    def carrier_number(self) -> int:
        """The exact canonical carrier number encoded by ``carrier_ref``."""
        prefix, _, number = str(self.carrier_ref).partition(":")
        if prefix not in ("pr", "issue") or not number.isdigit():
            raise ValueError(
                f"carrier_ref {self.carrier_ref!r} carries no carrier number")
        return int(number)

    def is_branch_first(self) -> bool:
        """True for a SOURCE carrier created by the assignment's first push."""
        return self.carrier_kind == CARRIER_SOURCE \
            and self.carrier_kind_of_ref() == "branch"

    def carrier_branch(self) -> str:
        """The exact branch declared by a branch-first SOURCE carrier."""
        if not self.is_branch_first():
            raise ValueError("carrier_ref is not a branch-first SOURCE reference")
        return str(self.carrier_ref).partition(":")[2]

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
    #: #2686 canonical REQUIRED-EVIDENCE manifest: a task fact authored by the
    #: Owner/authority side, consumed read-only by Result publication.
    required_evidence: tuple = ()  # ((evidence_id, kind, assertion_id, waiver), ...)
    #: #2776 Owner-authored machine execution policy.  Optional: a task that is
    #: not meant to be mechanically acquired simply omits it.
    execution_policy: ExecutionPolicy | None = None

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
    # #2686: the canonical required-evidence manifest is part of the task
    # contract, so it is schema-validated exactly like every other field.
    for entry in (control.required_evidence or ()):
        if not isinstance(entry, dict) \
                or not str(entry.get("evidence_id") or "").strip():
            return "bad:required_evidence"
        if str(entry.get("kind") or RUNTIME_PROOF) not in REQUIRED_EVIDENCE_KINDS:
            return "bad:required_evidence.kind"
        if entry.get("waiver") is not None \
                and not isinstance(entry.get("waiver"), dict):
            return "bad:required_evidence.waiver"
    # #2776: an Owner-authored execution policy is part of the exact task
    # contract, so it is schema-validated with the same fail-closed strictness.
    if control.execution_policy is not None:
        problem = validate_execution_policy(control.execution_policy)
        if problem:
            return f"execution_policy:{problem}"
    return None


def validate_execution_policy(policy: ExecutionPolicy) -> str | None:
    """Exact schema validation of one Owner-authored execution policy.

    Returns a stable diagnosis fragment or ``None`` when the policy is exactly
    valid.  Nothing here is inferred: every bound must be stated by the task.
    """
    if not isinstance(policy, ExecutionPolicy):
        return "not-a-policy"
    for name in ("schema", "carrier_kind", "carrier_ref", "edit_mechanism",
                 "truth_ref"):
        # #2776 round-2: exact typing only.  A silent str() coercion must never
        # turn a malformed Owner policy into an authorized execution surface.
        if not isinstance(getattr(policy, name), str):
            return f"bad:{name}"
    if policy.schema != EXECUTION_POLICY_SCHEMA:
        return "bad:schema"
    if policy.carrier_kind not in CARRIER_KINDS:
        return "bad:carrier_kind"
    prefix, sep, value = policy.carrier_ref.partition(":")
    if not sep or not value:
        return "bad:carrier_ref"
    if policy.carrier_kind == CARRIER_SOURCE:
        if prefix == "pr":
            if not value.isdigit() or int(value) <= 0:
                return "bad:carrier_ref"
        elif prefix == "branch":
            # branch-first SOURCE: the first authorized push creates the branch.
            if not _FEATURE_BRANCH_RE.fullmatch(value):
                return "bad:carrier_ref.branch"
        else:
            return "bad:carrier_ref.kind"
    elif prefix != "issue" or not value.isdigit() or int(value) <= 0:
        return "bad:carrier_ref.kind"
    for name in ("allow_commit", "allow_push", "stop_after_push"):
        if not isinstance(getattr(policy, name), bool):
            return f"bad:{name}"
    budget = policy.temporary_helper_budget
    if isinstance(budget, bool) or not isinstance(budget, int) or budget != 0:
        return "bad:temporary_helper_budget"
    deadline = policy.wall_deadline_seconds
    if isinstance(deadline, bool) or not isinstance(deadline, int) \
            or not (1 <= deadline <= _MAX_WALL_DEADLINE_SECONDS):
        return "bad:wall_deadline_seconds"
    if str(policy.edit_mechanism or "") != _EDIT_MECHANISM:
        return "bad:edit_mechanism"
    for name in ("allowed_files", "allowed_maintained_tools"):
        values = getattr(policy, name)
        if not isinstance(values, (tuple, list)):
            return f"bad:{name}"
        for value in values:
            if not isinstance(value, str) or not value.strip():
                return f"bad:{name}"
    if policy.carrier_kind == CARRIER_NON_SOURCE:
        # #2926 §8.2: a NON_SOURCE assignment can never authorize source/ref
        # mutation and must bind a maintained truth ref.
        if policy.allow_commit or policy.allow_push:
            return "bad:non-source-mutation"
        if str(policy.truth_ref or "") not in NON_SOURCE_TRUTH_REFS:
            return "bad:truth_ref"
    elif str(policy.truth_ref or "").strip():
        return "bad:source-with-truth_ref"
    return None


def parse_execution_policy(raw: Any) -> tuple[ExecutionPolicy | None, str]:
    """Parse one Owner-authored execution policy; fail closed on any doubt.

    Returns ``(policy, diagnosis)``.  An absent value is the explicit
    compatibility shape ("no policy declared"); anything present must be an
    exactly-valid policy object.  Live/rotating keys are rejected outright so an
    Owner-authored task fact can never freeze a control-plane commit, a carrier
    head, a lease or an executor identity.
    """
    if raw is None:
        return None, ""
    if not isinstance(raw, dict):
        return None, "policy must be an object"
    volatile = sorted(set(raw) & set(_EXECUTION_POLICY_VOLATILE_KEYS))
    if volatile:
        return None, f"volatile keys must be acquired, not frozen: {volatile}"
    unknown = sorted(set(raw) - set(_EXECUTION_POLICY_FIELDS))
    if unknown:
        return None, f"unknown policy fields {unknown}"
    missing = sorted(set(_EXECUTION_POLICY_FIELDS) - set(raw))
    if missing:
        return None, f"missing policy fields {missing}"
    data = dict(raw)
    for name in ("allowed_files", "allowed_maintained_tools"):
        values = data.get(name)
        if not isinstance(values, (list, tuple)):
            return None, f"bad:{name}"
        for value in values:
            # exact typing only: no str() coercion of a malformed path/tool entry
            if not isinstance(value, str) or not value.strip():
                return None, f"bad:{name}"
        data[name] = tuple(values)
    try:
        policy = ExecutionPolicy(**data)
    except TypeError as exc:
        return None, f"policy construction failed: {exc}"
    problem = validate_execution_policy(policy)
    if problem:
        return None, problem
    return policy, ""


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
    if missing - {"correction", REQUIRED_EVIDENCE_KEY, EXECUTION_POLICY_KEY}:
        return None, WC2_MALFORMED, f"missing WC fields {sorted(missing)}"
    data = dict(data)
    # A body without the manifest is the explicit compatibility shape
    # (#2674 fixture 10): absent means "no required evidence declared".
    data[REQUIRED_EVIDENCE_KEY] = tuple(
        dict(entry) if isinstance(entry, dict) else entry
        for entry in (data.get(REQUIRED_EVIDENCE_KEY) or ()))
    # #2776: absent execution policy is the explicit compatibility shape too.
    policy, policy_problem = parse_execution_policy(data.get(EXECUTION_POLICY_KEY))
    if policy_problem:
        return None, WC2_MALFORMED, f"execution_policy:{policy_problem}"
    data[EXECUTION_POLICY_KEY] = policy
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
# Required evidence — #2686 Required end-state #3 / #2674 R1-R5.
#
# The manifest is a CANONICAL TASK FACT (Work Control ``required_evidence``,
# Owner side); publication and acceptance only CONSUME its projection, so a
# Developer reports PASS/BLOCKED evidence but can never define, widen or
# downgrade a requirement.  An N/A waiver must resolve to an EXISTING
# Owner/Acceptance authority fact via the authority layer (``native_v2_roles``)
# — no role allow-list and no project role ID exists here (#2661 assertion
# swapped -> ASSERTION-MISMATCH, #2663 other evidence id -> SUBSTITUTED,
# #2665 prose/non-executed proof -> NOT-RUNTIME-PROOF).
# --------------------------------------------------------------------------- #
RUNTIME_PROOF = "runtime-proof"
REQUIRED_EVIDENCE_KINDS = (RUNTIME_PROOF, "test", "readback", "diff")
REQUIRED_EVIDENCE_KEY = "required_evidence"
MANDATORY_EVIDENCE_KEY = "mandatory-evidence"

EVIDENCE_OK = "EVIDENCE-OK"
EVIDENCE_NO_REQUIREMENTS = "EVIDENCE-NO-REQUIREMENTS"
EVIDENCE_MISSING = "EVIDENCE-MISSING"
EVIDENCE_SUBSTITUTED = "EVIDENCE-SUBSTITUTED"
EVIDENCE_NOT_RUNTIME_PROOF = "EVIDENCE-NOT-RUNTIME-PROOF"
EVIDENCE_ASSERTION_MISMATCH = "EVIDENCE-ASSERTION-MISMATCH"
EVIDENCE_NA_UNAUTHORIZED = "EVIDENCE-NA-UNAUTHORIZED"
EVIDENCE_SOURCE_MISMATCH = "EVIDENCE-SOURCE-MISMATCH"


def required_evidence_projection(control) -> tuple[dict[str, Any], ...]:
    """The ONE projection of the canonical manifest (never a caller input)."""
    return tuple({"evidence_id": str(e.get("evidence_id") or ""),
                  "kind": str(e.get("kind") or RUNTIME_PROOF),
                  "assertion_id": str(e.get("assertion_id") or ""),
                  "waiver": dict(e.get("waiver") or {})}
                 for e in (getattr(control, REQUIRED_EVIDENCE_KEY, ()) or ())
                 if isinstance(e, dict))


def evaluate_required_evidence(requirements, evidence, *,
                               authorized_na=None) -> dict[str, Any]:
    """The ONE pure evaluator; the returned record IS the append-only verdict."""
    reqs = [dict(r) for r in (requirements or ()) if isinstance(r, dict)]
    facts = {k: dict(v) for k, v in (authorized_na or {}).items()}

    def record(ok, code, reason, satisfied=(), waived=()) -> dict[str, Any]:
        return {"ok": ok, "verdict": code, "reason": reason,
                "requirements": reqs, "satisfied": list(satisfied),
                "waived": list(waived), "authorized_na": facts}

    if not reqs:
        return record(True, EVIDENCE_NO_REQUIREMENTS,
                      "no required evidence declared")
    satisfied: list = []
    waived: list = []
    for req in reqs:
        eid = str(req.get("evidence_id") or "")
        if not eid:
            return record(False, EVIDENCE_SOURCE_MISMATCH,
                          "canonical requirement lacks evidence_id")
        if req.get("waiver"):
            # NOT_APPLICABLE only with an EXISTING Owner/Acceptance authority
            # fact resolved by the authority layer (native_v2_roles).
            if not str((facts.get(eid) or {}).get("authority_id") or ""):
                return record(False, EVIDENCE_NA_UNAUTHORIZED,
                              f"{eid!r} N/A needs an existing Owner/Acceptance "
                              "authority fact", satisfied, waived)
            waived.append(eid)
            continue
        entry = (evidence or {}).get(eid)
        if entry is None:
            return record(False, EVIDENCE_MISSING,
                          f"required evidence {eid!r} absent", satisfied, waived)
        if not isinstance(entry, dict):
            return record(False, EVIDENCE_NOT_RUNTIME_PROOF,
                          f"{eid!r} is prose, not machine proof",
                          satisfied, waived)
        executed = (entry.get("kind") == RUNTIME_PROOF
                    and str(entry.get("command") or "").strip()
                    and str(entry.get("assertion") or "").strip()
                    and entry.get("exit_code") == 0)
        if str(req.get("kind") or RUNTIME_PROOF) == RUNTIME_PROOF and not executed:
            return record(False, EVIDENCE_NOT_RUNTIME_PROOF,
                          f"{eid!r} must be an executed passing runtime proof",
                          satisfied, waived)
        if str(entry.get("evidence_id") or eid) != eid:
            return record(False, EVIDENCE_SUBSTITUTED,
                          f"{eid!r} substituted by {entry.get('evidence_id')!r}",
                          satisfied, waived)
        if str(req.get("assertion_id") or "") \
                and entry.get("assertion") != req["assertion_id"]:
            return record(False, EVIDENCE_ASSERTION_MISMATCH,
                          f"required assertion {req['assertion_id']!r} absent",
                          satisfied, waived)
        satisfied.append(eid)
    return record(True, EVIDENCE_OK, "required evidence satisfied",
                  satisfied, waived)


def verify_mandatory_evidence(evidence, control=None) -> dict[str, Any]:
    """Re-evaluate a recorded verdict with the SAME evaluator (Acceptance side).

    With canonical facts supplied, the recorded requirements must equal their
    projection (a publication that redefined them fails closed with
    ``EVIDENCE-SOURCE-MISMATCH``); a historical record without a block stays an
    explicit ``EVIDENCE-NO-REQUIREMENTS``.
    """
    block = (evidence or {}).get(MANDATORY_EVIDENCE_KEY)
    if not isinstance(block, dict):
        return evaluate_required_evidence((), {})
    recorded = [dict(r) for r in (block.get("requirements") or ())]
    if control is not None \
            and recorded != list(required_evidence_projection(control)):
        return {"ok": False, "verdict": EVIDENCE_SOURCE_MISMATCH,
                "reason": "recorded requirements differ from canonical facts",
                "requirements": recorded, "satisfied": [], "waived": [],
                "authorized_na": dict(block.get("authorized_na") or {})}
    return evaluate_required_evidence(recorded, evidence,
                                      authorized_na=block.get("authorized_na"))
