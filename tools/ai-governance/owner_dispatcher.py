#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Owner-side Local Execution Packet dispatch projection (#2770).

This module is deliberately NOT a Local-Agent task selector. It consumes facts
already read/proven by Owner-side ADS code, classifies why a task can/cannot be
dispatched, deterministically chooses one admissible task for one available
writer, and renders/replaces the single CURRENT Local Execution Packet carried
by an existing PR body.

It owns no GitHub transport, Claim, Result, lifecycle FSM, scheduler, daemon,
branch creation, workspace repair or Local-Agent continuation semantics.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from typing import Any, Callable, Iterable, Mapping

from agent_governance import github_store as _store
from agent_governance import work_control_v2 as wc

PACKET_MARKER = "<!-- huayan-local-execution-packet:v1 -->"
PACKET_SCHEMA = "huayan-local-execution-packet/v1"

#: #2926 canonical carrier kinds. ONE Owner Dispatcher resolves both kinds; this
#: is not a second queue/store/FSM/scheduler.
CARRIER_KIND_SOURCE = "SOURCE"
CARRIER_KIND_NON_SOURCE = "NON_SOURCE_VALIDATION"
CARRIER_KINDS = frozenset({CARRIER_KIND_SOURCE, CARRIER_KIND_NON_SOURCE})
#: NON_SOURCE truth refs are the maintained truth branches only.
NON_SOURCE_TRUTH_REFS = frozenset({"develop", "main"})

READY_DISPATCH = "READY_DISPATCH"
WAITING_DEPENDENCY = "WAITING_DEPENDENCY"
WAITING_REVIEW = "WAITING_REVIEW"
WAITING_WRITER = "WAITING_WRITER"
WAITING_CARRIER = "WAITING_CARRIER"
WAITING_CONFLICT = "WAITING_CONFLICT"
NOT_ADMISSIBLE = "NOT_ADMISSIBLE"

DISPATCH_STATES = frozenset({
    READY_DISPATCH,
    WAITING_DEPENDENCY,
    WAITING_REVIEW,
    WAITING_WRITER,
    WAITING_CARRIER,
    WAITING_CONFLICT,
    NOT_ADMISSIBLE,
})

_PRIORITY_ORDER = {
    "P0": 0,
    "P1": 1,
    "P2": 2,
    "P3": 3,
}
_HEX32 = re.compile(r"^[0-9a-f]{32}$")
_HEX40 = re.compile(r"^[0-9a-f]{40}$")
#: #2776 CP-A: the only legal branch-first SOURCE carrier ref class (an EXISTING
#: remote feature branch that has no PR yet).
_FEATURE_REF = re.compile(r"^feature/[1-9][0-9]*-[a-z0-9]+(?:-[a-z0-9]+)*$")
_IDENTITY = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$")
_PACKET_BLOCK = re.compile(
    re.escape(PACKET_MARKER) + r"\s*```json\s*.*?\s*```",
    re.DOTALL,
)


class OwnerDispatchError(RuntimeError):
    """Fail-closed Owner dispatcher contract violation."""


@dataclass(frozen=True)
class CarrierFacts:
    """Existing canonical carrier proven by Owner-side GitHub readback.

    ``pr`` is the carrier *number*: for a SOURCE assignment it is the OPEN PR
    number, for a #2926 NON_SOURCE_VALIDATION assignment it is the OPEN canonical
    Issue number (the publication seam is the same Issue resource).
    """

    pr: int
    branch: str
    head_sha: str
    #: #2926 canonical carrier kind (SOURCE when omitted).
    carrier_kind: str = CARRIER_KIND_SOURCE
    #: #2926 NON_SOURCE truth ref (``develop``/``main``); empty for SOURCE.
    truth_ref: str = ""
    #: #2776 round-2 branch-first SOURCE carrier (``branch:<feature/*>``): the
    #: canonical branch does not exist yet, so there is no PR to bind and
    #: ``pr`` stays 0 while ``head_sha`` is the exact base the first push starts
    #: from.
    branch_first: bool = False

    def validate(self) -> None:
        # #2776 round-2: a branch-first SOURCE carrier has no PR yet -- the first
        # authorized push creates the branch, so "no pre-created PR" and "no
        # no-op commit" are legal.  Every other carrier still requires its exact
        # canonical identity.
        if self.pr <= 0 and not self.branch_first:
            raise OwnerDispatchError("carrier PR must be a positive integer")
        if self.carrier_kind not in CARRIER_KINDS:
            raise OwnerDispatchError(
                f"carrier kind {self.carrier_kind!r} is not canonical")
        if self.carrier_kind == CARRIER_KIND_NON_SOURCE:
            # #2926 §8.2: the binding fact of a NON_SOURCE carrier is an exact
            # truth ref/head, never a source branch, and it can never authorize
            # source/ref mutation.
            if self.branch.strip():
                raise OwnerDispatchError(
                    "non-source carrier must not bind a source branch")
            if self.truth_ref.strip() not in NON_SOURCE_TRUTH_REFS:
                raise OwnerDispatchError(
                    "non-source carrier requires a maintained truth ref")
            if not _HEX40.fullmatch(self.head_sha.lower()):
                raise OwnerDispatchError(
                    "non-source carrier truth head must be a 40-hex commit")
            if self.branch_first:
                raise OwnerDispatchError(
                    "branch-first is a SOURCE-only carrier form")
            return
        if not self.branch.strip():
            raise OwnerDispatchError("carrier branch is required")
        if not _HEX40.fullmatch(self.head_sha.lower()):
            raise OwnerDispatchError("carrier head_sha must be a 40-hex commit")
        if self.branch_first and self.pr:
            raise OwnerDispatchError(
                "branch-first SOURCE carrier must not declare a carrier PR")


