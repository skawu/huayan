#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Self-discovery entrypoint (#2688 R3 bounded-adapter cutover).

Imported API stays backward-compatible by re-exporting self_discovery_core
read-only helpers.  The ordinary generic Developer request no longer enters the
Native-v2 global queue or claims project work: it enters the ONE canonical
bounded Local Execution Adapter (one Owner Local Execution Packet, no queue
scan, no Claim, no Result, no next-task selection).

#2768 cross-version rule: when an Owner packet is actually present, the generic
trigger enters the adapter implementation loaded from the latest accepted ADS
control-plane Git object through ``local_execution_bootstrap``.  A no-packet
invocation retains the R3 in-worktree adapter fast-fail only because it has zero
mutation authority.

The autonomous Native-v2 session and the legacy v1 bootstrap survive only
behind the explicit ``--legacy-audit`` bounded switch (audit / R4 retirement),
and are never reachable from generic packet execution.
"""
from __future__ import annotations

import os
import sys

import self_discovery_core as _core

BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"

for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)


def _arg_value(argv, flag):
    try:
        idx = argv.index(flag)
    except ValueError:
        return None
    return argv[idx + 1] if idx + 1 < len(argv) else None


def _is_generic_ready(argv):
    if "--issue-pointer" in argv:
        return False
    if "--ready" in argv:
        return True
    request = _arg_value(argv, "--request")
    if request is None:
        return False
    lowered = request.strip().lower()
    # #2703: consume the canonical detection surface rather than restating the
    # trigger rule here (a second driftable copy); the Developer generic entry
    # must be recognized by the same detection as detect_mode.
    return ("ready" in lowered
            or any(t.lower() in lowered for t in _core.SELF_DISCOVERY_TRIGGERS)
            or _core.is_developer_generic_request(request))


def _paged_native_v2_gh_json(cmd, context):
    """Native-v2 transport with page-bounded OPEN-Issue inventory reads.

    #2687 R2: the inventory endpoint is served by the bootstrap's single bounded
    reader (hard page cap + monotonic-advance proof) instead of a second
    pagination implementation here.  Non-inventory commands pass straight
    through to the Native-v2 transport.
    """
    import native_v2 as _nv2
    from bootstrap_remote_main import _read_open_issue_pages

    inventory = _nv2.open_issue_inventory_endpoint()
    if not cmd or inventory not in str(cmd[-1]):
        return _nv2._gh_json(cmd, context)
    return _read_open_issue_pages(_nv2._gh_json, per_page=100)


#: Adapter flags forwarded from the generic entry (#2688 R3).  The generic
#: Developer entry is allowed to carry ONLY these; anything else (ready-queue
#: selection, Claim, --issue-pointer scoping, ...) stays outside the ordinary
#: path by construction.
_ADAPTER_VALUE_FLAGS = ("--repo", "--accepted-ref", "--packet-file", "--stage",
                        "--writer-id", "--workspace-id", "--lease-id", "--fence-token",
                        "--release-fence", "--wall-deadline-seconds",
                        "--assignment-generation")
_ADAPTER_BOOL_FLAGS = ("--acquire-fence",)


def _forward_bounded_adapter_args(argv):
    """Keep only recognized canonical-adapter flags from a generic request."""
    forward = []
    index = 0
    while index < len(argv):
        arg = argv[index]
        if arg == "--run":
            forward.extend(argv[index:])
            break
        if arg in _ADAPTER_VALUE_FLAGS:
            if index + 1 < len(argv):
                forward.extend([arg, argv[index + 1]])
                index += 2
                continue
            index += 1
            continue
        if arg in _ADAPTER_BOOL_FLAGS:
            forward.append(arg)
        index += 1
    return forward


def _recovered_identity_argv(argv):
    """Recover the workspace-bound stable executor identity (#2770 packet-007).

    Returns ``[]`` when an explicit writer/workspace is already present, and also
    when no *valid* local receipt exists: every failure mode (unprovisioned,
    invalid, copied/foreign receipt) is deliberately left to the ONE adapter so it
    stays the single place that classifies it.  No session/cache/chat fallback.
    """
    if _arg_value(argv, "--writer-id") or _arg_value(argv, "--workspace-id"):
        return []
    repo = _arg_value(argv, "--repo") or os.getcwd()
    try:
        from agent_governance import workspace_entry as we

        return we.validate_executor_identity(repo).argv()
    except Exception:
        return []


# --------------------------------------------------------------------------- #
# #2776 Worker continuity loop (option B).
#
# The ordinary Worker entry stops being "one Assignment, then permanent STOP".
# It becomes a BOUNDED, observable Assignment loop:
#
#   AVAILABLE -> poll CURRENT Assignment -> execute -> Result/readback ->
#   recycle -> AVAILABLE -> poll again
#
# Boundaries that must never be crossed here: this is not a daemon/scheduler,
# it never scans or selects project work (it may only acquire a task the Owner
# already admitted as READY), and a Human never has to say "continue".
# --------------------------------------------------------------------------- #
WORKER_WAIT = "WORKER-WAIT"
WORKER_DONE = "WORKER-DONE"
WORKER_FAIL_CLOSED = "WORKER-FAIL-CLOSED"
WORKER_RECYCLE_BLOCKED = "WORKER-RECYCLE-BLOCKED"

#: The Developer/Worker executor profile; a READY task is only compatible with a
#: Worker whose profile matches exactly (never inferred from host/model/location).
WORKER_EXECUTOR_PROFILE = "HR-DEV-01"

#: Bounded pool poll defaults: a missing Assignment is a normal AVAILABLE state,
#: so the loop waits a little and re-reads instead of declaring failure.
DEFAULT_WORKER_POLL_ATTEMPTS = 3
DEFAULT_WORKER_POLL_INTERVAL_SECONDS = 15.0
MAX_WORKER_POLL_ATTEMPTS = 60
MAX_WORKER_POLL_INTERVAL_SECONDS = 300.0


class WorkerLoopStop(RuntimeError):
    """A Worker-loop outcome that must stop the loop (never retried to green)."""

    def __init__(self, code: str, detail: str = "") -> None:
        super().__init__(detail or code)
        self.code = code
        self.detail = detail


def _repository_slug() -> str:
    """The ONE canonical repository identity (no literal, no CLI override)."""
    from agent_governance import repository_profile

    return repository_profile.repository()


def acquire_ready_assignment(*, repo_path, writer_id: str, workspace_id: str,
                             store=None,
                             executor_profile: str = WORKER_EXECUTOR_PROFILE):
    """Production acquisition seam: READY pool -> Claim v2 -> Assignment packet.

    Returns ``None`` when the Owner-admitted pool currently holds no eligible
    READY task, a handoff mapping when this Worker won exactly one assignment, or
    raises ``WorkerLoopStop`` for a lost race (rescan) or a fail-closed read.
    """
    from pathlib import Path as _Path

    import owner_dispatcher as od
    from agent_governance import worker_task_pool as wtp
    from local_execution_bootstrap import resolve_accepted_projection

    repository = _repository_slug()
    # #2776 CP-A correction: EXACTLY ONE GitHubStore instance drives the whole
    # production acquisition path -- pool read, carrier read, Claim append, Claim
    # arbitration read and the Assignment CAS/readback all derive from this object
    # (never a second parallel transport), and its transport is the observable one.
    # The loop injects its own single Store; a standalone call constructs one.
    if store is None:
        store = wtp.writable_store(repository, writer_id=writer_id,
                                   workspace_id=workspace_id)
    gh_json = wtp.store_read_transport(store)
    projection = resolve_accepted_projection(_Path(repo_path))
    print(f"PROGRESS worker pool read repository={repository} "
          f"accepted={projection.commit[:12]} stage={projection.stage}", flush=True)
    pool = wtp.read_task_pool(gh_json, repository, executor_profile=executor_profile,
                              repo=repo_path, base_commit=projection.commit)
    print(f"PROGRESS worker pool eligible={len(pool.eligible)} "
          f"excluded={len(pool.excluded)}", flush=True)
    if pool.empty:
        return None
    task = pool.eligible[0]
    carrier = task.carrier
    start_sha = carrier.head_sha if carrier is not None else projection.commit
    try:
        acquired = wtp.acquire_task(
            task, agent_id=writer_id, start_sha=start_sha, repository=repository,
            gh_json=gh_json, store=store)
    except wtp.WorkerPoolError as exc:
        if exc.code == wtp.POOL_CLAIM_LOST:
            # Lost the race: zero source mutation, rescan the remaining pool.
            raise WorkerLoopStop(wtp.POOL_CLAIM_LOST, exc.detail) from exc
        raise WorkerLoopStop(exc.code, exc.detail) from exc
    packet = wtp.materialize_assignment(
        task, acquired["claim"], repository=repository, writer_id=writer_id,
        workspace_id=workspace_id,
        accepted_control_plane_commit=projection.commit,
        assignment_generation=acquired.get("assignment_generation"),
        carrier=carrier,
        truth_head=(carrier.head_sha
                    if carrier.carrier_kind == od.CARRIER_KIND_NON_SOURCE else ""))
    # #2776 CP-A: the winner CAS-publishes the canonical CURRENT Assignment to the
    # canonical carrier body (PR for PR-backed SOURCE; Task Issue for branch-first
    # SOURCE / NON_SOURCE) and exact-readbacks it.  The stable-identity Adapter then
    # fresh-reads that canonical Assignment -- there is NO temp packet authority and
    # no packet-file transport on the production path.
    published = wtp.publish_assignment(
        store, packet, repository=repository, gh_json=gh_json, repo=repo_path)
    print(f"PROGRESS worker published assignment packet={packet['packet_id']} "
          f"carrier=#{published['carrier_issue']} "
          f"generation={published['assignment_generation']}", flush=True)
    return {
        "issue": task.issue,
        "packet_id": packet["packet_id"],
        "carrier_issue": published["carrier_issue"],
        "generation": published["assignment_generation"],
        "argv": [],
        "source": f"pool:#{task.issue}#{packet['packet_id']}",
    }


def run_worker_continuity(*, adapter_runner, acquirer=None, status=None,
                          sleeper=None, clock=None, result_publisher=None,
                          recycler=None,
                          max_assignments: int = 0,
                          lifetime_seconds: float = 0.0,
                          poll_attempts: int = DEFAULT_WORKER_POLL_ATTEMPTS,
                          poll_interval_seconds: float =
                          DEFAULT_WORKER_POLL_INTERVAL_SECONDS,
                          cleanup=None) -> dict:
    """Worker Assignment loop with bounded backoff and NO default expiry.

    ``max_assignments=0`` and ``lifetime_seconds=0`` both mean UNLIMITED: an idle
    Worker keeps AVAILABLE/waiting with bounded backoff and picks up a task that
    becomes READY later without any Human restart.  An explicit non-zero bound is
    the only way this loop returns the idle ``WORKER-WAIT`` outcome (used for a
    bounded evidence run and by tests); a finite default lifetime is deliberately
    NOT what this implements.

    ``adapter_runner(extra_argv) -> int`` runs one canonical adapter invocation;
    ``acquirer()`` may supply a READY-pool assignment ONLY when the canonical
    CURRENT-assignment readback proves there is none.  Zero Assignment is a normal
    AVAILABLE state with zero source/lifecycle mutation, while
    unreadable/ambiguous/stale/mismatched assignment facts stay fail-closed.

    A successful invocation is followed by the mandatory terminal obligations of
    this Worker: canonical Result publication/readback (``result_publisher``) and
    recycle-to-main (``recycler``), and only then does the loop poll again.
    """
    import time as _time

    from agent_governance import worker_task_pool as wtp
    from local_execution_adapter import EXIT_NO_PACKET, EXIT_PACKET_CONSUMED

    status = status or (lambda line: print(line, flush=True))
    sleeper = sleeper or _time.sleep
    clock = clock or _time.monotonic
    started = clock()
    attempts = max(1, min(int(poll_attempts), MAX_WORKER_POLL_ATTEMPTS))
    interval = max(0.0, min(float(poll_interval_seconds),
                            MAX_WORKER_POLL_INTERVAL_SECONDS))
    limit = max(0, int(max_assignments))
    lifetime = max(0.0, float(lifetime_seconds))
    executed = 0
    task_label = "NONE"
    print(f"START worker continuity loop max_assignments="
          f"{limit or 'unlimited'} lifetime={lifetime or 'unlimited'}",
          flush=True)

    def _idle_status() -> str:
        """A bounded AVAILABLE heartbeat while waiting for a later READY task."""
        line = wtp.worker_status_line()
        status(line)
        return line

    def _expired() -> bool:
        return bool(lifetime) and (clock() - started) >= lifetime

    def _terminal(exit_state: str, code: str, detail: str = "") -> dict:
        line = wtp.worker_status_line(
            task=task_label, result="已发布" if executed else "无")
        status(line)
        print(f"{'FAIL' if code == WORKER_FAIL_CLOSED else 'DONE'} "
              f"worker-loop {code}", flush=True)
        return {"ok": code != WORKER_FAIL_CLOSED, "code": code,
                "exit_state": exit_state, "assignments_executed": executed,
                "status_line": line, "detail": detail}

    def _finish(acquired) -> None:
        """Terminal obligations for one assignment: Result, then recycle."""
        try:
            if result_publisher is not None:
                result_publisher(acquired)
            if recycler is not None:
                recycler(acquired)
        except WorkerLoopStop:
            raise
        except Exception as exc:  # noqa: BLE001 - a terminal obligation never lies
            raise WorkerLoopStop(
                "WORKER-TERMINAL-OBLIGATION-FAILED", str(exc)) from exc

    while True:
        if limit and executed >= limit:
            return _terminal("AVAILABLE", WORKER_DONE)
        if _expired():
            return _terminal("AVAILABLE", WORKER_WAIT,
                             "worker lifetime bound reached")
        rc = adapter_runner([])
        if rc in (0, EXIT_PACKET_CONSUMED):
            executed += 1
            print(f"PROGRESS worker assignment terminal rc={rc}", flush=True)
            try:
                _finish({"source": task_label})
            except WorkerLoopStop as stop:
                return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                                 f"{stop.code}: {stop.detail}")
            continue
        if rc != EXIT_NO_PACKET:
            # Unreadable/ambiguous/stale/mismatched assignment facts: never
            # downgraded to idle and never retried to green.
            return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                             f"adapter failed closed with rc={rc}")
        if acquirer is None:
            return _terminal("AVAILABLE", WORKER_WAIT,
                             "no CURRENT assignment and no pool acquisition")
        acquired = None
        idle_polls = 0
        while acquired is None:
            try:
                acquired = acquirer()
            except WorkerLoopStop as stop:
                if stop.code != "POOL-CLAIM-LOST":
                    return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                                     f"{stop.code}: {stop.detail}")
                print("PROGRESS worker claim lost; rescanning pool", flush=True)
                acquired = None
                continue
            if acquired is not None:
                break
            idle_polls += 1
            if idle_polls % attempts == 0:
                print(f"PROGRESS worker idle polls={idle_polls} "
                      f"max_assignments={limit or 'unlimited'}", flush=True)
                _idle_status()
                if limit and executed >= limit:
                    return _terminal("AVAILABLE", WORKER_DONE)
                if _expired():
                    return _terminal(
                        "AVAILABLE", WORKER_WAIT,
                        "no Owner-admitted READY task within the lifetime bound")
            sleeper(interval)
        task_label = str(acquired.get("source") or "ACQUIRED")
        try:
            rc = adapter_runner(list(acquired.get("argv") or []))
        finally:
            if cleanup is not None:
                cleanup(acquired)
        if rc not in (0, EXIT_PACKET_CONSUMED):
            return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                             f"acquired assignment failed with rc={rc}")
        executed += 1
        try:
            _finish(acquired)
        except WorkerLoopStop as stop:
            return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                             f"{stop.code}: {stop.detail}")


#: #2776 CP-A: the production Worker path carries NO local packet artifact; the
#: canonical CURRENT Assignment body is the only Authority, so there is nothing to
#: discard after a terminal assignment.


def _publish_terminal_result(*, repository: str, writer_id: str,
                             workspace_id: str, gh_json) -> dict:
    """Production terminal Result publication + exact readback (#2776 round-2).

    The Result identity is bound from the canonical CURRENT packet fresh-read at
    terminal time -- never from chat, a session cache or a caller-supplied Work
    Goal.  Publication that cannot bind a canonical packet fails closed.
    """
    import owner_dispatcher as od
    from publish_agent_result import publish as publish_result

    try:
        assignment = od.resolve_executor_assignment(
            gh_json=gh_json, repository=repository, writer_id=writer_id,
            workspace_id=workspace_id)
    except od.AssignmentReadbackError as exc:
        raise WorkerLoopStop("WORKER-RESULT-UNBOUND", exc.code) from exc
    packet = assignment.packet
    result = publish_result(
        repository, int(packet["issue"]), "waiting-review",
        f"Worker assignment {packet['packet_id']} is terminal on carrier "
        f"#{assignment.carrier}; handed back for Owner exact-head Review.",
        current_round=int(packet.get("round") or 1),
        active_pr=int(assignment.carrier),
        head_sha=str(packet.get("expected_remote_head") or "") or None,
        packet_carrier=int(assignment.carrier))
    print(f"PROGRESS worker Result {result.get('code')} "
          f"result_id={result.get('result_id')}", flush=True)
    return result


def _recycle_workspace(*, repo_path) -> dict:
    """Production recycle-to-main: the Worker's mandatory terminal cleanup.

    #2776 CP-A correction: every recycle child runs through the maintained
    ``observable_process`` primitive, so the substantive Git control-plane steps
    are live-visible in the current console.
    """
    from agent_governance import observable_process as _obs

    def git(*args: str):
        return _obs.run_observable(
            ["git", "-C", str(repo_path), *args],
            step_id=f"worker-recycle:{args[0] if args else 'git'}",
            timeout=180,
            heartbeat_interval=0.0,
            stream=sys.stdout,
            tail_limit=4096,
            command_summary="worker terminal recycle git " + " ".join(args))

    switch = git("switch", "main")
    if switch.rc != 0:
        raise WorkerLoopStop(
            WORKER_RECYCLE_BLOCKED,
            (switch.stderr or switch.stdout or "").strip()[:200])
    if git("fetch", "--no-tags", "origin", "main").rc != 0:
        raise WorkerLoopStop(WORKER_RECYCLE_BLOCKED, "fetch origin main failed")
    heads: dict[str, str] = {}
    for ref in ("HEAD", "refs/heads/main", "refs/remotes/origin/main"):
        proc = git("rev-parse", ref)
        if proc.rc != 0:
            raise WorkerLoopStop(WORKER_RECYCLE_BLOCKED, f"{ref} is unreadable")
        heads[ref] = proc.stdout.strip()
    if len(set(heads.values())) != 1:
        raise WorkerLoopStop(
            WORKER_RECYCLE_BLOCKED,
            f"recycle did not reach the accepted baseline: {heads}")
    if git("status", "--porcelain").stdout.strip():
        raise WorkerLoopStop(WORKER_RECYCLE_BLOCKED,
                             "workspace is not clean after recycle")
    print(f"PROGRESS worker recycle HEAD={heads['HEAD'][:12]} "
          "(== main == origin/main)", flush=True)
    return {"ok": True, "head": heads["HEAD"], "branch": "main"}


def _run_worker_loop(argv) -> int:
    """CLI wiring for the Worker continuity loop (production obligations wired)."""
    from agent_governance import repository_profile
    from agent_governance import worker_task_pool as wtp
    from local_execution_bootstrap import (
        packet_source_declared, run_accepted_local_execution_adapter,
    )

    forward = _forward_bounded_adapter_args(argv)
    declared_writer = _arg_value(argv, "--writer-id")
    declared_workspace = _arg_value(argv, "--workspace-id")
    if declared_writer and declared_workspace:
        identity = ["--writer-id", declared_writer,
                    "--workspace-id", declared_workspace]
    else:
        recovered = _recovered_identity_argv(forward)
        identity = [*forward, *recovered] if recovered else []
    if not identity:
        print("FAIL worker-loop EXECUTOR_IDENTITY_UNPROVISIONED", flush=True)
        return 34
    if packet_source_declared(forward):
        # An explicit Owner packet source keeps the single-shot semantics: the
        # continuity loop exists for Worker-pool acquisition only.
        return run_accepted_local_execution_adapter([*forward, *identity])
    repo_path = _arg_value(argv, "--repo") or os.getcwd()
    executor_profile = (_arg_value(argv, "--worker-executor-profile")
                        or WORKER_EXECUTOR_PROFILE)
    writer_id = _arg_value(identity, "--writer-id") or ""
    workspace_id = _arg_value(identity, "--workspace-id") or ""
    repository = repository_profile.repository()
    # #2776 CP-A correction: ONE GitHubStore instance serves the whole production
    # loop -- pool scan, Claim append, Claim arbitration read and the Assignment
    # CAS/readback all derive from this object; no second parallel transport.
    store = wtp.writable_store(repository, writer_id=writer_id,
                               workspace_id=workspace_id)
    gh_json = wtp.store_read_transport(store)
    adapter_runner = lambda extra: run_accepted_local_execution_adapter(  # noqa: E731
        [*forward, *identity, "--stage", "entry", *extra])

    def _acquirer():
        return acquire_ready_assignment(
            repo_path=repo_path, writer_id=writer_id, workspace_id=workspace_id,
            executor_profile=executor_profile, store=store)

    def _publisher(acquired):
        return _publish_terminal_result(
            repository=repository, writer_id=writer_id,
            workspace_id=workspace_id, gh_json=gh_json)

    def _recycler(acquired):
        return _recycle_workspace(repo_path=repo_path)

    outcome = run_worker_continuity(
        adapter_runner=adapter_runner, acquirer=_acquirer,
        result_publisher=_publisher, recycler=_recycler,
        max_assignments=int(_arg_value(argv, "--max-assignments") or 0),
        lifetime_seconds=float(_arg_value(argv, "--lifetime-seconds") or 0.0),
        poll_attempts=int(_arg_value(argv, "--poll-attempts")
                          or DEFAULT_WORKER_POLL_ATTEMPTS),
        poll_interval_seconds=float(
            _arg_value(argv, "--poll-interval-seconds")
            or DEFAULT_WORKER_POLL_INTERVAL_SECONDS))
    return 1 if outcome["code"] == WORKER_FAIL_CLOSED else 0


def _run_bounded_local_execution(argv):
    """Enter the ONE canonical bounded Local Execution Adapter.

    Packet-bearing execution uses accepted control-plane code.  The generic
    Developer trigger never selects a queue candidate, Claims, publishes a
    Result or continues into a second task.
    """
    forward = _forward_bounded_adapter_args(argv)
    from local_execution_bootstrap import (
        executor_assignment_declared,
        packet_source_declared,
        run_accepted_local_execution_adapter,
    )
    # #2770 packet-004: a complete executor identity with no local packet source
    # is a bounded assignment intent and must reach the latest accepted resolver
    # through the cross-version bootstrap instead of this checkout's copy.
    if packet_source_declared(forward) or executor_assignment_declared(forward):
        return run_accepted_local_execution_adapter(forward)
    # #2770 packet-007: with neither an explicit packet source nor an explicit
    # identity, a provisioned workspace-bound capability may supply the stable
    # identity; the accepted resolver is then entered exactly as an explicit
    # identity-only intent would be.  Unprovisioned/invalid/foreign receipts keep
    # the historical routing and are classified by the ONE adapter.
    recovered = _recovered_identity_argv(forward)
    if recovered:
        return run_accepted_local_execution_adapter([*forward, *recovered])
    from local_execution_adapter import run_local_execution_adapter
    return run_local_execution_adapter(forward)


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args:
        if _is_generic_ready(args):
            # Generic Developer execution never enters the autonomous session,
            # even if callers retain a legacy switch in their invocation.
            return _run_bounded_local_execution(
                [a for a in args if a != "--legacy-audit"])
        audit = [a for a in args if a != "--legacy-audit"]
        issue = _arg_value(audit, "--issue-pointer")
        if not issue:
            from bootstrap_remote_main import _legacy_bootstrap_main
            return _legacy_bootstrap_main(audit)
        # Explicit legacy/audit compatibility only: an explicitly named
        # ``--legacy-audit`` plus an explicit Issue pointer.  Never reachable
        # from the generic trigger and never the ordinary production path.
        from native_v2_production_session import run_native_v2_session
        forward = ["--issue", issue]
        profile = _arg_value(audit, "--profile")
        if profile:
            forward += ["--profile", profile]
        agent_id = _arg_value(audit, "--agent-id")
        if agent_id:
            forward += ["--agent-id", agent_id]
        if "--no-claim" in audit:
            forward += ["--no-claim"]
        return run_native_v2_session(forward, gh_json=_paged_native_v2_gh_json)
    if "--worker-loop" in args:
        # #2776: the ordinary Worker entry becomes a bounded Assignment loop
        # (AVAILABLE -> poll -> execute -> Result -> recycle -> AVAILABLE).
        return _run_worker_loop([a for a in args if a != "--worker-loop"])
    return _run_bounded_local_execution(args)


if __name__ == "__main__":
    raise SystemExit(main())
