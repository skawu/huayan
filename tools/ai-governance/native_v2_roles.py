#!/usr/bin/env python3
"""V3 final operating model: role triggers, role views, global Developer pool.

Implements Owner Decision (issue #2552, comment 5474440684) sections 1-7 as
IO-free pure logic so every rule is deterministically testable:

  B1  canonical role-trigger registry projection + pure parser/router
  B2  Role Queue View -- derived read-only state over ONE canonical work pool
  B3  ONE global Native-v2 Developer Ready Queue (role views never partition it)
  B4  Agent-global one-active-task occupancy invariant
  B5  Developer-Closable Ready gate (static contract fact, not a Work Control field)
  B6  single-task execution closure ordering
  B7  disposable workspace release preconditions

Nothing here reads git, GitHub or the filesystem. Adapters supply live facts.
No second task store, queue, carrier, daemon or mutable role queue is created:
every view is a projection of the same canonical GitHub work pool.
"""
from __future__ import annotations

import re
from dataclasses import dataclass, field
from typing import Any, Callable, Iterable, Mapping, Sequence

# --------------------------------------------------------------------------- #
# B1. Canonical role-trigger registry projection
# --------------------------------------------------------------------------- #

#: Canonical human trigger layer. Exactly one canonical phrase per role.
CANONICAL_ROLE_TRIGGERS: dict[str, str] = {
    "作为产品负责人，执行当前工作": "HR-01",
    "作为架构负责人，执行当前工作": "HR-02",
    "作为项目交付负责人，执行当前工作": "HR-03",
    "作为工程体系负责人，执行当前工作": "HR-04",
    "作为质量与发布负责人，执行当前工作": "HR-05",
    "作为项目高级开发工程师，执行当前工作": "HR-DEV-01",
}

#: Roles that own an autonomous generic execution path.
AUTONOMOUS_ROLES: frozenset[str] = frozenset({
    "HR-01", "HR-02", "HR-03", "HR-04", "HR-05", "HR-DEV-01",
})

#: HR-00 Human Owner is NOT an autonomous generic execution role.
NON_AUTONOMOUS_ROLES: frozenset[str] = frozenset({"HR-00"})

#: Historical generic phrases. They may ONLY normalize to the same role-aware
#: Native-v2 path and MUST be machine-marked deprecated. Retaining recognition
#: here never creates a second resolver, queue or authority.
DEPRECATED_GENERIC_TRIGGERS: tuple[str, ...] = (
    "执行当前 Owner 调度",
    "准备当前 Ready 工作",
    "审查当前待审工作",
    "执行当前 Ready 工作",
    "执行当前 Ready 队列",
)

#: Registry key holding the machine projection of the canonical trigger table.
REGISTRY_TRIGGER_KEY = "native_v2_role_triggers"

#: P0-C: canonical Agent identity → cargo role registry. A Work Goal's role is
#: bound ONLY from the registered agent_id of its live Claim v2 / Result v2. An
#: Agent may NEVER self-assert a role; scan classifies strictly from this table.
#: Keys are matched as prefixes of the live `agent_id` carrier string.
AGENT_ROLE_REGISTRY: dict[str, str] = {
    "codebuddy-maoxu-huayan-ws-main": "HR-DEV-01",
    "codebuddy-maoxu": "HR-DEV-01",
}


def autonomous_role_for_agent(agent_id: str | None) -> str | None:
    """Resolve the canonical cargo role strictly from the registered agent_id.

    Returns None when the agent_id is missing or not registered, so the caller
    must treat an unregistered self-asserted role as invalid (never trusted).
    """
    if not agent_id or not str(agent_id).strip():
        return None
    aid = str(agent_id).strip()
    for prefix, role in AGENT_ROLE_REGISTRY.items():
        if aid == prefix or aid.startswith(prefix):
            return role
    return None

#: Registry key holding the V3 operating-model projection.
REGISTRY_MODEL_KEY = "native_v2_operating_model"

#: Canonical role-trigger projection schema version.
ROLE_TRIGGER_SCHEMA_VERSION = 1

