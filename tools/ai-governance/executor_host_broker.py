#!/usr/bin/env python3
"""Canonical ADS Executor Host Action Broker (#2776 Availability A0-A3).

The Broker is the only mutation/action seam exposed to a managed Executor host.
It is deliberately not a scheduler, Task store, Assignment parser, workspace
manager or second Result channel.  CURRENT Assignment authority is fresh-read
through ``owner_dispatcher.resolve_executor_assignment`` and workspace mutation
authority is live-checked through ``workspace_ownership``.

This first recovery slice implements the read-only ``context`` operation and the
session ownership guard.  ``edit``/``run``/``terminal`` remain fail-closed until
the corresponding recovery steps are implemented and mechanically proven.
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_dispatcher as od  # noqa: E402
from agent_governance.github_store import GitHubStore, GitHubStoreError  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import workspace_ownership as ownership  # noqa: E402

ENV_REPO_ROOT = "HUAYAN_ADS_REPO_ROOT"
ENV_WRITER_ID = "HUAYAN_ADS_WRITER_ID"
ENV_WORKSPACE_ID = "HUAYAN_ADS_WORKSPACE_ID"
ENV_RUNTIME_INSTANCE_ID = "HUAYAN_ADS_RUNTIME_INSTANCE_ID"
ENV_LEASE_ID = "HUAYAN_ADS_LEASE_ID"

ADS_HOST_CONTEXT_MISSING = "ADS_HOST_CONTEXT_MISSING"
ADS_HOST_CONTEXT_INVALID = "ADS_HOST_CONTEXT_INVALID"
ADS_HOST_OWNERSHIP_REFUSED = "ADS_HOST_OWNERSHIP_REFUSED"
ADS_ASSIGNMENT_UNAVAILABLE = "ADS_ASSIGNMENT_UNAVAILABLE"
ADS_BROKER_OPERATION_NOT_AVAILABLE = "ADS_BROKER_OPERATION_NOT_AVAILABLE"


class BrokerError(RuntimeError):
    """Fail-closed Broker error with a stable machine code."""

    def __init__(self, code: str, detail: str) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class HostContext:
    repository_root: Path
    repository: str
    writer_id: str
    workspace_id: str
    runtime_instance_id: str
    lease_id: str

    @classmethod
    def from_env(cls, env: dict[str, str] | None = None) -> "HostContext":
        values = os.environ if env is None else env
        required = {
            "repository_root": str(values.get(ENV_REPO_ROOT) or "").strip(),
            "writer_id": str(values.get(ENV_WRITER_ID) or "").strip(),
            "workspace_id": str(values.get(ENV_WORKSPACE_ID) or "").strip(),
            "runtime_instance_id": str(values.get(ENV_RUNTIME_INSTANCE_ID) or "").strip(),
            "lease_id": str(values.get(ENV_LEASE_ID) or "").strip(),
        }
        missing = [name for name, value in required.items() if not value]
        if missing:
            raise BrokerError(
                ADS_HOST_CONTEXT_MISSING,
                "maintained Host launcher did not bind: " + ", ".join(sorted(missing)),
            )
        try:
            root = Path(required["repository_root"]).resolve(strict=True)
        except (OSError, RuntimeError) as exc:
            raise BrokerError(
                ADS_HOST_CONTEXT_INVALID,
                f"canonical repository root is unreadable: {exc}",
            ) from exc
        if not root.is_dir():
            raise BrokerError(
                ADS_HOST_CONTEXT_INVALID,
                f"canonical repository root is not a directory: {root}",
            )
        # ``ownership_path`` resolves the real Git dir (including linked
        # worktrees) and therefore doubles as a bounded repository-root proof.
        try:
            ownership.ownership_path(root)
        except ownership.WorkspaceOwnershipError as exc:
            raise BrokerError(exc.code, exc.detail) from exc
        repository = str(repository_profile.repository() or "").strip()
        if repository.count("/") != 1:
            raise BrokerError(
                ADS_HOST_CONTEXT_INVALID,
                f"repository profile is not owner/name: {repository!r}",
            )
        return cls(
            repository_root=root,
            repository=repository,
            writer_id=required["writer_id"],
            workspace_id=required["workspace_id"],
            runtime_instance_id=required["runtime_instance_id"].lower(),
            lease_id=required["lease_id"].lower(),
        )


def _require_live_ownership(context: HostContext) -> ownership.WorkspaceOwnership:
    try:
        return ownership.require_ownership(
            context.repository_root,
            writer_id=context.writer_id,
            workspace_id=context.workspace_id,
            runtime_instance_id=context.runtime_instance_id,
            lease_id=context.lease_id,
        )
    except ownership.WorkspaceOwnershipError as exc:
        raise BrokerError(ADS_HOST_OWNERSHIP_REFUSED, f"{exc.code}: {exc.detail}") from exc


def _assignment_reader(context: HostContext) -> Callable[[list[str], str], Any]:
    """Build the ONE read Store used for this Broker operation.

    A2 will bind this Store/transport to ``context.repository_root`` explicitly.
    Keeping Store construction centralized here prevents a second Assignment
    transport/parser from appearing in the Broker.
    """
    try:
        store = GitHubStore(context.repository)
    except GitHubStoreError as exc:
        raise BrokerError(ADS_ASSIGNMENT_UNAVAILABLE, str(exc)) from exc

    def read(command: list[str], label: str) -> Any:
        try:
            return store.json(["gh", *command], label)
        except GitHubStoreError as exc:
            raise BrokerError(ADS_ASSIGNMENT_UNAVAILABLE, str(exc)) from exc

    return read


def resolve_context(
    context: HostContext,
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> dict[str, Any]:
    """Return exact CURRENT Assignment facts for this live Host runtime.

    Ownership is checked both before and after the canonical GitHub fresh-read.
    A Host that loses/replaces its fence while I/O is in flight therefore cannot
    return a stale context as usable authority.
    """
    live = _require_live_ownership(context)
    reader = gh_json or _assignment_reader(context)
    try:
        assignment = od.resolve_executor_assignment(
            gh_json=reader,
            repository=context.repository,
            writer_id=context.writer_id,
            workspace_id=context.workspace_id,
            lease_id=context.lease_id,
            generation=None,
        )
    except od.AssignmentReadbackError as exc:
        raise BrokerError(exc.code, exc.detail) from exc
    _require_live_ownership(context)

    packet = dict(assignment.packet)
    exact = (
        packet.get("writer_id") == context.writer_id
        and packet.get("workspace_id") == context.workspace_id
        and packet.get("lease_id") == context.lease_id
        and packet.get("repository") == context.repository
    )
    if not exact:
        raise BrokerError(
            ADS_ASSIGNMENT_UNAVAILABLE,
            "fresh Assignment does not exactly bind the live Host ownership identity",
        )
    return {
        "schema": "huayan.ads-host-context/v1",
        "repository": context.repository,
        "repository_root": str(context.repository_root),
        "writer_id": context.writer_id,
        "workspace_id": context.workspace_id,
        "runtime_instance_id": context.runtime_instance_id,
        "lease_id": context.lease_id,
        "ownership_acquired_at": live.acquired_at,
        "assignment_source": assignment.source,
        "assignment_generation": assignment.assignment_generation,
        "packet_id": packet.get("packet_id"),
        "issue": packet.get("issue"),
        "pr": packet.get("pr"),
        "work_goal_id": packet.get("work_goal_id"),
        "package_id": packet.get("package_id"),
        "branch": packet.get("branch"),
        "expected_remote_head": packet.get("expected_remote_head"),
        "accepted_control_plane_commit": packet.get("accepted_control_plane_commit"),
        "allowed_files": list(packet.get("allowed_files") or []),
        "allowed_maintained_tools": list(packet.get("allowed_maintained_tools") or []),
        "allow_commit": bool(packet.get("allow_commit", False)),
        "allow_push": bool(packet.get("allow_push", False)),
        "temporary_helper_budget": packet.get("temporary_helper_budget", 0),
    }


def _read_payload(json_stdin: bool) -> dict[str, Any]:
    if not json_stdin:
        return {}
    try:
        payload = json.loads(sys.stdin.read() or "{}")
    except json.JSONDecodeError as exc:
        raise BrokerError(ADS_HOST_CONTEXT_INVALID, f"JSON stdin is invalid: {exc}") from exc
    if not isinstance(payload, dict):
        raise BrokerError(ADS_HOST_CONTEXT_INVALID, "JSON stdin payload must be an object")
    return payload


def dispatch(operation: str, payload: dict[str, Any], *, context: HostContext) -> dict[str, Any]:
    if operation == "context":
        if payload:
            raise BrokerError(ADS_HOST_CONTEXT_INVALID, "context operation accepts no payload")
        return {"ok": True, "code": "ADS_CONTEXT0", "context": resolve_context(context)}
    raise BrokerError(
        ADS_BROKER_OPERATION_NOT_AVAILABLE,
        f"{operation!r} is fail-closed until its A0-A3 recovery step is implemented",
    )


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("operation", choices=("context", "edit", "run", "terminal"))
    parser.add_argument("--json-stdin", action="store_true")
    args = parser.parse_args(argv)
    try:
        context = HostContext.from_env()
        payload = _read_payload(args.json_stdin)
        result = dispatch(args.operation, payload, context=context)
    except BrokerError as exc:
        print(json.dumps({"ok": False, "code": exc.code, "detail": exc.detail},
                         ensure_ascii=False, sort_keys=True), file=sys.stderr, flush=True)
        return 2
    print(json.dumps(result, ensure_ascii=False, sort_keys=True), flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
