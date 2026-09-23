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

import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable, Iterable, Mapping, Sequence

ROOT = Path(__file__).resolve().parent
if str(ROOT.parent) not in sys.path:
    sys.path.insert(0, str(ROOT.parent))

import owner_dispatcher as od  # noqa: E402
from agent_governance import github_store as _store  # noqa: E402
from agent_governance import observable_process as _obs  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# --- stable machine codes (append-only evidence surface) ---------------------
POOL_OK = "POOL-OK"
POOL_COMPLETE = "POOL-COMPLETE"
POOL_UNREADABLE = "POOL-UNREADABLE"
POOL_NO_POLICY = "POOL-NO-EXECUTION-POLICY"
POOL_CLAIM_LOST = "POOL-CLAIM-LOST"
POOL_MATERIALIZATION_FAILED = "POOL-MATERIALIZATION-FAILED"
POOL_CARRIER_UNRESOLVED = "POOL-CARRIER-UNRESOLVED"
#: #2776 CP-A metadata-write outcomes (all fail closed).
POOL_CLAIM_WRITE_FAILED = "POOL-CLAIM-WRITE-FAILED"
POOL_BRANCH_FIRST_PR_PRESENT = "POOL-BRANCH-FIRST-PR-PRESENT"
POOL_BRANCH_FIRST_REF_MOVED = "POOL-BRANCH-FIRST-REF-MOVED"
POOL_ASSIGNMENT_PUBLISH_FAILED = "POOL-ASSIGNMENT-PUBLISH-FAILED"
POOL_ASSIGNMENT_READBACK_FAILED = "POOL-ASSIGNMENT-READBACK-FAILED"

#: The ONE reason string of the Worker metadata-path WriteCapability.
CLAIM_WRITE_REASON = "huayan-worker-claim-v2-metadata-append"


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
def static_eligible(control: wc.WorkControlV2, *,
                    executor_profile: str) -> tuple[bool, str]:
    """STATIC-only eligibility from the canonical Work Control facts (#2776 R2).

    Non-READY and incompatible tasks are rejected here, BEFORE any dynamic
    dependency/carrier read is spent, so an unrelated broken carrier can never
    poison the pool or turn a readable pool into an unreadable one.
    """
    if control.state != wc.STATE_READY:
        return False, f"state={control.state}"
    if control.owner_gate not in wc.EXECUTABLE_GATES:
        return False, f"owner_gate={control.owner_gate}"
    if str(control.executor_profile) != str(executor_profile):
        return False, f"executor_profile={control.executor_profile}"
    if control.execution_policy is None:
        return False, "no-execution-policy"
    return True, ""


def pool_eligible(task: PoolTask, *, executor_profile: str) -> tuple[bool, str]:
    """Whether this fully-probed task may be mechanically acquired by this Worker.

    The Owner decides readiness; the Worker only verifies the frozen facts and
    never promotes a state.  Every rejection carries a stable reason fragment.
    """
    ok, reason = static_eligible(task.control, executor_profile=executor_profile)
    if not ok:
        return False, reason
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
def store_read_transport(store: Any) -> Callable[[list[str], str], Any]:
    """``gh_json``-shaped read transport derived from ONE Store instance.

    #2776 CP-A correction: pool/carrier/Claim reads keep the historical
    ``["api", ...]`` argv convention (the ``gh`` prefix is added here) while every
    read derives from the SAME injected Store object -- one Store instance and one
    transport policy for the whole production acquisition path.
    """
    def read(command: list[str], context: str) -> Any:
        return store.json(["gh", *command], context)

    return read


def default_gh_json(repository: str) -> Callable[[list[str], str], Any]:
    """Canonical read transport (``gh_json``) for one repository."""
    return store_read_transport(_store.GitHubStore(repository))


def default_dependency_reader(control: wc.WorkControlV2,
                              gh_json: Callable[[list[str], str], Any]
                              ) -> tuple[bool, bool]:
    """Reuse the canonical dependency resolver (never a second implementation)."""
    import native_v2

    return native_v2.dependency_status(control, gh_json)