#: Canonical Developer closure statement (B5). Static authoring/admission fact.
DEVELOPER_CLOSURE_STATEMENT = "Result v2 / waiting-review"
DEVELOPER_CLOSURE_FIELD = "developer_closure"

#: Developer execution role accepted for Developer-executed tasks.
DEVELOPER_ROLE = "HR-DEV-01"

#: B6 canonical single-task execution closure chain.
EXECUTION_CLOSURE_CHAIN: tuple[str, ...] = (
    "Claim",
    "isolated workspace",
    "implementation",
    "required validation",
    "commit",
    "push",
    "exactly-one Draft PR create/update",
    "Result v2",
    "waiting-review",
)

#: Result status that releases Developer execution ownership (B4).
RELEASE_RESULT_STATUS = "waiting-review"

#: Status values ordering used by the ONE global Ready Queue (B3).
PRIORITY_ORDER: tuple[str, ...] = ("P0", "P1", "P2", "P3")


class RoleModelError(RuntimeError):
    """Raised when the V3 operating model is violated or facts are unreadable."""


@dataclass(frozen=True)
class TriggerRoute:
    """Result of routing a human trigger phrase."""

    role: str | None
    canonical: bool
    deprecated: bool
    kind: str
    phrase: str | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "role": self.role,
            "canonical": self.canonical,
            "deprecated": self.deprecated,
            "kind": self.kind,
            "phrase": self.phrase,
            "autonomous": self.role in AUTONOMOUS_ROLES if self.role else False,
        }


# --------------------------------------------------------------------------- #
# B1: registry projection
# --------------------------------------------------------------------------- #

def role_trigger_projection() -> dict[str, Any]:
    """Return the canonical Registry machine projection for role triggers."""
    return {
        "schema_version": ROLE_TRIGGER_SCHEMA_VERSION,
        "canonical_form": "作为{角色}，执行当前工作",
        "triggers": dict(sorted(CANONICAL_ROLE_TRIGGERS.items())),
        "non_autonomous_roles": sorted(NON_AUTONOMOUS_ROLES),
        "deprecated_generic_triggers": list(DEPRECATED_GENERIC_TRIGGERS),
        "deprecated_normalization": "same-role-aware-native-v2-path",
    }


def operating_model_projection() -> dict[str, Any]:
    """Return the Registry machine projection for the V3 operating model."""
    return {
        "schema_version": 1,
        "one_canonical_work_pool": True,
        "role_queues_are_views_only": True,
        "developer_queue_scope": "global",
        "developer_ordering": "priority>queue_order>issue",
        "one_active_task_per_agent": True,
        "developer_closure_field": DEVELOPER_CLOSURE_FIELD,
        "developer_closure_statement": DEVELOPER_CLOSURE_STATEMENT,
        "execution_closure_chain": list(EXECUTION_CLOSURE_CHAIN),
        "release_result_status": RELEASE_RESULT_STATUS,
        "workspace_authority": False,
    }


def role_triggers_from_registry(registry: Mapping[str, Any]) -> dict[str, str]:
    """Load the canonical trigger table from the Registry projection.

    Fail-closed: a missing, malformed or unreadable projection is an error, so a
    dual/ambiguous trigger semantics can never silently emerge.
    """
    policies = registry.get("governance_policies")
    if not isinstance(policies, Mapping):
        raise RoleModelError("Registry governance_policies missing")
    projection = policies.get(REGISTRY_TRIGGER_KEY)
    if not isinstance(projection, Mapping):
        raise RoleModelError(f"Registry {REGISTRY_TRIGGER_KEY} projection missing")
    if projection.get("schema_version") != ROLE_TRIGGER_SCHEMA_VERSION:
        raise RoleModelError("Registry role-trigger schema version unsupported")
    triggers = projection.get("triggers")
    if not isinstance(triggers, Mapping) or not triggers:
        raise RoleModelError("Registry role-trigger table unreadable")
    out: dict[str, str] = {}
    for phrase, role in triggers.items():
        if not isinstance(phrase, str) or not isinstance(role, str):
            raise RoleModelError("Registry role-trigger entry is not text")
        if not phrase.strip() or not role.strip():
            raise RoleModelError("Registry role-trigger entry is blank")
        out[phrase.strip()] = role.strip()
    if set(out.values()) & NON_AUTONOMOUS_ROLES:
        raise RoleModelError("Registry grants an autonomous trigger to a non-autonomous role")
    return out


