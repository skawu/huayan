#!/usr/bin/env python3
"""Canonical ADS Executor Host Action Broker (#2776 Availability A0-A3).

The Broker is the only mutation/action seam exposed to a managed Executor host.
It is deliberately not a scheduler, Task store, Assignment parser, workspace
manager or second Result channel. CURRENT Assignment authority is fresh-read
through ``owner_dispatcher.resolve_executor_assignment`` and workspace mutation
authority is live-checked through ``workspace_ownership``.

Implemented recovery surface:
* ``context``: exact live Host ownership + canonical Assignment fresh-read;
* ``edit``: one repo-contained, allowed-files, exact-text replacement.

``run``/``terminal`` remain fail-closed until their ordered recovery steps are
implemented and mechanically proven.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from dataclasses import dataclass
from pathlib import Path, PurePosixPath
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import local_execution_adapter as lea  # noqa: E402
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
ADS_EDIT_INVALID = "ADS_EDIT_INVALID"
ADS_EDIT_SCOPE_REFUSED = "ADS_EDIT_SCOPE_REFUSED"
ADS_EDIT_MATCH_REFUSED = "ADS_EDIT_MATCH_REFUSED"
ADS_EDIT_IO = "ADS_EDIT_IO"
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
    """Build the ONE root-bound read Store used for this Broker operation."""
    try:
        store = GitHubStore(context.repository, repo_root=context.repository_root)
    except GitHubStoreError as exc:
        raise BrokerError(ADS_ASSIGNMENT_UNAVAILABLE, str(exc)) from exc

    def read(command: list[str], label: str) -> Any:
        try:
            return store.json(["gh", *command], label)
        except GitHubStoreError as exc:
            raise BrokerError(ADS_ASSIGNMENT_UNAVAILABLE, str(exc)) from exc

    return read


def _assignment_signature(assignment: od.ExecutorAssignment) -> tuple[object, ...]:
    packet = assignment.packet
    return (
        packet.get("packet_id"),
        assignment.assignment_generation,
        packet.get("writer_id"),
        packet.get("workspace_id"),
        packet.get("lease_id"),
        packet.get("branch"),
        packet.get("expected_remote_head"),
    )


def _fresh_assignment(
    context: HostContext,
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> tuple[ownership.WorkspaceOwnership, od.ExecutorAssignment]:
    """Prove live ownership around one canonical Assignment fresh-read."""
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
    live = _require_live_ownership(context)
    packet = assignment.packet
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
    return live, assignment


def resolve_context(
    context: HostContext,
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> dict[str, Any]:
    live, assignment = _fresh_assignment(context, gh_json=gh_json)
    packet = dict(assignment.packet)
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


def _contained_target(context: HostContext, raw_path: object) -> tuple[Path, str]:
    text = str(raw_path or "").strip().replace("\\", "/")
    if (not text or "\x00" in text or text.startswith("/")
            or text.startswith("//") or re.match(r"^[A-Za-z]:", text)):
        raise BrokerError(ADS_EDIT_INVALID, "edit path must be repository-relative")
    logical = PurePosixPath(text)
    if any(part in ("", ".", "..") for part in logical.parts):
        raise BrokerError(ADS_EDIT_INVALID, "edit path contains a non-canonical segment")
    try:
        target = (context.repository_root / Path(*logical.parts)).resolve(strict=True)
    except (OSError, RuntimeError) as exc:
        raise BrokerError(ADS_EDIT_INVALID, f"edit target is unreadable: {exc}") from exc
    try:
        relative = target.relative_to(context.repository_root).as_posix()
    except ValueError as exc:
        raise BrokerError(ADS_EDIT_SCOPE_REFUSED, "edit target escapes repository root") from exc
    if not target.is_file():
        raise BrokerError(ADS_EDIT_INVALID, "edit target is not a regular file")
    return target, relative


def edit_exact(
    context: HostContext,
    payload: dict[str, Any],
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> dict[str, Any]:
    """Apply exactly one governed text replacement, with no executable input."""
    path_value = payload.get("path")
    old_text = payload.get("old_text")
    new_text = payload.get("new_text")
    if not isinstance(old_text, str) or not old_text:
        raise BrokerError(ADS_EDIT_INVALID, "old_text must be a non-empty string")
    if not isinstance(new_text, str):
        raise BrokerError(ADS_EDIT_INVALID, "new_text must be a string")
    if old_text == new_text:
        raise BrokerError(ADS_EDIT_INVALID, "exact replacement must change text")

    _, assignment = _fresh_assignment(context, gh_json=gh_json)
    first_signature = _assignment_signature(assignment)
    packet = assignment.packet
    target, relative = _contained_target(context, path_value)
    allowed = tuple(str(item) for item in (packet.get("allowed_files") or ()))
    if not allowed or not lea._matches_allowed_file(relative, allowed):
        raise BrokerError(
            ADS_EDIT_SCOPE_REFUSED,
            f"{relative!r} is outside the CURRENT Assignment allowed_files",
        )
    if not lea.tracked_file(context.repository_root, relative):
        raise BrokerError(
            ADS_EDIT_SCOPE_REFUSED,
            f"{relative!r} is not a git-tracked maintained file",
        )

    try:
        before_bytes = target.read_bytes()
        before_text = before_bytes.decode("utf-8", errors="strict")
    except (OSError, UnicodeError) as exc:
        raise BrokerError(ADS_EDIT_IO, f"edit target is not readable UTF-8 text: {exc}") from exc
    matches = before_text.count(old_text)
    if matches != 1:
        raise BrokerError(
            ADS_EDIT_MATCH_REFUSED,
            f"old_text must match exactly once; observed {matches}",
        )
    after_text = before_text.replace(old_text, new_text, 1)
    after_bytes = after_text.encode("utf-8")

    # Re-read canonical Assignment immediately before source mutation. Rotation,
    # withdrawal or head change between preflight and write invalidates the edit.
    _, current = _fresh_assignment(context, gh_json=gh_json)
    if _assignment_signature(current) != first_signature:
        raise BrokerError(
            ADS_ASSIGNMENT_UNAVAILABLE,
            "CURRENT Assignment changed during edit preflight; source mutation refused",
        )
    _require_live_ownership(context)

    try:
        with target.open("r+b") as handle:
            live_bytes = handle.read()
            if live_bytes != before_bytes:
                raise BrokerError(
                    ADS_EDIT_MATCH_REFUSED,
                    "edit target changed after exact-match preflight; mutation refused",
                )
            handle.seek(0)
            handle.write(after_bytes)
            handle.truncate()
            handle.flush()
            os.fsync(handle.fileno())
        readback = target.read_bytes()
    except BrokerError:
        raise
    except OSError as exc:
        raise BrokerError(ADS_EDIT_IO, f"typed edit failed: {exc}") from exc
    if readback != after_bytes:
        raise BrokerError(ADS_EDIT_IO, "typed edit exact readback mismatch")
    return {
        "ok": True,
        "code": "ADS_EDIT0",
        "path": relative,
        "packet_id": assignment.packet.get("packet_id"),
        "assignment_generation": assignment.assignment_generation,
        "before_sha256": hashlib.sha256(before_bytes).hexdigest(),
        "after_sha256": hashlib.sha256(after_bytes).hexdigest(),
        "replacements": 1,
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
    if operation == "edit":
        return edit_exact(context, payload)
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