def default_branch_head_reader(branch: str, *, repo: str | None = None,
                               repository: str = "",
                               gh_json: Callable[[list[str], str], Any] | None = None
                               ) -> str:
    """Exact live head of one remote branch, or ``""`` when it does not exist.

    Deletion must stay distinguishable from a transport failure: this reader uses
    the local checkout's own ``git ls-remote`` (empty output + success == absent)
    instead of guessing from an HTTP error.

    #2776 CP-A correction: the child runs through the maintained
    ``observable_process`` primitive so the probe is live-visible in the current
    console (START/LIVENESS/DONE); the captured output stays bounded secondary
    evidence only.
    """
    if not repo:
        raise WorkerPoolError(POOL_CARRIER_UNRESOLVED,
                              "branch read requires a local checkout")
    result = _obs.run_observable(
        ["git", "-C", str(repo), "ls-remote", "--heads", "origin",
         f"refs/heads/{branch}"],
        step_id=f"worker-task-pool:remote-ref:{branch}",
        timeout=60,
        heartbeat_interval=0.0,
        stream=sys.stdout,
        tail_limit=4096,
        command_summary=f"remote ref probe {branch}")
    if result.rc != 0:
        raise WorkerPoolError(
            POOL_CARRIER_UNRESOLVED,
            f"remote branch {branch!r} is unreadable: "
            f"{(result.stderr or result.stdout or '').strip()[:200]}")
    tokens = (result.stdout or "").split()
    return tokens[0].lower() if tokens else ""


def default_carrier_reader(policy: wc.ExecutionPolicy, *, repository: str,
                           gh_json: Callable[[list[str], str], Any],
                           base_commit: str = "", repo: str | None = None
                           ) -> od.CarrierFacts:
    """Fresh-read the exact canonical carrier named by the Owner policy.

    Volatile facts (live head / truth head) are read here, at acquisition time,
    because they can never be frozen into an Owner-authored task fact.  A
    branch-first SOURCE carrier resolves to its live head when the branch already
    exists and otherwise to the exact base the first authorized push starts from.
    """
    if policy.is_branch_first():
        branch = policy.carrier_branch()
        live = default_branch_head_reader(branch, repo=repo,
                                         repository=repository, gh_json=gh_json)
        if not live:
            # #2776 gen-5 item 2: branch-first means an EXISTING remote feature ref
            # that simply has no PR yet.  An absent branch is excluded/fail-closed;
            # there is deliberately NO fallback to a base commit, because that
            # would put the first feature commit on main.
            raise WorkerPoolError(
                POOL_CARRIER_UNRESOLVED,
                f"branch-first carrier {branch!r} does not exist on the remote")
        return od.CarrierFacts(pr=0, branch=branch, head_sha=live,
                               carrier_kind=wc.CARRIER_SOURCE, branch_first=True)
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
                   repo: str | None = None,
                   base_commit: str = "",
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
    excluded: list[tuple[int, str]] = []
    candidates: list[tuple[int, wc.WorkControlV2]] = []
    # PHASE 1 -- static Work Control facts only.  Non-READY / incompatible tasks
    # are rejected here, so no dynamic read (dependency, carrier) is ever spent on
    # them and an unrelated broken carrier cannot poison the pool.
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
            control, _code, _diagnosis = wc.parse_work_control(
                str(row.get("body") or ""))
            if not _pool_declared(control):
                # No canonical Work Control (or no Owner-authored policy) is not a
                # pool candidate at all: it is simply not part of this pool.
                continue
            ok, reason = static_eligible(control, executor_profile=executor_profile)
            if not ok:
                excluded.append((number, reason))
                continue
            candidates.append((number, control))
    # PHASE 2 -- dynamic facts for the static survivors only, isolated per task.
    eligible: list[PoolTask] = []
    for number, control in candidates:
        deps_readable, deps_met = dependency_reader(control, gh_json)
        if not deps_readable:
            excluded.append((number, "dependencies-unreadable"))
            continue
        if not deps_met:
            excluded.append((number, "dependencies-unmet"))
            continue
        try:
            carrier = carrier_reader(control.execution_policy,
                                     repository=repository, gh_json=gh_json,
                                     base_commit=str(base_commit or ""),
                                     repo=repo)
        except WorkerPoolError as exc:
            excluded.append((number, f"carrier:{exc.code}"))
            continue
        except Exception:  # noqa: BLE001 - one bad carrier never poisons the pool
            excluded.append((number, "carrier:unreadable"))
            continue
        eligible.append(PoolTask(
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
            dependencies_readable=True,
            dependencies_met=True,
            carrier=carrier,
            control=control,
        ))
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