# --------------------------------------------------------------------------- #
# B1: pure parser/router
# --------------------------------------------------------------------------- #

def route_trigger(text: Any,
                  triggers: Mapping[str, str] | None = None) -> TriggerRoute:
    """Route a human trigger phrase to exactly one role-aware path.

    Canonical phrases win over deprecated aliases; deprecated aliases normalize
    to the SAME role-aware path and are machine-marked ``deprecated=True``. A
    phrase carrying no recognized trigger is ``kind="none"`` (never a second
    semantics). Explicit Issue/PR targeting is a filter applied by callers on
    the same path and never changes ``role`` here.
    """
    table = dict(triggers) if triggers else dict(CANONICAL_ROLE_TRIGGERS)
    if not isinstance(text, str):
        return TriggerRoute(None, False, False, "none")
    value = text.strip()
    if not value:
        return TriggerRoute(None, False, False, "none")

    for phrase, role in table.items():
        if phrase and phrase in value:
            return TriggerRoute(role, True, False, "canonical", phrase)

    for phrase in DEPRECATED_GENERIC_TRIGGERS:
        if phrase in value:
            # Deprecated alias: machine-identifiable, normalizes to the same
            # role-aware Native-v2 path, never an independent resolver/queue.
            return TriggerRoute(None, False, True, "deprecated", phrase)

    return TriggerRoute(None, False, False, "none")


def resolve_role(text: Any, role_filter: str | None = None,
                 triggers: Mapping[str, str] | None = None) -> str | None:
    """Resolve the invoked role for a trigger, honouring an explicit role filter.

    Fail-closed: an explicit filter that contradicts the routed role yields
    ``None`` (no execution) rather than guessing.
    """
    route = route_trigger(text, triggers)
    if not route.canonical:
        return None
    if role_filter is not None and role_filter != route.role:
        return None
    if route.role in NON_AUTONOMOUS_ROLES:
        return None
    return route.role


# --------------------------------------------------------------------------- #
# B2. Role Queue View (derived only)
# --------------------------------------------------------------------------- #

#: Ownership fields reused from #2434 static ownership/authority surface.
OWNERSHIP_FIELDS: tuple[str, ...] = (
    "primary_responsible_role",
    "acceptance_role",
    "handoff_to",
    "execution_role",
)

#: Actions each role is permitted to take, per #2434 operating interface.
ROLE_ACTIONS: dict[str, tuple[str, ...]] = {
    "HR-01": ("product-decision", "acceptance-review"),
    "HR-02": ("architecture-decision", "acceptance-review"),
    "HR-03": ("delivery-scheduling", "ready-admission", "wbs-planning"),
    "HR-04": ("engineering-mechanism", "dispatch-issue", "merge"),
    "HR-05": ("acceptance", "release"),
    "HR-DEV-01": ("claim", "implement", "validate", "publish-result"),
}


@dataclass(frozen=True)
class RoleQueueItem:
    issue: int
    state: str
    action: str
    reason: str

    def as_dict(self) -> dict[str, Any]:
        return {"issue": self.issue, "state": self.state,
                "action": self.action, "reason": self.reason}