@dataclass(frozen=True)
class DispatchFacts:
    """Owner-proven facts for one task; no Local discovery is performed here."""

    issue: int
    work_goal_id: str
    package_id: str
    state: str
    priority: str
    queue_order: int
    owner_gate: str
    dispatch_id: str
    round: int
    dependencies_satisfied: bool
    admission_ok: bool = True
    admission_reason: str = ""
    pending_review: bool = False
    source_conflict: bool = False
    writer_available: bool = False
    writer_id: str = ""
    workspace_id: str = ""
    lease_id: str = ""
    carrier: CarrierFacts | None = None
    details: Mapping[str, Any] = field(default_factory=dict)
    #: #2776 Owner-authored machine execution policy (present exactly when the
    #: task may be mechanically acquired by a Worker).
    execution_policy: Mapping[str, Any] | None = None


@dataclass(frozen=True)
class DispatchProjection:
    issue: int
    status: str
    reason: str
    facts: DispatchFacts

    @property
    def ready(self) -> bool:
        return self.status == READY_DISPATCH


@dataclass(frozen=True)
class PacketPolicy:
    """Owner-supplied bounded execution policy for one already-selected task."""

    repository: str
    accepted_control_plane_commit: str
    temporary_helper_budget: int = 0
    allow_commit: bool = True
    allow_push: bool = True
    stop_after_push: bool = True
    edit_mechanism: str | None = None
    allowed_maintained_tools: tuple[str, ...] = ()
    forbidden_generated_helpers: bool = True
    allowed_files: tuple[str, ...] = ()
    #: Monotonic Owner assignment generation (#2770 dispatch-freshness).  Every
    #: published packet carries it so an executor can prove which assignment
    #: generation it consumed and cannot reuse a stale session snapshot.
    assignment_generation: int = 1
    #: #2926 canonical carrier kind of the packet being built.
    carrier_kind: str = CARRIER_KIND_SOURCE
    #: #2926 NON_SOURCE truth binding (required only for NON_SOURCE packets).
    truth_ref: str = ""
    truth_head: str = ""


def _validate_generation(facts: DispatchFacts) -> None:
    dispatch_id = str(facts.dispatch_id or "").strip().lower()
    if not _HEX32.fullmatch(dispatch_id):
        raise OwnerDispatchError("dispatch_id must be a 32-hex Work Control generation")
    if isinstance(facts.round, bool) or not isinstance(facts.round, int) or facts.round <= 0:
        raise OwnerDispatchError("round must be a positive integer")


def _validate_assignment(facts: DispatchFacts) -> None:
    for name, value in (("writer_id", facts.writer_id),
                        ("workspace_id", facts.workspace_id)):
        if not _IDENTITY.fullmatch(str(value or "")):
            raise OwnerDispatchError(
                f"{name} must be a stable 1..128 character executor identity")
    if not _HEX32.fullmatch(str(facts.lease_id or "").lower()):
        raise OwnerDispatchError("lease_id must be a 32-hex Owner assignment")


def classify(facts: DispatchFacts) -> DispatchProjection:
    """Classify one task without mutating lifecycle or selecting work locally."""
    if facts.issue <= 0:
        raise OwnerDispatchError("issue must be positive")
    _validate_generation(facts)
    if facts.state != wc.STATE_READY:
        if facts.pending_review:
            return DispatchProjection(
                facts.issue, WAITING_REVIEW,
                "Owner review/acceptance is pending", facts,
            )
        return DispatchProjection(
            facts.issue, NOT_ADMISSIBLE,
            f"Work Control state={facts.state!r} is not ready", facts,
        )
    if facts.owner_gate not in wc.EXECUTABLE_GATES:
        return DispatchProjection(
            facts.issue, NOT_ADMISSIBLE,
            f"owner_gate={facts.owner_gate!r} is not executable", facts,
        )
    if facts.pending_review:
        return DispatchProjection(
            facts.issue, WAITING_REVIEW,
            "current generation is waiting for Owner review", facts,
        )
    if not facts.dependencies_satisfied:
        return DispatchProjection(
            facts.issue, WAITING_DEPENDENCY,
            "one or more canonical execution dependencies are unsatisfied", facts,
        )
    if not facts.admission_ok:
        detail = str(facts.admission_reason or "canonical Project admission is not proven")
        return DispatchProjection(
            facts.issue, NOT_ADMISSIBLE,
            f"structural admission failed: {detail}", facts,
        )
    if facts.source_conflict:
        return DispatchProjection(
            facts.issue, WAITING_CONFLICT,
            "task overlaps an active source/build surface owned by another dispatch",
            facts,
        )
    if facts.carrier is None:
        return DispatchProjection(
            facts.issue, WAITING_CARRIER,
            "no exactly-one existing canonical OPEN carrier PR is proven", facts,
        )
    facts.carrier.validate()
    if not facts.writer_available:
        return DispatchProjection(
            facts.issue, WAITING_WRITER,
            "task is admissible but no compatible writer workspace is available", facts,
        )
    if not (facts.writer_id and facts.workspace_id and facts.lease_id):
        return DispatchProjection(
            facts.issue, WAITING_WRITER,
            "writer is available but no unique writer/workspace lease is assigned",
            facts,
        )
    _validate_assignment(facts)
    return DispatchProjection(
        facts.issue, READY_DISPATCH,
        "ready task has executable Owner gate, satisfied dependencies, no source conflict, one carrier and an available writer",
        facts,
    )


def _priority_key(priority: str) -> tuple[int, str]:
    value = str(priority or "").strip().upper()
    return (_PRIORITY_ORDER.get(value, 100), value)


def dispatch_order(projection: DispatchProjection) -> tuple[Any, ...]:
    """Canonical deterministic ordering for READY projections only."""
    facts = projection.facts
    return (
        *_priority_key(facts.priority),
        int(facts.queue_order),
        int(facts.issue),
        str(facts.work_goal_id),
    )