def default_claim_reader(issue: int,
                         gh_json: Callable[[list[str], str], Any]) -> list[dict]:
    """Canonical Claim v2 readback for one Issue (the ONE extraction surface)."""
    import native_v2_result as nvr
    import self_discovery_core as sdc

    readable, claims = sdc.extract_claim_v2_facts(
        nvr.fetch_comments(issue, gh_json))
    if not readable:
        raise WorkerPoolError(POOL_UNREADABLE, "canonical claim facts unreadable")
    return [dict(claim) for claim in claims]


def acquisition_generation(claims: Iterable[Mapping[str, Any]],
                           claim: Mapping[str, Any]) -> int:
    """The winning acquisition's own 1-based generation (#2776 round-2).

    The generation is a pure runtime fact of the canonical Claim v2 set of this
    dispatch: it is never the Work Control revision and never reused between two
    acquisitions, so two winning acquisitions of one revision always materialize
    different generations.
    """
    dispatch = str((claim or {}).get("dispatch_id") or "")
    claim_id = str((claim or {}).get("claim_id") or "")
    scope = [item for item in claims or ()
             if str((item or {}).get("dispatch_id") or "") == dispatch]
    ordered = sorted(scope, key=lambda item: (str(item.get("claimed_at") or ""),
                                             str(item.get("claim_id") or "")))
    for index, item in enumerate(ordered, start=1):
        if str(item.get("claim_id") or "") == claim_id:
            return index
    raise WorkerPoolError(
        POOL_MATERIALIZATION_FAILED,
        "winning claim is absent from its own canonical claim set")


def acquire_task(task: PoolTask, *, agent_id: str, start_sha: str,
                 repository: str,
                 gh_json: Callable[[list[str], str], Any],
                 claim_publisher: Callable[[int, dict], Mapping[str, Any]] | None = None,
                 claim_reader: Callable[[int, Any], list[dict]] | None = None,
                 lease_hours: int = 48,
                 store: Any = None) -> dict:
    """Atomically acquire ONE task through the canonical Claim v2 primitive.

    Exactly one racing Worker wins; a loss is reported as ``POOL_CLAIM_LOST`` with
    zero source mutation so the caller can rescan the remaining pool.  The winning
    acquisition's generation is read back from the canonical claim set.

    #2776 CP-A: the production path appends the Claim through the ONE GitHubStore
    with an explicit bounded metadata ``WriteCapability`` (never a generic writable
    ``gh_json`` callback); ``claim_publisher`` remains a test seam only.
    """
    import native_v2_continuation as nvc

    claim = nvc.build_claim_v2(task.control, agent_id=agent_id,
                               start_sha=start_sha, lease_hours=lease_hours)
    captured: list[dict] = []

    def _read_comments(issue: int):
        claims = (claim_reader or default_claim_reader)(issue, gh_json)
        captured[:] = [dict(item) for item in claims]
        return claims

    if claim_publisher is None:
        claim_publisher = lambda issue, record: publish_claim_v2(  # noqa: E731
            store, issue, record, read_comments=_read_comments)
    try:
        published = claim_publisher(task.issue, claim)
    except WorkerPoolError:
        raise
    except nvc.ContinuationError as exc:
        raise WorkerPoolError(POOL_CLAIM_LOST, str(exc)) from exc
    winner = dict((published or {}).get("claim") or claim)
    if not captured:
        captured[:] = [dict(item) for item in _read_comments(task.issue)]
    return {
        "ok": True,
        "code": POOL_OK,
        "claim": winner,
        "comment_id": (published or {}).get("comment_id"),
        "lease_id": claim_lease_id(winner),
        "assignment_generation": acquisition_generation(captured, winner),
    }