def role_queue_view(items: Iterable[Mapping[str, Any]], role: str,
                    *, strict: bool = False) -> list[RoleQueueItem]:
    """Derive the Role Queue View for ``role`` from ONE canonical work pool.

    Read/derived state only: nothing is stored and the pool is never filtered
    into a per-role store. Ownership is read from #2434 static fields; missing
    or ambiguous ownership fails closed (the item is reported as blocked rather
    than silently offered).
    """
    if role not in ROLE_ACTIONS:
        raise RoleModelError(f"unknown role {role!r}")
    if role in NON_AUTONOMOUS_ROLES:
        raise RoleModelError(f"role {role!r} has no autonomous queue view")

    allowed = ROLE_ACTIONS[role]
    out: list[RoleQueueItem] = []
    for item in items:
        if not isinstance(item, Mapping):
            if strict:
                raise RoleModelError("work pool item is not a mapping")
            continue
        issue = item.get("issue")
        if not isinstance(issue, int) or issue <= 0:
            if strict:
                raise RoleModelError("work pool item has unreadable issue identity")
            continue
        state = str(item.get("state") or "unknown")

        owners = {str(item.get(f) or "").strip() for f in OWNERSHIP_FIELDS}
        owners.discard("")
        action = _action_for(role, state, item)
        if action is None:
            continue
        if action not in allowed:
            # Action would exceed the invoked role authority -> fail closed.
            out.append(RoleQueueItem(issue, state, "blocked",
                                     f"action {action!r} exceeds {role} authority"))
            continue
        if not owners:
            if strict:
                raise RoleModelError(
                    f"issue #{issue} has no #2434 ownership field; fail-closed")
            out.append(RoleQueueItem(issue, state, "blocked",
                                     "ownership missing/ambiguous"))
            continue
        out.append(RoleQueueItem(issue, state, action,
                                 f"{role} owns action {action!r}"))
    return out


def _action_for(role: str, state: str, item: Mapping[str, Any]) -> str | None:
    """Map (role, pool state) to the single action the role may take."""
    if state == "ready" and role == "HR-DEV-01":
        return "claim"
    if state == "waiting-review":
        if role == "HR-05":
            return "acceptance"
        if role in ("HR-01", "HR-02"):
            return "acceptance-review"
        if role == "HR-04":
            return "merge"
    if state == "blocked" and role == "HR-03":
        return "delivery-scheduling"
    if state == "executing" and role == "HR-DEV-01":
        return item.get("_resume_action") or "implement"
    if state == "defined" and role == "HR-03":
        return "ready-admission"
    return None


# --------------------------------------------------------------------------- #
# B3. ONE global Developer Ready Queue
# --------------------------------------------------------------------------- #

def _priority_rank(item: Mapping[str, Any]) -> int:
    priority = str(item.get("priority") or "").strip().upper()
    try:
        return PRIORITY_ORDER.index(priority)
    except ValueError:
        return len(PRIORITY_ORDER)


def global_developer_ready_queue(
        items: Iterable[Mapping[str, Any]]) -> list[Mapping[str, Any]]:
    """Order ONE global Native-v2 Ready Queue for Developer execution.

    Ordering is ``P0>P1>P2>P3 -> queue_order -> Issue``. The task source and
    Primary Responsible Role must never partition this queue; ``executor_profile``
    is capability compatibility only and is applied by callers as a filter,
    never as an organizational split.
    """
    rows = [i for i in items if isinstance(i, Mapping) and i.get("state") == "ready"]
    return sorted(rows, key=lambda i: (
        _priority_rank(i),
        _queue_order(i),
        _issue_of(i),
    ))


def _queue_order(item: Mapping[str, Any]) -> int:
    value = item.get("queue_order")
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        return 1 << 30
    return int(value)


def _issue_of(item: Mapping[str, Any]) -> int:
    value = item.get("issue")
    return value if isinstance(value, int) and value > 0 else 1 << 30


# --------------------------------------------------------------------------- #
# B4. Agent-global one-active-task occupancy
# --------------------------------------------------------------------------- #

@dataclass(frozen=True)
class GenerationState:
    """Per-generation live facts for one Issue/package.

    ``winner_agent_id`` is the live winning Claim owner for that generation, or
    ``None`` when the generation has no live winning claim.
    ``has_waiting_review`` is True when that generation carries a valid current
    Result v2 ``waiting-review`` for the winning agent.
    """

    issue: int
    package_id: str
    winner_agent_id: str | None = None
    has_waiting_review: bool = False