def select_one(facts: Iterable[DispatchFacts]) -> tuple[DispatchProjection | None,
                                                         list[DispatchProjection]]:
    """Select exactly one Owner-authorized candidate; return all projections too.

    This is intentionally cardinality-neutral. A higher-level Owner worker-pool
    allocator may call it once per available writer after removing already-bound
    tasks; Local Agent code must never call this function to discover work.
    """
    projections = [classify(item) for item in facts]
    ready = sorted((item for item in projections if item.ready), key=dispatch_order)
    return (ready[0] if ready else None, projections)

def select_many(
    facts: Iterable[DispatchFacts], writer_slots: int,
) -> tuple[list[DispatchProjection], list[DispatchProjection]]:
    """Select up to N tasks for distinct pre-provisioned Owner writer slots.

    The allocator supplies the slot identities in each DispatchFacts. This
    function never creates, renews or discovers a lease and never grants Local
    Agent task-selection authority.

    Allocation capacity identity is the *physical* ``workspace_id``, not the
    assignment epoch: two READY projections for one workspace are a safety error
    even when their ``lease_id`` differs, because a rotated lease never creates
    additional physical writer capacity (one mutable checkout/index/HEAD = one
    writer at a time). Under the current stable-identity contract one
    ``writer_id`` may not be bound to two different physical workspaces inside a
    single allocation cycle either. Duplicate carriers remain a safety error.
    """
    if isinstance(writer_slots, bool) or not isinstance(writer_slots, int):
        raise OwnerDispatchError("writer_slots must be an integer")
    if writer_slots < 0:
        raise OwnerDispatchError("writer_slots cannot be negative")

    projections = [classify(item) for item in facts]
    ready = sorted((item for item in projections if item.ready), key=dispatch_order)
    selected: list[DispatchProjection] = []
    workspace_writer: dict[str, str] = {}
    writer_workspace: dict[str, str] = {}
    carriers: set[tuple[int, str]] = set()
    for item in ready:
        facts_item = item.facts
        workspace = str(facts_item.workspace_id)
        writer = str(facts_item.writer_id)
        carrier = (
            facts_item.carrier.pr, facts_item.carrier.branch
            if facts_item.carrier is not None else (0, ""))
        if workspace in workspace_writer:
            raise OwnerDispatchError(
                "duplicate physical workspace in READY projections: "
                f"workspace_id={workspace!r} already allocated; a rotated "
                "lease_id does not create additional writer capacity")
        bound_workspace = writer_workspace.get(writer)
        if bound_workspace is not None and bound_workspace != workspace:
            raise OwnerDispatchError(
                "one stable writer identity bound to multiple physical "
                f"workspaces in one allocation cycle: writer_id={writer!r}")
        if carrier in carriers:
            raise OwnerDispatchError(
                "duplicate carrier in READY projections")
        workspace_writer[workspace] = writer
        writer_workspace[writer] = workspace
        carriers.add(carrier)
        if len(selected) < writer_slots:
            selected.append(item)
    return selected, projections


def dispatch_facts_from_control(
    control: "wc.WorkControlV2",
    *,
    carrier: CarrierFacts | None = None,
    dependencies_satisfied: bool,
    admission_ok: bool = True,
    admission_reason: str = "",
    pending_review: bool = False,
    source_conflict: bool = False,
    writer_available: bool = False,
    writer_id: str = "",
    workspace_id: str = "",
    lease_id: str = "",
) -> DispatchFacts:
    """Deterministically project one Work Control into DispatchFacts (#2776).

    Every derived value comes from the canonical Work Control or from live facts
    the caller has already proven.  Nothing is inferred, defaulted or synthesized:
    a Worker that acquires a READY task uses this single mapper instead of
    hand-building execution facts.
    """
    if not isinstance(control, wc.WorkControlV2):
        raise OwnerDispatchError("dispatch facts require a canonical Work Control")
    return DispatchFacts(
        issue=control.issue,
        work_goal_id=control.work_goal_id,
        package_id=control.package_id,
        state=control.state,
        priority=control.priority,
        queue_order=control.queue_order,
        owner_gate=control.owner_gate,
        dispatch_id=control.dispatch_id,
        round=control.round,
        dependencies_satisfied=bool(dependencies_satisfied),
        admission_ok=bool(admission_ok),
        admission_reason=str(admission_reason or ""),
        pending_review=bool(pending_review),
        source_conflict=bool(source_conflict),
        writer_available=bool(writer_available),
        writer_id=str(writer_id or ""),
        workspace_id=str(workspace_id or ""),
        lease_id=str(lease_id or ""),
        carrier=carrier,
        details={"revision": control.revision, "mode": control.mode,
                 "planned_exit": control.planned_exit,
                 "base_policy": control.base_policy,
                 "route": control.route,
                 "max_rounds": control.max_rounds},
        execution_policy=(control.execution_policy.as_dict()
                          if control.execution_policy is not None else None),
    )


def packet_policy_from_execution_policy(
    policy: "wc.ExecutionPolicy",
    *,
    repository: str,
    accepted_control_plane_commit: str,
    assignment_generation: int,
    truth_head: str = "",
) -> PacketPolicy:
    """Map the Owner-authored task policy onto the canonical PacketPolicy.

    The mapping is total and lossless for the SEMANTIC bounds; the live facts
    (accepted control-plane commit, truth head, assignment generation) are passed
    in because they are fresh-read at acquisition time and are never frozen into
    the task.  Any invalid Owner policy fails closed here, before a packet exists.
    """
    problem = wc.validate_execution_policy(policy)
    if problem:
        raise OwnerDispatchError(f"invalid Owner execution policy: {problem}")
    return PacketPolicy(
        repository=str(repository or ""),
        accepted_control_plane_commit=str(accepted_control_plane_commit or ""),
        temporary_helper_budget=int(policy.temporary_helper_budget),
        allow_commit=bool(policy.allow_commit),
        allow_push=bool(policy.allow_push),
        stop_after_push=bool(policy.stop_after_push),
        edit_mechanism=str(policy.edit_mechanism or ""),
        allowed_maintained_tools=tuple(policy.allowed_maintained_tools),
        allowed_files=tuple(policy.allowed_files),
        assignment_generation=int(assignment_generation),
        carrier_kind=str(policy.carrier_kind),
        truth_ref=str(policy.truth_ref or ""),
        truth_head=str(truth_head or ""),
    )


