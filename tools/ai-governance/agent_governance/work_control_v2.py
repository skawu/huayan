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
    if owner_gate not in ("not-required", "approved"):
        return StructuralAdmissionResult(
            False, "SA-OWNER-GATE-UNSET",
            f"owner_gate={owner_gate!r} is not executable", evidence)
    return StructuralAdmissionResult(
        True, "SA-PASS", "structural facts exact", evidence)