@dataclass(frozen=True)
class AgentOccupancy:
    """Agent-global occupancy derived from live GitHub facts only."""

    state: str                 # "free" | "own" | "released" | "breach"
    issues: tuple[int, ...] = field(default_factory=tuple)
    reason: str = ""

    def as_dict(self) -> dict[str, Any]:
        return {"state": self.state, "issues": list(self.issues),
                "reason": self.reason}


def agent_occupancy(generations: Sequence[GenerationState],
                    agent_id: str) -> AgentOccupancy:
    """Derive agent-global occupancy across ALL current v2 generations.

    Rules (Owner Decision section 4 / Q13):
      * no live winning claim owned by ``agent_id``             -> ``free``
      * exactly one live winning claim whose generation lacks a valid current
        ``waiting-review`` Result -> ``own``: generic Developer execution MUST
        resume/continue that task and MUST NOT Claim another, even if a
        higher-priority Ready task appears
      * that generation has a valid ``waiting-review`` Result  -> ``released``
        (a released generation is NOT active occupancy: the Developer may take
        another global Ready task)
      * more than one ACTIVE (non-released) winning claim for the same agent
        -> ``breach`` (hard BLOCK, fail-closed)

    A generation whose winner is this agent but that already carries a valid
    ``waiting-review`` Result is not active occupancy: counting it before the
    breach check would wrongly BLOCK one-active-task agents that legitimately
    published their Result and moved on (live-acceptance finding, #2552).
    No local branch/worktree/history may be used to infer occupancy.
    """
    if not isinstance(agent_id, str) or not agent_id.strip():
        raise RoleModelError("agent_id must be a non-empty string")
    agent = agent_id.strip()

    mine = [g for g in generations
            if isinstance(g, GenerationState) and g.winner_agent_id == agent]
    if not mine:
        return AgentOccupancy("free", (), "no live winning claim for this agent")

    active = [g for g in mine if not g.has_waiting_review]
    released_issues = tuple(sorted(g.issue for g in mine if g.has_waiting_review))

    if len(active) > 1:
        issues = tuple(sorted(g.issue for g in active))
        return AgentOccupancy(
            "breach", issues,
            f"agent owns {len(active)} active winning claims "
            f"(released: {list(released_issues)}); "
            "one-active-task invariant violated")

    if active:
        only = active[0]
        return AgentOccupancy(
            "own", (only.issue,),
            "live winning claim without waiting-review Result; resume/continue only")
    return AgentOccupancy(
        "released", released_issues,
        "current Result waiting-review releases Developer ownership")

def occupancy_allows_new_claim(occupancy: AgentOccupancy) -> bool:
    """A new Claim is allowed only when the agent is free or released."""
    return occupancy.state in ("free", "released")


def select_for_agent(queue: Sequence[Mapping[str, Any]],
                     occupancy: AgentOccupancy) -> Mapping[str, Any] | None:
    """Select the next global Ready task honouring agent-global occupancy.

    When the agent already owns a live task, selection MUST NOT return a
    different task -- the caller resumes the owned one instead.
    """
    if occupancy.state == "own":
        target = occupancy.issues[0] if occupancy.issues else None
        for item in queue:
            if item.get("issue") == target:
                return item
        return None
    if occupancy.state == "breach":
        return None
    return queue[0] if queue else None


# --------------------------------------------------------------------------- #
# B5. Developer-Closable Ready gate
# --------------------------------------------------------------------------- #

#: Task types accepted by the project Atomic Task Gate for Developer closure.
ATOMIC_TASK_TYPES: frozenset[str] = frozenset({
    "AtomicTask", "FunctionalRevision",
})

#: Static authoring fact lines in the issue body (ISSUE_TEMPLATE surface).
BODY_WORK_TYPE_FIELD = "Work Type"
BODY_EXECUTION_ROLE_FIELD = "Execution Role"
BODY_DEVELOPER_CLOSURE_FIELD = "Developer Closure"


