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
    gh_json = wtp.default_gh_json(repository)
    projection = resolve_accepted_projection(_Path(repo_path))
    print(f"PROGRESS worker pool read repository={repository} "
          f"accepted={projection.commit[:12]} stage={projection.stage}", flush=True)
    pool = wtp.read_task_pool(gh_json, repository, executor_profile=executor_profile)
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
            gh_json=gh_json)
    except wtp.WorkerPoolError as exc:
        if exc.code == wtp.POOL_CLAIM_LOST:
            # Lost the race: zero source mutation, rescan the remaining pool.
            raise WorkerLoopStop(wtp.POOL_CLAIM_LOST, exc.detail) from exc
        raise WorkerLoopStop(exc.code, exc.detail) from exc
    packet = wtp.materialize_assignment(
        task, acquired["claim"], repository=repository, writer_id=writer_id,
        workspace_id=workspace_id,
        accepted_control_plane_commit=projection.commit,
        carrier=carrier,
        truth_head=(carrier.head_sha
                    if carrier.carrier_kind == od.CARRIER_KIND_NON_SOURCE else ""))
    # The canonical adapter consumes the packet through its maintained packet
    # source; the artifact is control data in the sanctioned gitignored temp root
    # and is removed by the caller as soon as the assignment is terminal.
    packet_path = (_Path(repo_path) / "temp" / "worker-assignment"
                   / f"{packet['packet_id']}.json")
    packet_path.parent.mkdir(parents=True, exist_ok=True)
    packet_path.write_text(od.render_packet(packet) + "\n", encoding="utf-8")
    extra = [
        "--packet-file", str(packet_path),
        "--materialize-exact-checkout",
        "--acquire-fence",
        "--writer-id", str(writer_id),
        "--workspace-id", str(workspace_id),
        "--lease-id", str(acquired["lease_id"]),
        "--assignment-generation", str(packet["assignment_generation"]),
    ]
    print(f"PROGRESS worker acquired #{task.issue} "
          f"packet={packet['packet_id']}", flush=True)
    return {
        "issue": task.issue,
        "packet_id": packet["packet_id"],
        "argv": extra,
        "packet_file": str(packet_path),
        "source": f"pool:#{task.issue}#{packet['packet_id']}",
    }


def run_worker_continuity(*, adapter_runner, acquirer=None, status=None,
                          sleeper=None, result_publisher=None, recycler=None,
                          max_assignments: int = 1,
                          poll_attempts: int = DEFAULT_WORKER_POLL_ATTEMPTS,
                          poll_interval_seconds: float =
                          DEFAULT_WORKER_POLL_INTERVAL_SECONDS,
                          cleanup=None) -> dict:
    """Bounded Worker Assignment loop (bounded wait/backoff; never a daemon).

    ``adapter_runner(extra_argv) -> int`` runs one canonical adapter invocation;
    ``acquirer()`` may supply a READY-pool assignment ONLY when the canonical
    CURRENT-assignment readback proves there is none.  Zero Assignment is a
    normal AVAILABLE/WAIT outcome with zero source/lifecycle mutation, while
    unreadable/ambiguous/stale/mismatched assignment facts stay fail-closed.

    A successful invocation is followed by the mandatory terminal obligations of
    this Worker: canonical Result publication/readback (``result_publisher``) and
    recycle-to-main (``recycler``), and only then does the loop become AVAILABLE
    again and poll for the next Assignment.
    """
    import time as _time

    from agent_governance import worker_task_pool as wtp
    from local_execution_adapter import EXIT_NO_PACKET, EXIT_PACKET_CONSUMED

    status = status or (lambda line: print(line, flush=True))
    sleeper = sleeper or _time.sleep
    attempts = max(1, min(int(poll_attempts), MAX_WORKER_POLL_ATTEMPTS))
    interval = max(0.0, min(float(poll_interval_seconds),
                            MAX_WORKER_POLL_INTERVAL_SECONDS))
    executed = 0
    task_label = "NONE"
    print(f"START worker continuity loop max_assignments={max_assignments}",
          flush=True)

    def _terminal(exit_state: str, code: str, detail: str = "") -> dict:
        line = wtp.worker_status_line(
            task=task_label,
            result="PUBLISHED" if executed else "NONE",
            worker="AVAILABLE", next_action="POLL_ASSIGNMENT")
        status(line)
        print(f"{'FAIL' if code == WORKER_FAIL_CLOSED else 'DONE'} "
              f"worker-loop {code}", flush=True)
        return {"ok": code != WORKER_FAIL_CLOSED, "code": code,
                "exit_state": exit_state, "assignments_executed": executed,
                "status_line": line, "detail": detail}

    def _finish(acquired) -> str:
        """Terminal obligations for one assignment: Result, then recycle."""
        if result_publisher is not None:
            result_publisher(acquired)
        if recycler is not None:
            recycler(acquired)
        return "terminal"

    while executed < max(1, int(max_assignments)):
        rc = adapter_runner([])
        if rc in (0, EXIT_PACKET_CONSUMED):
            executed += 1
            print(f"PROGRESS worker assignment terminal rc={rc}", flush=True)
            _finish({"source": task_label})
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
        for poll in range(attempts):
            try:
                acquired = acquirer()
            except WorkerLoopStop as stop:
                if stop.code != "POOL-CLAIM-LOST":
                    return _terminal("FAIL_CLOSED", WORKER_FAIL_CLOSED,
                                     f"{stop.code}: {stop.detail}")
                print("PROGRESS worker claim lost; rescanning pool", flush=True)
                acquired = None
                continue
            if acquired is not None or poll + 1 >= attempts:
                break
            print(f"PROGRESS worker AVAILABLE/WAIT poll "
                  f"{poll + 1}/{attempts}", flush=True)
            sleeper(interval)
        if acquired is None:
            return _terminal("AVAILABLE", WORKER_WAIT,
                             "no Owner-admitted READY task for this Worker")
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
        _finish(acquired)
    return _terminal("AVAILABLE", WORKER_DONE)


def _discard_acquired_packet(acquired) -> None:
    """Remove the materialized control artifact; never leave stale packets."""
    import os as _os

    path = (acquired or {}).get("packet_file")
    if not path:
        return
    try:
        _os.unlink(path)
    except OSError:
        return


def _run_worker_loop(argv) -> int:
    """CLI wiring for the bounded Worker continuity loop."""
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
    adapter_runner = lambda extra: run_accepted_local_execution_adapter(  # noqa: E731
        [*forward, *identity, "--stage", "entry", *extra])

    def _acquirer():
        return acquire_ready_assignment(
            repo_path=repo_path, writer_id=writer_id, workspace_id=workspace_id,
            executor_profile=executor_profile)

    outcome = run_worker_continuity(
        adapter_runner=adapter_runner, acquirer=_acquirer,
        max_assignments=int(_arg_value(argv, "--max-assignments") or 1),
        poll_attempts=int(_arg_value(argv, "--poll-attempts")
                          or DEFAULT_WORKER_POLL_ATTEMPTS),
        poll_interval_seconds=float(
            _arg_value(argv, "--poll-interval-seconds")
            or DEFAULT_WORKER_POLL_INTERVAL_SECONDS),
        cleanup=_discard_acquired_packet)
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