def _require_packet_policy(policy: PacketPolicy) -> None:
    repository = policy.repository.strip()
    if repository.count("/") != 1 or any(not part for part in repository.split("/")):
        raise OwnerDispatchError("packet repository must be owner/name")
    commit = policy.accepted_control_plane_commit.lower()
    if not _HEX40.fullmatch(commit):
        raise OwnerDispatchError("accepted_control_plane_commit must be 40-hex")
    budget = policy.temporary_helper_budget
    if isinstance(budget, bool) or not isinstance(budget, int) or budget != 0:
        # ADS V4.0: the temporary-helper budget is exactly zero.  A non-zero
        # budget must fail as an invalid packet instead of silently admitting a
        # generated helper into a child execution.
        raise OwnerDispatchError(
            "temporary_helper_budget must be exactly 0 (ADS V4.0 helper budget)")
    if (isinstance(policy.assignment_generation, bool)
            or not isinstance(policy.assignment_generation, int)
            or policy.assignment_generation <= 0):
        raise OwnerDispatchError("assignment_generation must be a positive integer")
    # #2926: a NON_SOURCE_VALIDATION packet can never authorize source/ref
    # mutation, and it must bind an exact truth ref/head.  These are Owner-policy
    # facts, so an invalid policy must fail before any packet is published.
    if policy.carrier_kind not in CARRIER_KINDS:
        raise OwnerDispatchError(
            f"packet carrier_kind {policy.carrier_kind!r} is not canonical")
    if policy.carrier_kind == CARRIER_KIND_NON_SOURCE:
        if policy.allow_commit or policy.allow_push:
            raise OwnerDispatchError(
                "non-source policy must forbid commit and push")
        if policy.truth_ref.strip() not in NON_SOURCE_TRUTH_REFS:
            raise OwnerDispatchError(
                "non-source policy requires a maintained truth_ref")
        if not _HEX40.fullmatch(str(policy.truth_head or "").strip().lower()):
            raise OwnerDispatchError(
                "non-source policy truth_head must be a 40-hex commit")


def build_packet(selected: DispatchProjection, policy: PacketPolicy) -> dict[str, Any]:
    """Build one bounded Local Execution Packet from a READY Owner projection.

    The packet carries Work Control generation identity (`dispatch_id`, `round`)
    even though the Local Adapter v1 does not require those fields. Owner-side
    publication/readback therefore cannot confuse two generations of the same
    Issue/PR/head while Local execution remains backward-compatible.
    """
    if not selected.ready:
        raise OwnerDispatchError(
            f"cannot build packet from dispatch status {selected.status}")
    _require_packet_policy(policy)
    facts = selected.facts
    _validate_generation(facts)
    carrier = facts.carrier
    if carrier is None:  # defensive; classify() already proves this
        raise OwnerDispatchError("READY dispatch has no carrier")
    carrier.validate()

    dispatch_id = facts.dispatch_id.lower()
    _validate_assignment(facts)
    lease_id = facts.lease_id.lower()
    packet_id = (
        f"{facts.issue}-{facts.work_goal_id}-r{facts.round}-"
        f"{dispatch_id[:12]}-{lease_id[:12]}"
    )
    non_source = carrier.carrier_kind == CARRIER_KIND_NON_SOURCE
    if non_source != (policy.carrier_kind == CARRIER_KIND_NON_SOURCE):
        raise OwnerDispatchError(
            "carrier kind and packet policy carrier_kind must agree")
    packet: dict[str, Any] = {
        "schema": PACKET_SCHEMA,
        "packet_id": packet_id,
        "issue": facts.issue,
        "repository": policy.repository,
        "work_goal_id": facts.work_goal_id,
        "package_id": facts.package_id,
        "dispatch_id": dispatch_id,
        "round": facts.round,
        "writer_id": facts.writer_id,
        "workspace_id": facts.workspace_id,
        "lease_id": lease_id,
        "accepted_control_plane_commit": policy.accepted_control_plane_commit.lower(),
        "temporary_helper_budget": policy.temporary_helper_budget,
        "forbidden_generated_helpers": bool(policy.forbidden_generated_helpers),
        "allow_commit": bool(policy.allow_commit),
        "allow_push": bool(policy.allow_push),
        "stop_after_push": bool(policy.stop_after_push),
        "assignment_generation": int(policy.assignment_generation),
    }
    if non_source:
        # #2926 §8.2: the canonical carrier is exactly this OPEN Issue body.  The
        # packet binds the exact truth ref/head and carries ZERO source mutation
        # authority (no pr/branch/expected_remote_head facts at all).
        packet.update({
            "carrier_kind": CARRIER_KIND_NON_SOURCE,
            "truth_ref": policy.truth_ref.strip(),
            "truth_head": policy.truth_head.strip().lower(),
            "stop_after_push": False,
        })
    else:
        # #2776 round-2: a branch-first SOURCE carrier has no PR yet (and no no-op
        # commit is allowed to fake one), so the packet binds only the branch the
        # first authorized push creates and declares the form EXPLICITLY.
        if carrier.pr:
            packet["pr"] = carrier.pr
        if carrier.branch_first:
            packet["branch_first"] = True
        packet["branch"] = carrier.branch
        packet["expected_remote_head"] = carrier.head_sha.lower()
    if policy.edit_mechanism:
        packet["edit_mechanism"] = policy.edit_mechanism
    if policy.allowed_maintained_tools:
        packet["allowed_maintained_tools"] = list(policy.allowed_maintained_tools)
    if policy.allowed_files:
        packet["allowed_files"] = list(policy.allowed_files)
    return packet