# --------------------------------------------------------------------------- #
# #2776 CP-A: ONE-Store metadata writes (explicit WriteCapability + exact readback)
# --------------------------------------------------------------------------- #
def default_store_progress(stage: str, detail: str) -> None:
    """Bounded console progress for the production Worker Store.

    #2776 CP-A final: the production GitHub control plane must be live-visible on
    the current console; the detail is bounded so one call cannot flood it.
    """
    print(f"PROGRESS github-store:{stage} {str(detail)[:200]}", flush=True)


def writable_store(repository: str, *, writer_id: str, workspace_id: str,
                   lease_id: str = "", progress=None) -> _store.GitHubStore:
    """The ONE Store carrying an explicit bounded metadata ``WriteCapability``.

    Default-deny is preserved: the capability must be constructed deliberately and
    is local to the Worker metadata path (Claim append + Assignment CAS); no
    generic writable transport callback exists on the production path.  The
    production progress hook is the bounded console channel above.
    """
    return _store.GitHubStore(
        str(repository),
        progress=progress if progress is not None else default_store_progress,
        write_capability=_store.WriteCapability(
            CLAIM_WRITE_REASON, writer_id=str(writer_id),
            workspace_id=str(workspace_id), lease_id=str(lease_id)))


def publish_claim_v2(store: Any, issue: int, claim: Mapping[str, Any], *,
                     read_comments: Callable[[int], list[dict]] | None = None
                     ) -> dict:
    """Append Claim v2 through the ONE Store + exact readback + arbitration.

    The Claim body/validation/arbitration semantics stay the canonical Claim v2
    ones; only the transport becomes an explicit-capability Store write with an
    exact comment-id readback.  A lost race is ``POOL_CLAIM_LOST`` and a failed or
    ambiguous write is ``POOL_CLAIM_WRITE_FAILED`` -- never a silent win.
    """
    import check_claim_arbitration as cca
    import self_discovery_core as sdc

    inner = cca.validate_claim_v2(dict(claim))
    body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
            + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: inner}, ensure_ascii=False,
                         indent=2, sort_keys=True)
            + "\n```")
    try:
        readback = store.create_comment(
            int(issue), body,
            verifier=lambda record: str(record.get("body") or "").strip()
            == body.strip())
    except Exception as exc:  # noqa: BLE001 - never upgrade a failed write to a win
        raise WorkerPoolError(POOL_CLAIM_WRITE_FAILED, str(exc)) from exc
    comment_id = int((getattr(readback, "payload", {}) or {}).get("id") or 0)
    if not comment_id:
        raise WorkerPoolError(POOL_CLAIM_WRITE_FAILED,
                              "claim write returned no comment identity")
    reader = read_comments or (lambda target: store.fetch_comments(int(target)))
    readable, claims = sdc.extract_claim_v2_facts(list(reader(int(issue))))
    if not readable:
        raise WorkerPoolError(POOL_UNREADABLE,
                              "post-write canonical claim facts unreadable")
    scope = [item for item in claims
             if str(item.get("dispatch_id") or "") == str(inner["dispatch_id"])]
    winner = cca.arbitrate_v2(scope, inner["claimed_at"])
    if winner is None or winner.get("claim_id") != inner["claim_id"]:
        raise WorkerPoolError(
            POOL_CLAIM_LOST,
            "post-write arbitration lost (a foreign/earlier claim won)")
    return {"ok": True, "code": POOL_OK, "claim": dict(winner),
            "comment_id": comment_id,
            "claims": [dict(item) for item in claims]}