def static_developer_contract(issue: Mapping[str, Any] | None) -> dict[str, Any]:
    """Compose the Developer-closability contract from LIVE GitHub facts only.

    Sources (both authoritative, both read fresh by the caller):
      * the issue body's static authoring lines (ISSUE_TEMPLATE surface):
        ``Work Type:``, ``Execution Role:``, ``Developer Closure:``;
      * the execution block JSON (work_goal_id / route / owner_gate /
        max_rounds) via ``check_execution_contract.parse_execution_block``.

    Returns ``{}`` when any part is unreadable -- the caller then fails closed
    (Q14: missing/ambiguous static facts BLOCK before Ready, never guess).
    """
    contract: dict[str, Any] = {}
    if not isinstance(issue, Mapping):
        return contract
    body = issue.get("body") or ""

    def _body_field(name: str) -> str | None:
        match = re.search(rf"^{re.escape(name)}:\s*(\S[^\r\n]*)\s*$",
                          body, re.MULTILINE)
        return match.group(1).strip() if match else None

    work_type = _body_field(BODY_WORK_TYPE_FIELD)
    if work_type:
        contract["work_type"] = work_type
    execution_role = _body_field(BODY_EXECUTION_ROLE_FIELD)
    if execution_role:
        contract["execution_role"] = execution_role
    developer_closure = _body_field(BODY_DEVELOPER_CLOSURE_FIELD)
    if developer_closure:
        contract[DEVELOPER_CLOSURE_FIELD] = developer_closure

    # execution-block facts (exact IDs, never guessed)
    try:
        import check_execution_contract as ec  # local import: adapter layer

        block = ec.parse_execution_block(dict(issue))
    except Exception:  # noqa: BLE001 - unreadable facts fail closed
        return contract
    if isinstance(block, dict):
        for key in ("work_goal_id", "route", "owner_gate", "max_rounds"):
            if block.get(key) is not None:
                contract[key] = block[key]
    return contract


def developer_closure_of(contract: Mapping[str, Any]) -> str | None:
    """Read the static ``Developer Closure`` authoring fact from a task contract."""
    if not isinstance(contract, Mapping):
        return None
    value = contract.get(DEVELOPER_CLOSURE_FIELD)
    if not isinstance(value, str) or not value.strip():
        return None
    return value.strip()


def developer_closable(contract: Mapping[str, Any]) -> tuple[bool, str]:
    """Prove a task is Developer-closable from STATIC contract facts only.

    Requires all of:
      * an executable Atomic Task type accepted by the Atomic Task Gate;
      * exactly one Developer Execution Role;
      * an explicit Developer Closure == ``Result v2 / waiting-review``;
      * all required static execution facts unambiguous.
    Missing/non-atomic/ambiguous scope BLOCKs before Ready; closability is never
    inferred from chat or local state. This adds NO Work Control field: the
    frozen Work Control v2 19-field surface is unchanged.
    """
    if not isinstance(contract, Mapping):
        return False, "task contract unreadable"

    work_type = str(contract.get("work_type") or "").strip()
    if work_type not in ATOMIC_TASK_TYPES:
        return False, f"work_type {work_type!r} is not an executable Atomic Task type"

    execution_roles = contract.get("execution_roles")
    if isinstance(execution_roles, (list, tuple)):
        roles = [str(r).strip() for r in execution_roles if str(r).strip()]
    else:
        single = str(contract.get("execution_role") or "").strip()
        roles = [single] if single else []
    if len(roles) != 1:
        return False, f"requires exactly one Developer Execution Role, found {len(roles)}"
    if roles[0] != DEVELOPER_ROLE:
        return False, f"execution role {roles[0]!r} is not {DEVELOPER_ROLE}"

    closure = developer_closure_of(contract)
    if closure is None:
        return False, f"missing static {DEVELOPER_CLOSURE_FIELD} statement"
    if closure != DEVELOPER_CLOSURE_STATEMENT:
        return False, (f"{DEVELOPER_CLOSURE_FIELD}={closure!r} != "
                       f"{DEVELOPER_CLOSURE_STATEMENT!r}")

    for key in ("work_goal_id", "route", "owner_gate", "max_rounds"):
        value = contract.get(key)
        if value is None or (isinstance(value, str) and not value.strip()):
            return False, f"required static execution fact missing/ambiguous: {key}"

    return True, "developer-closable"


# --------------------------------------------------------------------------- #
# B6. Single-task execution closure
# --------------------------------------------------------------------------- #

