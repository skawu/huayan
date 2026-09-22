#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Worker-side READY task pool read + atomic assignment acquisition (#2776).

This module is the ONE maintained Worker acquisition primitive.  It is a
*deterministic, read-mostly* consumer of canonical facts:

- it reads the Owner-admitted READY task pool from canonical Work Control facts
  (OPEN Issues) through the ONE GitHub Store pagination surface;
- it orders eligible tasks by the frozen rule
  ``compatibility -> dependency -> priority -> queue_order -> task id``;
- it acquires one task atomically with Claim v2 append/readback/arbitration, so
  two racing Workers produce exactly one winner and the loser performs no source
  mutation and simply rescans;
- it materializes the canonical Assignment from the Owner-authored execution
  policy plus MECHANICALLY fresh-read live facts (accepted control-plane commit,
  live carrier head, claim identity).

It owns no second queue/Store/FSM/Result channel/scheduler/daemon: no GitHub
write except the canonical Claim v2 append, no task semantics, no lifecycle
transition and no Owner authority.  A Worker may never promote a non-READY task,
widen the Owner's scope, or synthesize an execution bound.
"""
from __future__ import annotations

import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable, Iterable, Mapping, Sequence

ROOT = Path(__file__).resolve().parent
if str(ROOT.parent) not in sys.path:
    sys.path.insert(0, str(ROOT.parent))

import owner_dispatcher as od  # noqa: E402
from agent_governance import github_store as _store  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# --- stable machine codes (append-only evidence surface) ---------------------
POOL_OK = "POOL-OK"
POOL_COMPLETE = "POOL-COMPLETE"
POOL_UNREADABLE = "POOL-UNREADABLE"
POOL_NO_POLICY = "POOL-NO-EXECUTION-POLICY"
POOL_CLAIM_LOST = "POOL-CLAIM-LOST"
POOL_MATERIALIZATION_FAILED = "POOL-MATERIALIZATION-FAILED"
POOL_CARRIER_UNRESOLVED = "POOL-CARRIER-UNRESOLVED"


class WorkerPoolError(RuntimeError):
    """Fail-closed Worker pool/acquisition error carrying a stable code."""

    def __init__(self, code: str, detail: str = "") -> None:
        super().__init__(detail or code)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class PoolTask:
    """One canonical READY task candidate (facts only; no selection authority)."""

    issue: int
    work_goal_id: str
    package_id: str
    priority: str
    queue_order: int
    executor_profile: str
    dispatch_id: str
    round: int
    revision: int
    owner_gate: str
    dependencies_readable: bool
    dependencies_met: bool
    carrier: od.CarrierFacts | None
    control: wc.WorkControlV2


@dataclass(frozen=True)
class PoolRead:
    """The deterministic pool projection for one Worker identity."""

    code: str
    detail: str
    eligible: tuple[PoolTask, ...]
    excluded: tuple[tuple[int, str], ...]

    @property
    def readable(self) -> bool:
        return self.code == POOL_OK

    @property
    def empty(self) -> bool:
        return self.code == POOL_OK and not self.eligible


# --------------------------------------------------------------------------- #
# deterministic eligibility + ordering
# --------------------------------------------------------------------------- #
def pool_eligible(task: PoolTask, *, executor_profile: str) -> tuple[bool, str]:
    """Whether this task may be mechanically acquired by this Worker.

    The Owner decides readiness; the Worker only verifies the frozen facts and
    never promotes a state.  Every rejection carries a stable reason fragment.
    """
    if task.control.state != wc.STATE_READY:
        return False, f"state={task.control.state}"
    if task.owner_gate not in wc.EXECUTABLE_GATES:
        return False, f"owner_gate={task.owner_gate}"
    if str(task.executor_profile) != str(executor_profile):
        return False, f"executor_profile={task.executor_profile}"
    if task.control.execution_policy is None:
        return False, "no-execution-policy"
    if not task.dependencies_readable:
        return False, "dependencies-unreadable"
    if not task.dependencies_met:
        return False, "dependencies-unmet"
    return True, ""


def pool_order_key(task: PoolTask, *, executor_profile: str) -> tuple:
    """Frozen deterministic order: compatibility -> dependency -> then canonical.

    The tail is delegated to the Owner Dispatcher's single canonical
    ``dispatch_order`` (priority -> queue_order -> issue -> work_goal_id) so this
    module never owns a second ordering definition.
    """
    compatibility = 0 if str(task.executor_profile) == str(executor_profile) else 1
    dependency = 0 if task.dependencies_met else 1
    facts = od.dispatch_facts_from_control(
        task.control, carrier=task.carrier,
        dependencies_satisfied=task.dependencies_met)
    tail = od.dispatch_order(od.classify(facts))
    return (compatibility, dependency, *tail)


def order_eligible(tasks: Iterable[PoolTask], *, executor_profile: str) -> list[PoolTask]:
    """Total deterministic order over already-eligible tasks."""
    return sorted(tasks, key=lambda task: pool_order_key(
        task, executor_profile=executor_profile))


# --------------------------------------------------------------------------- #
# canonical reads (ONE Store transport; no second paginator)
# --------------------------------------------------------------------------- #
def default_gh_json(repository: str) -> Callable[[list[str], str], Any]:
    """Canonical read transport (``gh_json``) for one repository."""
    store = _store.GitHubStore(repository)

    def read(command: list[str], context: str) -> Any:
        return store.json(["gh", *command], context)

    return read


def default_dependency_reader(control: wc.WorkControlV2,
                              gh_json: Callable[[list[str], str], Any]
                              ) -> tuple[bool, bool]:
    """Reuse the canonical dependency resolver (never a second implementation)."""
    import native_v2

    return native_v2.dependency_status(control, gh_json)


def default_carrier_reader(policy: wc.ExecutionPolicy, *, repository: str,
                           gh_json: Callable[[list[str], str], Any]
                           ) -> od.CarrierFacts:
    """Fresh-read the exact canonical carrier named by the Owner policy.

    Volatile facts (live head / truth head) are read here, at acquisition time,
    because they can never be frozen into an Owner-authored task fact.
    """
    number = policy.carrier_number()
    if policy.carrier_kind == wc.CARRIER_SOURCE:
        row = gh_json(["api", f"repos/{repository}/pulls/{number}"],
                      f"pool carrier PR #{number}")
        if not isinstance(row, Mapping) or str(row.get("state")) != "open":
            raise WorkerPoolError(
                POOL_CARRIER_UNRESOLVED,
                f"canonical carrier PR #{number} is not an OPEN PR")
        head = row.get("head") or {}
        branch = str((head or {}).get("ref") or "")
        head_sha = str((head or {}).get("sha") or "").lower()
        if not branch or len(head_sha) != 40:
            raise WorkerPoolError(POOL_CARRIER_UNRESOLVED,
                                  f"carrier PR #{number} head is unreadable")
        return od.CarrierFacts(pr=number, branch=branch, head_sha=head_sha,
                               carrier_kind=wc.CARRIER_SOURCE)
    row = gh_json(["api", f"repos/{repository}/issues/{number}"],
                  f"pool carrier issue #{number}")
    if not isinstance(row, Mapping) or str(row.get("state")) != "open" \
            or row.get("pull_request") is not None:
        raise WorkerPoolError(
            POOL_CARRIER_UNRESOLVED,
            f"canonical carrier issue #{number} is not an OPEN Issue body")
    truth_head = truth_head_reader(policy.truth_ref, repository=repository,
                                   gh_json=gh_json)
    # #2926 §8.2: a NON_SOURCE carrier binds an exact truth ref/head and never a
    # source branch.
    return od.CarrierFacts(
        pr=number, branch="", head_sha=truth_head,
        carrier_kind=wc.CARRIER_NON_SOURCE, truth_ref=policy.truth_ref)


def truth_head_reader(truth_ref: str, *, repository: str,
                      gh_json: Callable[[list[str], str], Any]) -> str:
    """Fresh-read the exact maintained truth head (live fact, never frozen)."""
    row = gh_json(["api", f"repos/{repository}/branches/{truth_ref}"],
                  f"pool truth ref {truth_ref}")
    sha = str((((row or {}).get("commit") or {}).get("sha")) or "").lower()
    if len(sha) != 40:
        raise WorkerPoolError(POOL_CARRIER_UNRESOLVED,
                              f"truth ref {truth_ref!r} head is unreadable")
    return sha


def _pool_declared(control: wc.WorkControlV2 | None) -> bool:
    """A pool candidate is a canonical Work Control that declares a policy."""
    return control is not None and control.execution_policy is not None


def read_task_pool(gh_json: Callable[[list[str], str], Any], repository: str, *,
                   executor_profile: str,
                   dependency_reader: Callable[..., tuple[bool, bool]] | None = None,
                   carrier_reader: Callable[..., od.CarrierFacts] | None = None,
                   limit: int = 100) -> PoolRead:
    """Deterministically read the Owner-admitted READY task pool.

    Exhaustive (ONE Store pagination with monotonic-cursor + hard-cap proof); an
    unreadable inventory fails closed as ``POOL_UNREADABLE`` and is NEVER
    downgraded to an empty pool.  Non-READY states are excluded, never promoted.
    """
    dependency_reader = dependency_reader or default_dependency_reader
    carrier_reader = carrier_reader or default_carrier_reader
    try:
        pages = _store.paginate(
            gh_json, ["api", f"repos/{repository}/issues?state=open"],
            "worker task pool read", per_page=int(limit),
            page_flag=_store.FLAG_QUERY)
    except _store.GitHubStoreError as exc:
        raise WorkerPoolError(POOL_UNREADABLE, f"pool read is not exhaustive: {exc}") from exc
    except Exception as exc:  # noqa: BLE001 - fail closed on any transport failure
        raise WorkerPoolError(POOL_UNREADABLE, f"pool read unavailable: {exc}") from exc
    eligible: list[PoolTask] = []
    excluded: list[tuple[int, str]] = []
    for page in pages:
        for row in page or ():
            if not isinstance(row, Mapping):
                continue
            if row.get("pull_request") is not None:
                continue
            try:
                number = int(row.get("number"))
            except (TypeError, ValueError):
                raise WorkerPoolError(POOL_UNREADABLE,
                                      "pool row has no readable Issue number") from None
            control, code, _diagnosis = wc.parse_work_control(
                str(row.get("body") or ""))
            if not _pool_declared(control):
                # No canonical Work Control (or no Owner-authored policy) is not a
                # pool candidate at all: it is simply not part of this pool.
                continue
            deps_readable, deps_met = dependency_reader(control, gh_json)
            task = PoolTask(
                issue=number,
                work_goal_id=control.work_goal_id,
                package_id=control.package_id,
                priority=control.priority,
                queue_order=control.queue_order,
                executor_profile=control.executor_profile,
                dispatch_id=control.dispatch_id,
                round=control.round,
                revision=control.revision,
                owner_gate=control.owner_gate,
                dependencies_readable=bool(deps_readable),
                dependencies_met=bool(deps_met),
                carrier=carrier_reader(control.execution_policy,
                                       repository=repository, gh_json=gh_json),
                control=control,
            )
            ok, reason = pool_eligible(task, executor_profile=executor_profile)
            if ok:
                eligible.append(task)
            else:
                excluded.append((number, reason))
    return PoolRead(code=POOL_OK, detail="pool read", eligible=tuple(
        order_eligible(eligible, executor_profile=executor_profile)),
        excluded=tuple(excluded))


# --------------------------------------------------------------------------- #
# atomic acquisition (Claim v2) + assignment materialization
# --------------------------------------------------------------------------- #
def claim_lease_id(claim: Mapping[str, Any]) -> str:
    """The 32-hex lease token derived from the canonical Claim v2 identity."""
    token = str((claim or {}).get("claim_id") or "").replace("-", "").lower()
    if len(token) != 32 or any(ch not in "0123456789abcdef" for ch in token):
        raise WorkerPoolError(POOL_MATERIALIZATION_FAILED,
                              "canonical claim carries no usable 32-hex identity")
    return token


def acquire_task(task: PoolTask, *, agent_id: str, start_sha: str,
                 repository: str,
                 gh_json: Callable[[list[str], str], Any],
                 claim_publisher: Callable[[int, dict], Mapping[str, Any]] | None = None,
                 lease_hours: int = 48) -> dict:
    """Atomically acquire ONE task through the canonical Claim v2 primitive.

    Exactly one racing Worker wins; a loss is reported as ``POOL_CLAIM_LOST`` with
    zero source mutation so the caller can rescan the remaining pool.
    """
    import native_v2_continuation as nvc

    claim = nvc.build_claim_v2(task.control, agent_id=agent_id,
                               start_sha=start_sha, lease_hours=lease_hours)
    if claim_publisher is None:
        claim_publisher = lambda issue, record: nvc.publish_claim_v2(  # noqa: E731
            issue, record, repo=repository, gh_json=gh_json)
    try:
        published = claim_publisher(task.issue, claim)
    except nvc.ContinuationError as exc:
        raise WorkerPoolError(POOL_CLAIM_LOST, str(exc)) from exc
    winner = dict((published or {}).get("claim") or claim)
    return {
        "ok": True,
        "code": POOL_OK,
        "claim": winner,
        "comment_id": (published or {}).get("comment_id"),
        "lease_id": claim_lease_id(winner),
    }


def materialize_assignment(task: PoolTask, claim: Mapping[str, Any], *,
                           repository: str,
                           writer_id: str,
                           workspace_id: str,
                           accepted_control_plane_commit: str,
                           carrier: od.CarrierFacts | None = None,
                           truth_head: str = "") -> dict:
    """Materialize the canonical Assignment packet for an acquired task.

    Semantic bounds come from the Owner-authored execution policy; the live facts
    (accepted control-plane commit, carrier head, truth head, claim identity and
    executor identity) are supplied mechanically.  The result is the ordinary
    canonical packet, so the existing materialization/guard/fence path applies
    unchanged.
    """
    policy = task.control.execution_policy
    if policy is None:
        raise WorkerPoolError(POOL_NO_POLICY,
                              "task carries no Owner-authored execution policy")
    carrier = carrier or task.carrier
    if carrier is None:
        raise WorkerPoolError(POOL_CARRIER_UNRESOLVED,
                              "task carrier was not resolved")
    lease_id = claim_lease_id(claim)
    facts = od.dispatch_facts_from_control(
        task.control, carrier=carrier, dependencies_satisfied=True,
        admission_ok=True, writer_available=True, writer_id=str(writer_id),
        workspace_id=str(workspace_id), lease_id=lease_id)
    projection = od.classify(facts)
    if not projection.ready:
        raise WorkerPoolError(
            POOL_MATERIALIZATION_FAILED,
            f"acquired task is not dispatchable: {projection.status} "
            f"({projection.reason})")
    packet_policy = od.packet_policy_from_execution_policy(
        policy, repository=repository,
        accepted_control_plane_commit=str(accepted_control_plane_commit),
        # The Owner-authored Work Control revision is the canonical monotonic
        # assignment generation; it is never invented by the Worker.
        assignment_generation=int(task.revision),
        truth_head=str(truth_head or carrier.head_sha))
    return od.build_packet(projection, packet_policy)


def worker_status_line(*, task: str = "NONE", result: str = "NONE",
                       worker: str = "AVAILABLE",
                       next_action: str = "POLL_ASSIGNMENT",
                       human_action: str = "NONE") -> str:
    """The frozen human-facing Worker status line (.agents/rules §5)."""
    return (f"任务 / Task = {task} | 结果 / Result = {result} | "
            f"执行者 / Worker = {worker} | Next = {next_action} | "
            f"Human Action = {human_action}")


__all__ = [
    "POOL_OK", "POOL_COMPLETE", "POOL_UNREADABLE", "POOL_NO_POLICY",
    "POOL_CLAIM_LOST", "POOL_MATERIALIZATION_FAILED", "POOL_CARRIER_UNRESOLVED",
    "WorkerPoolError", "PoolTask", "PoolRead", "pool_eligible", "pool_order_key",
    "order_eligible", "default_gh_json", "default_dependency_reader",
    "default_carrier_reader", "truth_head_reader", "read_task_pool",
    "acquire_task", "materialize_assignment", "claim_lease_id",
    "worker_status_line",
]