def branch_pr_present(branch: str, *, repository: str,
                      gh_json: Callable[[list[str], str], Any]) -> bool:
    """Whether an OPEN PR already exists for this feature ref (#2776 CP-A)."""
    owner = str(repository).split("/")[0]
    endpoint = (f"repos/{repository}/pulls?state=open&head={owner}:{branch}")
    rows = gh_json(["api", endpoint], f"branch-first PR-absence probe {branch}")
    return bool(list(rows or ()))


def _canonical_readback_body(store: Any, carrier_issue: int,
                             readback: Any) -> str:
    """The Store-returned canonical body, or a fresh Store re-read (#2776 CP-A).

    A CAS whose readback body is absent/unreadable proves nothing, and the local
    ``prepared`` text is never accepted as readback evidence: publication fails
    closed instead.
    """
    payload = getattr(readback, "payload", None)
    body = payload.get("body") if isinstance(payload, Mapping) else None
    if isinstance(body, str) and body.strip():
        return body
    try:
        fresh = store.read_issue_body(int(carrier_issue))
    except Exception as exc:  # noqa: BLE001 - unreadable readback is a failure
        raise WorkerPoolError(
            POOL_ASSIGNMENT_READBACK_FAILED,
            f"post-CAS canonical body unreadable: {exc}") from exc
    if not isinstance(fresh, str) or not fresh.strip():
        raise WorkerPoolError(
            POOL_ASSIGNMENT_READBACK_FAILED,
            "post-CAS Store readback returned no canonical body")
    return fresh


def publish_assignment(store: Any, packet: Mapping[str, Any], *,
                       gh_json: Callable[[list[str], str], Any] | None = None,
                       repository: str = "",
                       repo: str | None = None,
                       pr_probe: Callable[[str], bool] | None = None,
                       ref_probe: Callable[[str], str] | None = None) -> dict:
    """CAS-publish exactly one canonical CURRENT Assignment + exact readback.

    The destination is the canonical carrier body (carrier PR for PR-backed
    SOURCE; the Task Issue body for branch-first SOURCE and NON_SOURCE) and the
    write is the existing ``patch_issue_body(expected_basis=...)`` CAS.

    #2776 CP-A correction: for a branch-first assignment the exact EXISTING remote
    feature ref is re-proved (still at ``expected_remote_head``, still no OPEN PR)
    immediately before the CAS, so a ref deleted/moved or a PR created between the
    pool read and the CAS performs no mutation at all; and the success readback
    must be a real canonical body returned or re-read by the Store.
    """
    assignment = dict(packet)
    carrier_issue = od.assignment_carrier_issue(assignment)
    if od.is_branch_first_packet(assignment):
        branch = str(assignment.get("branch") or "")
        expected = str(assignment.get("expected_remote_head") or "").strip().lower()
        probe_pr = pr_probe
        if probe_pr is None:
            if gh_json is None or not repository:
                raise WorkerPoolError(
                    POOL_CARRIER_UNRESOLVED,
                    "branch-first publication needs a PR-absence probe")
            probe_pr = lambda ref: branch_pr_present(  # noqa: E731
                ref, repository=repository, gh_json=gh_json)
        probe_ref = ref_probe
        if probe_ref is None:
            if not repo:
                raise WorkerPoolError(
                    POOL_CARRIER_UNRESOLVED,
                    "branch-first publication needs a local checkout for the "
                    "remote-ref re-proof")
            probe_ref = lambda ref: default_branch_head_reader(ref, repo=repo)  # noqa: E731
        # Fresh re-proof immediately before the CAS (no mutation on drift).
        live_head = str(probe_ref(branch) or "").strip().lower()
        if live_head != expected:
            raise WorkerPoolError(
                POOL_BRANCH_FIRST_REF_MOVED,
                f"branch-first carrier {branch!r} is at {live_head or 'ABSENT'} "
                f"!= {expected} at CAS time")
        if probe_pr(branch):
            raise WorkerPoolError(
                POOL_BRANCH_FIRST_PR_PRESENT,
                f"branch-first carrier {branch!r} already has an OPEN PR")
    try:
        live = store.read_issue_body(int(carrier_issue))
    except Exception as exc:  # noqa: BLE001 - unreadable basis never publishes
        raise WorkerPoolError(POOL_ASSIGNMENT_PUBLISH_FAILED,
                              f"assignment basis unreadable: {exc}") from exc
    prepared = od.replace_current_packet(str(live), assignment)
    try:
        readback = store.patch_issue_body(int(carrier_issue), prepared,
                                          expected_basis=str(live))
    except Exception as exc:  # noqa: BLE001 - failed/ambiguous CAS is not a publish
        raise WorkerPoolError(POOL_ASSIGNMENT_PUBLISH_FAILED, str(exc)) from exc
    body = _canonical_readback_body(store, int(carrier_issue), readback)
    try:
        od.validate_published_assignment(body, packet=assignment)
    except od.OwnerDispatchError as exc:
        raise WorkerPoolError(POOL_ASSIGNMENT_READBACK_FAILED, str(exc)) from exc
    return {"ok": True, "code": POOL_OK, "carrier_issue": int(carrier_issue),
            "packet_id": assignment.get("packet_id"),
            "assignment_generation": assignment.get("assignment_generation"),
            "lease_id": assignment.get("lease_id"),
            "writer_id": assignment.get("writer_id"),
            "workspace_id": assignment.get("workspace_id")}