def execution_closure_progress(steps: Sequence[str]) -> tuple[bool, str]:
    """Validate an execution trace against the canonical closure chain.

    ``Claim -> isolated workspace -> implementation -> required validation ->
    commit -> push -> exactly-one Draft PR create/update -> Result v2 ->
    waiting-review``. A selection/context-only return is a FAIL: the trace must
    reach ``waiting-review`` to release Developer ownership.
    """
    chain = list(EXECUTION_CLOSURE_CHAIN)
    trace = [s for s in steps if isinstance(s, str) and s.strip()]
    if not trace:
        return False, "empty execution trace"
    for i, step in enumerate(trace):
        if step not in chain:
            return False, f"unknown execution step {step!r}"
        if i and chain.index(step) <= chain.index(trace[i - 1]):
            return False, f"execution step {step!r} is out of closure order"
    if trace[-1] != "waiting-review":
        return False, "execution did not reach waiting-review (selection-only return)"
    return True, "closure-complete"


# --------------------------------------------------------------------------- #
# B7. Disposable workspace release
# --------------------------------------------------------------------------- #

@dataclass(frozen=True)
class ReleaseDecision:
    allowed: bool
    reason: str

    def as_dict(self) -> dict[str, Any]:
        return {"allowed": self.allowed, "reason": self.reason}


def workspace_release_decision(*, clean: bool, local_head: str | None,
                               remote_head: str | None,
                               result_readback_ok: bool) -> ReleaseDecision:
    """Decide whether a disposable task workspace may be mechanically released.

    Release is allowed only after a successful Result exact read-back AND the
    workspace is clean AND the local HEAD is proven exactly equal to the
    published canonical remote branch head. Dirty / ahead / diverged /
    unpublished state is fail-closed and never deleted or overwritten. The
    remote branch and PR always remain for Review/correction.
    """
    if not result_readback_ok:
        return ReleaseDecision(False, "Result exact read-back not proven")
    if not clean:
        return ReleaseDecision(False, "workspace is dirty; fail-closed")
    if not local_head or not remote_head:
        return ReleaseDecision(False, "branch head facts unreadable; fail-closed")
    if str(local_head).strip().lower() != str(remote_head).strip().lower():
        return ReleaseDecision(False, "local head != published remote head; fail-closed")
    return ReleaseDecision(True, "clean and equal to published remote state")


# --------------------------------------------------------------------------- #
# Composition helper for adapters
# --------------------------------------------------------------------------- #

def build_generation_states(
        controls: Sequence[Mapping[str, Any]],
        *,
        claims_by_issue: Mapping[int, Sequence[Mapping[str, Any]]],
        results_by_issue: Mapping[int, Sequence[Mapping[str, Any]]],
        arbitrate: Callable[[Sequence[Mapping[str, Any]]], Mapping[str, Any] | None],
) -> list[GenerationState]:
    """Build per-generation live states from GitHub facts (no local state).

    ``arbitrate`` returns the live winning Claim for one generation's claim
    list, or ``None`` when the generation has no live winner. Results are
    matched to the winning agent so a Result published by another agent can
    never release this agent's occupancy.
    """
    out: list[GenerationState] = []
    for control in controls:
        if not isinstance(control, Mapping):
            continue
        issue = control.get("issue")
        if not isinstance(issue, int) or issue <= 0:
            continue
        package_id = str(control.get("package_id") or "")
        claims = list(claims_by_issue.get(issue) or ())
        winner = arbitrate(claims) if claims else None
        if winner is None:
            out.append(GenerationState(issue, package_id))
            continue
        winner_agent = str(winner.get("agent_id") or "").strip()
        has_review = False
        for result in results_by_issue.get(issue) or ():
            if not isinstance(result, Mapping):
                continue
            if str(result.get("agent_id") or "").strip() != winner_agent:
                continue
            if str(result.get("status") or "").strip() == RELEASE_RESULT_STATUS:
                has_review = True
                break
        out.append(GenerationState(issue, package_id, winner_agent or None, has_review))
    return out