def render_packet(packet: Mapping[str, Any]) -> str:
    """Render the sole executable packet block for a carrier PR body."""
    if packet.get("schema") != PACKET_SCHEMA:
        raise OwnerDispatchError("packet schema is missing or unsupported")
    return (
        f"{PACKET_MARKER}\n"
        "```json\n"
        + json.dumps(dict(packet), ensure_ascii=False, indent=2, sort_keys=True)
        + "\n```"
    )


def replace_current_packet(pr_body: str, packet: Mapping[str, Any]) -> str:
    """Prepare a PR body with exactly one CURRENT packet block.

    The caller must publish this prepared body through the ONE writable GitHub
    Store using CAS + exact readback. Comments are never considered here.
    """
    body = str(pr_body or "")
    marker_count = body.count(PACKET_MARKER)
    if marker_count > 1:
        raise OwnerDispatchError(
            f"carrier PR body has {marker_count} packet markers; refuse ambiguity")
    rendered = render_packet(packet)
    if marker_count == 0:
        sep = "" if not body or body.endswith("\n") else "\n"
        return f"{body}{sep}\n## Canonical CURRENT Local Execution Packet\n{rendered}\n"
    matches = list(_PACKET_BLOCK.finditer(body))
    if len(matches) != 1:
        raise OwnerDispatchError(
            "carrier PR body marker does not bind exactly one fenced packet block")
    return body[:matches[0].start()] + rendered + body[matches[0].end():]


# ---------------------------------------------------------------------------
# #2776 CP-A: canonical Assignment carrier forms + CAS publish readback proof
# ---------------------------------------------------------------------------
def is_branch_first_packet(packet: Mapping[str, Any]) -> bool:
    """True for the branch-first SOURCE Assignment form (#2776 CP-A).

    Such an assignment binds an EXISTING remote ``feature/*`` ref that has no PR
    yet, so its canonical CURRENT Assignment body is the Task Issue.
    """
    return (packet_carrier_kind(dict(packet)) == CARRIER_KIND_SOURCE
            and packet.get("branch_first") is True)


def assignment_carrier_issue(packet: Mapping[str, Any]) -> int:
    """The ONE canonical body that carries this Assignment (#2776 CP-A).

    PR-backed SOURCE -> the carrier PR body; branch-first SOURCE and
    NON_SOURCE_VALIDATION -> the Task Issue body.
    """
    kind = packet_carrier_kind(dict(packet))
    if kind == CARRIER_KIND_SOURCE and packet.get("pr"):
        return int(packet["pr"])
    issue = packet.get("issue")
    if isinstance(issue, bool) or not isinstance(issue, int) or issue <= 0:
        raise OwnerDispatchError(
            "assignment carries no canonical Task Issue for its body")
    return int(issue)


def validate_branch_first_assignment(packet: Mapping[str, Any],
                                     carrier: int) -> None:
    """Exact validation of a branch-first SOURCE Assignment binding."""
    if not is_branch_first_packet(packet):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "carrier publishes neither a PR-backed nor a branch-first SOURCE "
            "assignment")
    if packet.get("pr"):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "branch-first assignment must not declare a carrier PR")
    branch = str(packet.get("branch") or "")
    if not _FEATURE_REF.fullmatch(branch):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            f"branch-first assignment branch {branch!r} is not a feature ref")
    if int(packet.get("issue") or 0) != int(carrier):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "branch-first assignment body is not its own Task Issue body")
    if not _HEX40.fullmatch(str(packet.get("expected_remote_head") or "").lower()):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "branch-first assignment carries no exact remote feature head")


def validate_published_assignment(
    body: str, *, packet: Mapping[str, Any],
) -> dict[str, Any]:
    """Exact readback proof that a CAS publish landed the CURRENT Assignment.

    The readback must re-prove the identity of the acquisition that published it
    (packet_id + assignment_generation + lease_id + writer/workspace), so a lost
    or raced write can never be mistaken for a successful publication.
    """
    live = packet_from_body(body)
    if live is None:
        raise OwnerDispatchError(
            "assignment readback carries no CURRENT canonical packet")
    expected = {
        "packet_id": str(packet.get("packet_id") or ""),
        "writer_id": str(packet.get("writer_id") or ""),
        "workspace_id": str(packet.get("workspace_id") or ""),
        "lease_id": str(packet.get("lease_id") or ""),
    }
    for name, value in expected.items():
        if str(live.get(name) or "") != value:
            raise OwnerDispatchError(
                f"assignment readback {name} does not match the published "
                "acquisition identity")
    generation = packet.get("assignment_generation")
    live_generation = live.get("assignment_generation")
    if isinstance(live_generation, bool) or live_generation != generation:
        raise OwnerDispatchError(
            "assignment readback generation does not match the acquisition")
    return live


def retire_current_packet(body: str, *, packet_id: str, assignment_generation: int,
                          lease_id: str) -> str:
    """Exact packet-retirement body transformation (#2776 gen-5 item 5).

    Removes ONLY the packet that is exactly the given acquisition identity.  A
    body whose CURRENT packet is missing, drifted, or belongs to a newer/foreign
    generation fails closed and NOTHING is removed, so a late worker can never
    retire someone else's assignment.  The caller publishes the returned body
    through the ONE Store CAS (``patch_issue_body(expected_basis=...)``).
    """
    text = str(body or "")
    current = packet_from_body(text)
    if current is None:
        raise OwnerDispatchError(
            "carrier body carries no CURRENT canonical packet to retire")
    if str(current.get("packet_id") or "") != str(packet_id or ""):
        raise OwnerDispatchError(
            "CURRENT packet_id does not match the retiring assignment")
    live_generation = current.get("assignment_generation")
    if isinstance(live_generation, bool) or live_generation != int(assignment_generation):
        raise OwnerDispatchError(
            "CURRENT assignment_generation is newer/foreign; retirement refused")
    if str(current.get("lease_id") or "") != str(lease_id or ""):
        raise OwnerDispatchError(
            "CURRENT lease_id does not match the retiring assignment")
    matches = list(_PACKET_BLOCK.finditer(text))
    if len(matches) != 1:
        raise OwnerDispatchError(
            "carrier body marker does not bind exactly one fenced packet block")
    start, end = matches[0].span()
    heading = "## Canonical CURRENT Local Execution Packet"
    head_index = text.rfind(heading, 0, start)
    if head_index != -1 and not text[head_index + len(heading):start].strip():
        start = head_index
    return (text[:start].rstrip() + "\n\n" + text[end:].lstrip("\n")).rstrip() + "\n"