def materialize_assignment(task: PoolTask, claim: Mapping[str, Any], *,
                           repository: str,
                           writer_id: str,
                           workspace_id: str,
                           accepted_control_plane_commit: str,
                           assignment_generation: int | None = None,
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
    generation = (assignment_generation if assignment_generation is not None
                 else claim.get("assignment_generation"))
    if isinstance(generation, bool) or not isinstance(generation, int) \
            or generation <= 0:
        # #2776 round-2: the generation is the winning acquisition's own runtime
        # fact.  Falling back to the Work Control revision would silently reuse
        # one generation for two distinct acquisitions, so it fails closed.
        raise WorkerPoolError(
            POOL_MATERIALIZATION_FAILED,
            "materialization requires the winning acquisition generation")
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
        assignment_generation=int(generation),
        truth_head=str(truth_head or carrier.head_sha))
    return od.build_packet(projection, packet_policy)


def worker_status_line(*, task: str = "无", result: str = "无",
                       worker: str = "可用",
                       next_action: str = "轮询任务",
                       human_action: str = "无") -> str:
    """The frozen human-facing Worker status line (.agents/rules §5).

    Project language only: the project's working language is Chinese, so this must
    NOT hard-code a Chinese/English side-by-side form (and no localization
    subsystem is introduced for it).  Callers may pass canonical machine tokens as
    values when a machine-readable token is genuinely required.
    """
    return (f"任务 = {task} | 结果 = {result} | 执行者 = {worker} | "
            f"下一步 = {next_action} | 需要人工操作 = {human_action}")


__all__ = [
    "POOL_OK", "POOL_COMPLETE", "POOL_UNREADABLE", "POOL_NO_POLICY",
    "POOL_CLAIM_LOST", "POOL_MATERIALIZATION_FAILED", "POOL_CARRIER_UNRESOLVED",
    "WorkerPoolError", "PoolTask", "PoolRead", "pool_eligible", "pool_order_key",
    "order_eligible", "default_gh_json", "default_dependency_reader",
    "default_carrier_reader", "default_branch_head_reader", "truth_head_reader",
    "read_task_pool", "static_eligible", "acquire_task",
    "default_claim_reader", "acquisition_generation", "materialize_assignment",
    "claim_lease_id", "worker_status_line",
    "writable_store", "store_read_transport", "publish_claim_v2",
    "publish_assignment", "branch_pr_present", "CLAIM_WRITE_REASON",
]