def packet_marker_count(text: str) -> int:
    return str(text or "").count(PACKET_MARKER)


# ---------------------------------------------------------------------------
# Executor-specific assignment fresh-read (#2770 V4-R2 packet-003)
#
# This is the Owner-Dispatcher read half of the dispatch-freshness contract:
# the executor fresh-reads the canonical CURRENT assignment bound to its own
# exact writer+workspace instead of trusting session/task cache.  It is a
# targeted read of carrier PR bodies, never a Global Ready Queue scan, and it
# grants no task-selection authority.
# ---------------------------------------------------------------------------
ASSIGNMENT_READBACK_UNAVAILABLE = "ASSIGNMENT_READBACK_UNAVAILABLE"
ASSIGNMENT_NOT_FOUND = "NO_LOCAL_EXECUTION_PACKET"
ASSIGNMENT_AMBIGUOUS = "ASSIGNMENT_AMBIGUOUS"
ASSIGNMENT_MISMATCH = "ASSIGNMENT_MISMATCH"
ASSIGNMENT_GENERATION_STALE = "ASSIGNMENT_GENERATION_STALE"
#: #2926: a NON_SOURCE_VALIDATION carrier that tries to claim source/ref
#: mutation authority, or whose truth binding is missing/inconsistent, is
#: invalid - never a silently downgraded SOURCE assignment.
ASSIGNMENT_NON_SOURCE_INVALID = "ASSIGNMENT_NON_SOURCE_INVALID"


class AssignmentReadbackError(RuntimeError):
    """Fail-closed executor-assignment readback error with a stable code."""

    def __init__(self, code: str, detail: str) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class ExecutorAssignment:
    """The ONE canonical CURRENT assignment bound to this executor/workspace."""

    packet: dict[str, Any]
    carrier: int
    source: str
    assignment_generation: int
    #: #2926 carrier kind of the resolved assignment (SOURCE when absent).
    carrier_kind: str = CARRIER_KIND_SOURCE


def packet_carrier_kind(packet: Mapping[str, Any]) -> str:
    """The packet's canonical carrier kind; absent means SOURCE (#2926).

    A packet that predates #2926 carries no ``carrier_kind`` and therefore keeps
    behaving as a SOURCE (OPEN-PR-body) assignment, so the source path stays
    regression-free.  An unknown kind fails closed instead of being coerced.
    """
    raw = packet.get("carrier_kind")
    if raw is None or not str(raw).strip():
        return CARRIER_KIND_SOURCE
    kind = str(raw).strip().upper()
    if kind not in CARRIER_KINDS:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            f"packet carrier_kind {raw!r} is not a canonical carrier kind")
    return kind


def _validate_non_source_assignment(packet: Mapping[str, Any], carrier: int) -> None:
    """Prove a NON_SOURCE_VALIDATION packet carries zero source mutation authority.

    #2926 §8.2: the canonical carrier is exactly one OPEN Issue body; the packet
    is bound to the exact Work Goal plus an exact truth ref/head, and it can
    never authorize commit/push/branch/ref mutation.
    """
    if packet.get("issue") != carrier:
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment carrier Issue does not match the body it was "
            "read from")
    if packet.get("pr") not in (None, 0):
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment must not bind a pull request carrier")
    if str(packet.get("branch") or "").strip():
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment must not bind a source branch")
    if packet.get("allow_commit") is not False:
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment must declare allow_commit=false")
    if packet.get("allow_push") is not False:
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment must declare allow_push=false")
    truth_ref = str(packet.get("truth_ref") or "").strip()
    if truth_ref not in NON_SOURCE_TRUTH_REFS:
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            f"non-source assignment truth_ref {truth_ref!r} is not a maintained "
            "truth branch")
    truth_head = str(packet.get("truth_head") or "").strip().lower()
    if not _HEX40.fullmatch(truth_head):
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment truth_head must be an exact 40-hex commit")
    if not str(packet.get("work_goal_id") or "").strip():
        raise AssignmentReadbackError(
            ASSIGNMENT_NON_SOURCE_INVALID,
            "non-source assignment must bind an exact Work Goal")


def packet_from_body(body: str | None) -> dict[str, Any] | None:
    """Return the canonical CURRENT packet carried by one carrier body, if any."""
    text = str(body or "")
    markers = packet_marker_count(text)
    if markers == 0:
        return None
    if markers > 1:
        raise AssignmentReadbackError(
            ASSIGNMENT_AMBIGUOUS,
            "carrier body declares more than one CURRENT packet marker")
    matches = list(_PACKET_BLOCK.finditer(text))
    if len(matches) != 1:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "carrier packet marker does not bind exactly one fenced packet block")
    raw = matches[0].group(0)
    start, end = raw.find("{"), raw.rfind("}")
    try:
        data = json.loads(raw[start:end + 1])
    except (TypeError, ValueError) as exc:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            f"carrier packet block is not readable JSON: {exc}") from exc
    if not isinstance(data, dict) or data.get("schema") != PACKET_SCHEMA:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH, "carrier packet block is not a canonical packet")
    if not str(data.get("packet_id") or "").strip():
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH, "carrier packet carries no packet_id")
    return data


#: F12 ``owner_cloud_source_write_guard``: stable code for a source/ref write
#: refused because the carrier is held by another active mutation-capable writer.
CARRIER_SOURCE_WRITE_EXCLUDED = _store.CARRIER_SOURCE_WRITE_EXCLUDED


@dataclass(frozen=True)
class CarrierLeaseFacts:
    """The carrier's active source-write lease (F12)."""

    carrier: str
    lease_id: str
    packet_id: str = ""
    writer_id: str = ""
    workspace_id: str = ""


def carrier_active_lease(pr_body: str | None, *,
                         carrier: str = "") -> CarrierLeaseFacts | None:
    """Expose the carrier's active source-write lease (F12).

    A carrier is *active* exactly while its body publishes one CURRENT
    executable packet; that packet's Owner-rotated lease is then the only
    authority permitted to mutate this carrier's source/refs.  A carrier with no
    CURRENT packet has no active lease.
    """
    packet = packet_from_body(pr_body)
    if packet is None:
        return None
    lease = str(packet.get("lease_id") or "").strip()
    if not lease:
        return None
    return CarrierLeaseFacts(
        carrier=str(carrier or "").strip() or f"pr:{packet.get('pr')}",
        lease_id=lease,
        packet_id=str(packet.get("packet_id") or ""),
        writer_id=str(packet.get("writer_id") or ""),
        workspace_id=str(packet.get("workspace_id") or ""))


def assert_sole_mutation_writer(
    pr_body: str | None, *,
    writer_id: str,
    workspace_id: str,
    lease_id: str,
    carrier: str = "",
) -> CarrierLeaseFacts | None:
    """Refuse a second mutation-capable writer on an active carrier (F12).

    Returns the active lease facts when this writer *is* the active one, or
    ``None`` when the carrier has no active lease.  Any other would-be writer
    (Owner/cloud source write, or a second Local invocation) raises
    ``CARRIER_SOURCE_WRITE_EXCLUDED`` so the carrier cannot be mutated by two
    live writers at once.
    """
    active = carrier_active_lease(pr_body, carrier=carrier)
    if active is None:
        return None
    mine = (str(writer_id or "").strip(), str(workspace_id or "").strip(),
            str(lease_id or "").strip())
    theirs = (active.writer_id, active.workspace_id, active.lease_id)
    if mine != theirs:
        raise OwnerDispatchError(
            f"{CARRIER_SOURCE_WRITE_EXCLUDED}: carrier {active.carrier} is held "
            f"by the active source-write lease {active.lease_id[:12]}… "
            f"(writer={active.writer_id or 'unknown'}, "
            f"workspace={active.workspace_id or 'unknown'}); writer "
            f"{mine[0] or 'unknown'}/{mine[1] or 'unknown'} must not mutate the "
            "same carrier's source or refs")
    return active


def carrier_lease_reader(
    *, gh_json: Callable[[list[str], str], Any], repository: str, pr: int,
) -> Callable[[], Any]:
    """Build the Store's ``carrier_lease_reader`` for one carrier PR (F12).

    The reader fresh-reads the carrier body through the same bounded OPEN-carrier
    walk used for assignment readback and returns the active lease facts, so a
    Store constructed with it refuses any writer that is not the active one —
    before its first transport call.
    """
    target = int(pr)

    def _read() -> Any:
        for row in _read_open_carrier_rows(gh_json, repository):
            try:
                number = int(row.get("number") or 0)
            except (TypeError, ValueError):
                continue
            if number != target:
                continue
            facts = carrier_active_lease(row.get("body"), carrier=f"pr:{target}")
            if facts is None:
                return None
            return _store.ActiveCarrierLease(
                lease_id=facts.lease_id, writer_id=facts.writer_id,
                workspace_id=facts.workspace_id, carrier=facts.carrier)
        return None

    return _read


def resolve_executor_assignment(
    *,
    gh_json: Callable[[list[str], str], Any],
    repository: str,
    writer_id: str,
    workspace_id: str,
    lease_id: str | None = None,
    generation: int | None = None,
    limit: int = 100,
) -> ExecutorAssignment:
    """Fresh-read OPEN carriers and resolve this executor's ONE assignment.

    #2926: both canonical carrier kinds are enumerated through the same bounded
    Store primitive - SOURCE assignments from OPEN PR bodies and
    NON_SOURCE_VALIDATION assignments from OPEN canonical Issue bodies - and the
    combined cardinality must be exactly one; a PR+Issue duplicate binding is
    ``ASSIGNMENT_AMBIGUOUS`` rather than a silently preferred carrier.

    The OPEN-carrier enumeration must be *exhaustive*: it goes through the ONE
    GitHub Store bounded pagination primitive (``GithubStore.paginate``), so a
    fixed-size silent truncation can no longer be mistaken for "no assignment".
    A repeated cursor, an item/page cap breach or any unreadable page fails closed
    as ``ASSIGNMENT_READBACK_UNAVAILABLE`` (never ``NO_LOCAL_EXECUTION_PACKET``),
    while an exhaustively-read inventory with no match stays
    ``NO_LOCAL_EXECUTION_PACKET``.  Zero, multiple, mismatched or stale-generation
    assignments keep their own stable codes before any Git/fence/child access.
    """
    repository = str(repository or "").strip()
    writer_id = str(writer_id or "").strip()
    workspace_id = str(workspace_id or "").strip()
    if repository.count("/") != 1 or not writer_id or not workspace_id:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "fresh assignment readback needs repository=owner/name plus "
            "writer_id and workspace_id")
    def _enumerate(endpoint: str) -> list[Any]:
        try:
            pages = _store.paginate(
                gh_json,
                ["api", endpoint],
                "fresh executor assignment readback",
                per_page=int(limit),
                page_flag=_store.FLAG_QUERY,
            )
        except _store.GitHubStoreError as exc:
            raise AssignmentReadbackError(
                ASSIGNMENT_READBACK_UNAVAILABLE,
                f"canonical assignment readback is not exhaustive: {exc}") from exc
        except Exception as exc:  # noqa: BLE001 - fail closed on any transport failure
            raise AssignmentReadbackError(
                ASSIGNMENT_READBACK_UNAVAILABLE,
                f"canonical assignment readback unavailable: {exc}") from exc
        rows: list[Any] = [row for page in pages for row in page]
        if not isinstance(rows, list):
            raise AssignmentReadbackError(
                ASSIGNMENT_READBACK_UNAVAILABLE,
                "canonical assignment readback returned no carrier list")
        return rows

    def _collect(rows: list[Any], *, kind: str) -> list[tuple[int, dict[str, Any], str]]:
        found: list[tuple[int, dict[str, Any], str]] = []
        for row in rows:
            if not isinstance(row, Mapping):
                continue
            body = row.get("body")
            packet = packet_from_body(body if isinstance(body, str) else "")
            if packet is None:
                continue
            if (packet.get("writer_id") == writer_id
                    and packet.get("workspace_id") == workspace_id):
                try:
                    carrier = int(row.get("number"))
                except (TypeError, ValueError):
                    raise AssignmentReadbackError(
                        ASSIGNMENT_MISMATCH,
                        "carrier PR number is not an integer") from None
                live_kind = packet_carrier_kind(packet)
                if live_kind != kind:
                    if live_kind == CARRIER_KIND_NON_SOURCE:
                        # A NON_SOURCE_VALIDATION packet can never ride in a PR
                        # body: its canonical carrier is an OPEN Issue body.
                        raise AssignmentReadbackError(
                            ASSIGNMENT_MISMATCH,
                            f"carrier {carrier} publishes a non-source packet "
                            f"in a {kind} carrier")
                    # #2776 CP-A: a BRANCH-FIRST SOURCE assignment (an existing
                    # feature ref with no PR) is canonically carried by the Task
                    # Issue body, so the Issue endpoint owns both Issue-backed
                    # forms.  A PR-backed SOURCE packet read here stays owned by
                    # the PR path.
                    if packet.get("branch_first") is True:
                        found.append((carrier, packet, CARRIER_KIND_SOURCE))
                    continue
                found.append((carrier, packet, kind))
        return found

    matches = _collect(_enumerate(f"repos/{repository}/pulls?state=open"),
                       kind=CARRIER_KIND_SOURCE)
    # #2926: the canonical Issue endpoint is the NON_SOURCE_VALIDATION carrier
    # source. It also returns pull requests; those are the SOURCE carriers
    # already enumerated above, so PR rows are skipped here (a PR body still
    # resolves only through the SOURCE path).
    issue_rows = [
        row for row in _enumerate(f"repos/{repository}/issues?state=open")
        if not (isinstance(row, Mapping) and row.get("pull_request"))
    ]
    matches.extend(_collect(issue_rows, kind=CARRIER_KIND_NON_SOURCE))
    if not matches:
        raise AssignmentReadbackError(
            ASSIGNMENT_NOT_FOUND,
            "no CURRENT assignment binds this executor/workspace")
    if len(matches) > 1:
        raise AssignmentReadbackError(
            ASSIGNMENT_AMBIGUOUS,
            f"{len(matches)} CURRENT assignments bind this executor/workspace")
    carrier, packet, carrier_kind = matches[0]
    if packet.get("repository") != repository:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "assignment repository does not match this executor's repository")
    if carrier_kind == CARRIER_KIND_SOURCE:
        if packet.get("pr"):
            if packet.get("pr") != carrier:
                raise AssignmentReadbackError(
                    ASSIGNMENT_MISMATCH,
                    "assignment carrier PR does not match the body it was read "
                    "from")
        else:
            # #2776 CP-A branch-first SOURCE: no PR exists, the canonical body is
            # the Task Issue itself, and the exact existing feature ref is bound.
            validate_branch_first_assignment(packet, carrier)
    else:
        _validate_non_source_assignment(packet, carrier)
    if lease_id is not None and packet.get("lease_id") != lease_id:
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "assignment lease_id does not match this executor's lease")
    live_generation = packet.get("assignment_generation")
    if isinstance(live_generation, bool) or not isinstance(live_generation, int):
        raise AssignmentReadbackError(
            ASSIGNMENT_MISMATCH,
            "assignment carries no integer assignment_generation")
    if generation is not None and live_generation != generation:
        raise AssignmentReadbackError(
            ASSIGNMENT_GENERATION_STALE,
            f"local assignment generation {generation} is stale against "
            f"canonical generation {live_generation}")
    carrier_prefix = ("pr" if carrier_kind == CARRIER_KIND_SOURCE else "issue")
    return ExecutorAssignment(
        packet=dict(packet), carrier=carrier,
        source=(f"{carrier_prefix}:{carrier}"
                f"#assignment-generation-{live_generation}"),
        assignment_generation=live_generation,
        carrier_kind=carrier_kind)


__all__ = [
    "CarrierFacts", "DispatchFacts", "DispatchProjection", "PacketPolicy",
    "OwnerDispatchError", "READY_DISPATCH", "WAITING_DEPENDENCY",
    "WAITING_REVIEW", "WAITING_WRITER", "WAITING_CARRIER",
    "WAITING_CONFLICT", "NOT_ADMISSIBLE", "classify", "select_one",
    "build_packet", "render_packet", "replace_current_packet",
    "retire_current_packet", "is_branch_first_packet",
    "assignment_carrier_issue", "validate_branch_first_assignment",
    "validate_published_assignment",
    "packet_marker_count", "ExecutorAssignment", "AssignmentReadbackError",
    "packet_from_body", "resolve_executor_assignment",
    "ASSIGNMENT_READBACK_UNAVAILABLE", "ASSIGNMENT_NOT_FOUND",
    "ASSIGNMENT_AMBIGUOUS", "ASSIGNMENT_MISMATCH",
    "ASSIGNMENT_GENERATION_STALE", "ASSIGNMENT_NON_SOURCE_INVALID",
    "CARRIER_KIND_SOURCE", "CARRIER_KIND_NON_SOURCE", "CARRIER_KINDS",
    "NON_SOURCE_TRUTH_REFS", "packet_carrier_kind",
]
