#!/usr/bin/env python3
"""Canonical ADS Executor Host Action Broker (#2776 Availability A0-A3).

The Broker is the only action seam exposed to a managed Executor host. It is not
a scheduler, Task store, Assignment parser, workspace manager or second Result
channel. CURRENT Assignment authority is fresh-read through
``owner_dispatcher.resolve_executor_assignment`` and workspace mutation
authority is live-checked through ``workspace_ownership``.

Implemented recovery surface:
* ``context``: exact live Host ownership + canonical Assignment fresh-read;
* ``edit``: one repo-contained, allowed-files, exact-text replacement;
* ``run``: argv-only bounded read/build/test/Git actions through the maintained
  classifier and observable process runner.

``terminal`` remains fail-closed until its ordered recovery step is implemented.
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
from typing import Any, Callable, Sequence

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
ADS_RUN_INVALID = "ADS_RUN_INVALID"
ADS_RUN_DENIED = "ADS_RUN_DENIED"
ADS_RUN_GIT_GUARD = "ADS_RUN_GIT_GUARD"
ADS_RUN_CHILD_BLOCKED = "ADS_RUN_CHILD_BLOCKED"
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
    """Bind the exact canonical Assignment semantics across pre-mutation reads."""
    return (
        assignment.assignment_generation,
        json.dumps(
            assignment.packet,
            ensure_ascii=False,
            sort_keys=True,
            separators=(",", ":"),
        ),
    )


def _fresh_assignment(
    context: HostContext,
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> tuple[ownership.WorkspaceOwnership, od.ExecutorAssignment]:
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
    if not (
        packet.get("writer_id") == context.writer_id
        and packet.get("workspace_id") == context.workspace_id
        and packet.get("lease_id") == context.lease_id
        and packet.get("repository") == context.repository
    ):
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


def _logical_relative_path(raw_path: object, *, code: str) -> str:
    text = str(raw_path or "").strip().replace("\\", "/")
    if (not text or "\x00" in text or text.startswith("/")
            or text.startswith("//") or re.match(r"^[A-Za-z]:", text)):
        raise BrokerError(code, "path must be repository-relative")
    logical = PurePosixPath(text)
    if any(part in ("", "..") for part in logical.parts):
        raise BrokerError(code, "path contains a parent/non-canonical segment")
    return logical.as_posix()


def _contained_target(context: HostContext, raw_path: object) -> tuple[Path, str]:
    relative = _logical_relative_path(raw_path, code=ADS_EDIT_INVALID)
    try:
        target = (context.repository_root / Path(*PurePosixPath(relative).parts)).resolve(
            strict=True)
    except (OSError, RuntimeError) as exc:
        raise BrokerError(ADS_EDIT_INVALID, f"edit target is unreadable: {exc}") from exc
    try:
        canonical_relative = target.relative_to(context.repository_root).as_posix()
    except ValueError as exc:
        raise BrokerError(ADS_EDIT_SCOPE_REFUSED, "edit target escapes repository root") from exc
    if not target.is_file():
        raise BrokerError(ADS_EDIT_INVALID, "edit target is not a regular file")
    return target, canonical_relative


def edit_exact(
    context: HostContext,
    payload: dict[str, Any],
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> dict[str, Any]:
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
    after_bytes = before_text.replace(old_text, new_text, 1).encode("utf-8")

    _, current = _fresh_assignment(context, gh_json=gh_json)
    if _assignment_signature(current) != first_signature:
        raise BrokerError(
            ADS_ASSIGNMENT_UNAVAILABLE,
            "CURRENT Assignment changed during edit preflight; source mutation refused",
        )
    _require_live_ownership(context)
    try:
        with target.open("r+b") as handle:
            if handle.read() != before_bytes:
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


def _parse_argv(payload: dict[str, Any]) -> list[str]:
    raw = payload.get("argv_json")
    if not isinstance(raw, str) or not raw.strip():
        raise BrokerError(ADS_RUN_INVALID, "argv_json must be a JSON array string")
    try:
        value = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise BrokerError(ADS_RUN_INVALID, f"argv_json is invalid JSON: {exc}") from exc
    if not isinstance(value, list) or not value or len(value) > 128:
        raise BrokerError(ADS_RUN_INVALID, "argv must be a non-empty array of <=128 items")
    argv: list[str] = []
    for index, item in enumerate(value):
        if not isinstance(item, str) or "\x00" in item:
            raise BrokerError(ADS_RUN_INVALID, f"argv[{index}] must be a NUL-free string")
        if index == 0 and not item.strip():
            raise BrokerError(ADS_RUN_INVALID, "argv[0] must be a non-empty executable")
        if len(item) > 32768:
            raise BrokerError(ADS_RUN_INVALID, f"argv[{index}] exceeds bounded length")
        argv.append(item)
    return argv


def _argument_value(token: str) -> str:
    if token.startswith("-") and "=" in token:
        return token.split("=", 1)[1]
    return token


def _deny_external_path_shapes(argv: Sequence[str]) -> None:
    """No command may redirect its cwd/path surface outside canonical root."""
    for token in argv[1:]:
        value = _argument_value(str(token)).strip().replace("\\", "/")
        if not value or value.startswith("-"):
            continue
        if value.startswith("/") or value.startswith("//") or re.match(r"^[A-Za-z]:", value):
            raise BrokerError(ADS_RUN_DENIED, f"absolute path argument is forbidden: {token!r}")
        parts = PurePosixPath(value).parts
        if ".." in parts:
            raise BrokerError(ADS_RUN_DENIED, f"parent path escape is forbidden: {token!r}")


def _head(argv: Sequence[str]) -> str:
    return Path(str(argv[0])).name.lower()


def _git_subcommand(argv: Sequence[str]) -> str:
    for token in argv[1:]:
        text = str(token)
        if not text.startswith("-"):
            return text.lower()
    return ""


def _governance_path(raw_path: str) -> str | None:
    text = str(raw_path or "").strip().replace("\\", "/")
    if not text:
        return None
    try:
        logical = _logical_relative_path(text, code=ADS_RUN_DENIED)
    except BrokerError:
        return None
    lowered = logical.casefold()
    is_governance = (
        lowered == "agents.md"
        or lowered == ".agents"
        or lowered.startswith(".agents/")
    )
    if not is_governance:
        return None
    if text != logical:
        raise BrokerError(
            ADS_RUN_DENIED,
            f"governance path must use canonical repository form: {raw_path!r}",
        )
    return logical


def _validate_git_show_governance(argv: Sequence[str], packet: dict[str, Any]) -> None:
    """Bind governance-file reads to the exact CURRENT accepted control plane."""
    try:
        show_index = next(
            index for index, token in enumerate(argv[1:], start=1)
            if str(token).lower() == "show"
        )
    except StopIteration:
        return
    tail = [str(item) for item in argv[show_index + 1:]]
    if any(item.startswith(":") for item in tail):
        raise BrokerError(
            ADS_RUN_DENIED,
            "git show implicit-object/pathspec-magic selectors are forbidden",
        )

    references: list[tuple[str, str, str, str]] = []
    for token in tail:
        if token == "--" or token.startswith("-"):
            continue
        if ":" in token:
            revision, raw_path = token.split(":", 1)
            path = _governance_path(raw_path)
            if path is not None:
                references.append(("object", revision, path, token))
            continue
        path = _governance_path(token)
        if path is not None:
            references.append(("pathspec", "", path, token))

    if not references:
        return

    accepted = str(packet.get("accepted_control_plane_commit") or "").strip().lower()
    if not re.fullmatch(r"[0-9a-f]{40}", accepted):
        raise BrokerError(
            ADS_RUN_DENIED,
            "CURRENT Assignment accepted_control_plane_commit is not exact 40-hex",
        )
    if len(references) != 1:
        raise BrokerError(
            ADS_RUN_DENIED,
            "governance git show must contain exactly one canonical object selector",
        )
    kind, revision, path, raw = references[0]
    canonical = f"{accepted}:{path}"
    if (
        kind != "object"
        or revision != accepted
        or raw != canonical
        or tail != [canonical]
    ):
        raise BrokerError(
            ADS_RUN_DENIED,
            "governance git show must be exactly: git show "
            "<CURRENT accepted_control_plane_commit>:<canonical governance path>",
        )


def _validate_build_test(argv: Sequence[str]) -> None:
    head = _head(argv)
    lowered = [str(item).lower() for item in argv[1:]]
    if head == "cmake" and any(item in ("-e", "-p", "--install") for item in lowered):
        raise BrokerError(ADS_RUN_DENIED, "cmake -E/-P/--install is outside bounded build/test")
    if head == "black" and "--check" not in lowered and "--diff" not in lowered:
        raise BrokerError(ADS_RUN_DENIED, "black must use --check or --diff; in-place format is edit authority")
    if head == "ruff":
        if any(item in ("--fix", "--fix-only") or item.startswith("--fix=") for item in lowered):
            raise BrokerError(ADS_RUN_DENIED, "ruff --fix is edit authority")
        if "format" in lowered and "--check" not in lowered:
            raise BrokerError(ADS_RUN_DENIED, "ruff format requires --check")
    if head == "clang-format" and any(item in ("-i", "--in-place") for item in lowered):
        raise BrokerError(ADS_RUN_DENIED, "clang-format in-place mode is edit authority")
    if head == "dotnet" and any(item in ("format", "publish", "pack") for item in lowered[:2]):
        raise BrokerError(ADS_RUN_DENIED, "dotnet format/publish/pack is outside bounded build/test")
    if head in ("make", "ninja") and "install" in lowered:
        raise BrokerError(ADS_RUN_DENIED, f"{head} install is outside bounded build/test")


def _validate_git_read(argv: Sequence[str], packet: dict[str, Any]) -> None:
    sub = _git_subcommand(argv)
    lowered = [str(item).lower() for item in argv[1:]]
    if any(item in ("-c", "--git-dir", "--work-tree") or item.startswith("--git-dir=")
           or item.startswith("--work-tree=") for item in lowered):
        raise BrokerError(ADS_RUN_DENIED, "git cwd/git-dir/work-tree override is forbidden")
    if sub in ("fetch", "remote"):
        raise BrokerError(ADS_RUN_DENIED, f"git {sub} mutates local Git state and is not a read action")
    if sub == "config":
        read_flags = {"--get", "--get-all", "--get-regexp", "--list", "-l", "--show-origin"}
        if not any(flag in lowered for flag in read_flags):
            raise BrokerError(ADS_RUN_DENIED, "git config is allowed only in explicit read/query form")
    if sub == "symbolic-ref":
        positional = [item for item in argv[2:] if not str(item).startswith("-")]
        if positional != ["HEAD"]:
            raise BrokerError(ADS_RUN_DENIED, "git symbolic-ref is allowed only as a HEAD read")
    if sub == "show":
        _validate_git_show_governance(argv, packet)


def _allowed_files(packet: dict[str, Any]) -> tuple[str, ...]:
    return tuple(str(item) for item in (packet.get("allowed_files") or ()))


def _validate_git_add(argv: Sequence[str], packet: dict[str, Any]) -> None:
    tail = list(argv[2:])
    if not tail:
        raise BrokerError(ADS_RUN_DENIED, "git add requires explicit allowed file paths")
    if any(str(item).startswith("-") and str(item) != "--" for item in tail):
        raise BrokerError(ADS_RUN_DENIED, "git add flags/path-wide modes are forbidden")
    targets = [str(item) for item in tail if str(item) != "--"]
    if not targets:
        raise BrokerError(ADS_RUN_DENIED, "git add requires explicit file paths")
    allowed = _allowed_files(packet)
    for target in targets:
        if any(char in target for char in "*?["):
            raise BrokerError(ADS_RUN_DENIED, "git add pathspec wildcards are forbidden")
        logical = _logical_relative_path(target, code=ADS_RUN_DENIED)
        if not allowed or not lea._matches_allowed_file(logical, allowed):
            raise BrokerError(ADS_RUN_DENIED, f"git add target outside allowed_files: {logical}")


def _normalize_git_commit(argv: Sequence[str]) -> list[str]:
    tail = list(argv[2:])
    allowed_no_value = {"--no-verify", "--no-gpg-sign"}
    allowed_value = {"-m", "--message"}
    seen_message = False
    index = 0
    while index < len(tail):
        token = str(tail[index])
        if token in allowed_no_value:
            index += 1
            continue
        if token in allowed_value:
            if index + 1 >= len(tail):
                raise BrokerError(ADS_RUN_DENIED, f"git commit {token} requires a message")
            seen_message = True
            index += 2
            continue
        if token.startswith("--message="):
            seen_message = True
            index += 1
            continue
        raise BrokerError(ADS_RUN_DENIED, f"git commit option/path is not delegated: {token!r}")
    if not seen_message:
        raise BrokerError(ADS_RUN_DENIED, "git commit requires an explicit -m/--message")
    out = list(argv)
    if "--no-verify" not in out:
        out.append("--no-verify")
    if "--no-gpg-sign" not in out:
        out.append("--no-gpg-sign")
    return out


def _normalize_git_push(argv: Sequence[str], packet: dict[str, Any]) -> list[str]:
    branch = str(packet.get("branch") or "")
    required_ref = f"HEAD:refs/heads/{branch}"
    tail = [str(item) for item in argv[2:] if str(item) != "--no-verify"]
    if tail != ["origin", required_ref]:
        raise BrokerError(
            ADS_RUN_DENIED,
            "git push is limited to: git push origin HEAD:refs/heads/<Assignment branch>",
        )
    return ["git", "push", "origin", required_ref, "--no-verify"]


def _deadline(packet: dict[str, Any]) -> float:
    raw = packet.get("wall_deadline_seconds", lea.DEFAULT_WALL_DEADLINE_SECONDS)
    try:
        value = float(raw)
    except (TypeError, ValueError) as exc:
        raise BrokerError(ADS_RUN_INVALID, "wall_deadline_seconds is not numeric") from exc
    if not (0 < value <= 24 * 3600):
        raise BrokerError(ADS_RUN_INVALID, "wall_deadline_seconds is outside 0..86400")
    return value


def _exec(argv: Sequence[str], command_class: str, *, context: HostContext,
          deadline: float):
    return lea.execute_command(list(argv), command_class,
                               repo=context.repository_root, deadline=deadline)


def _require_success(result: Any, detail: str) -> None:
    if getattr(result, "timed_out", False) or getattr(result, "stalled", False):
        raise BrokerError(ADS_RUN_CHILD_BLOCKED, detail)


def _git_text(argv: Sequence[str], *, context: HostContext, deadline: float) -> str:
    result = _exec(argv, lea.CLASS_VCS_READ, context=context, deadline=deadline)
    _require_success(result, f"Git guard did not complete: {' '.join(argv)}")
    if int(getattr(result, "rc", 1)) != 0:
        raise BrokerError(ADS_RUN_GIT_GUARD, f"Git guard failed: {' '.join(argv)}")
    return str(getattr(result, "stdout", "") or "").strip()


def _guard_git_branch(packet: dict[str, Any], *, context: HostContext,
                      deadline: float) -> None:
    branch = _git_text(
        ["git", "symbolic-ref", "--quiet", "--short", "HEAD"],
        context=context, deadline=deadline)
    if branch != str(packet.get("branch") or ""):
        raise BrokerError(
            ADS_RUN_GIT_GUARD,
            f"checked-out branch {branch!r} != Assignment branch {packet.get('branch')!r}",
        )


def _guard_push_remote(packet: dict[str, Any], *, context: HostContext,
                       deadline: float) -> None:
    _guard_git_branch(packet, context=context, deadline=deadline)
    branch = str(packet.get("branch") or "")
    expected = str(packet.get("expected_remote_head") or "").lower()
    remote = _git_text(
        ["git", "ls-remote", "origin", f"refs/heads/{branch}"],
        context=context, deadline=deadline)
    remote_sha = remote.split()[0].lower() if remote else ""
    if remote_sha != expected:
        raise BrokerError(
            ADS_RUN_GIT_GUARD,
            f"remote branch head {remote_sha or '<missing>'} != Assignment expected {expected}",
        )
    ancestor = _exec(
        ["git", "merge-base", "--is-ancestor", expected, "HEAD"],
        lea.CLASS_VCS_READ, context=context, deadline=deadline)
    _require_success(ancestor, "Git ancestry guard did not complete")
    if int(getattr(ancestor, "rc", 1)) != 0:
        raise BrokerError(ADS_RUN_GIT_GUARD, "local HEAD is not a descendant of expected remote head")


def _staged_paths(packet: dict[str, Any], *, context: HostContext,
                  deadline: float) -> list[str]:
    text = _git_text(
        ["git", "diff", "--cached", "--name-only", "--diff-filter=ACMRTUXB"],
        context=context, deadline=deadline)
    paths = [line.strip().replace("\\", "/") for line in text.splitlines() if line.strip()]
    allowed = _allowed_files(packet)
    for path in paths:
        logical = _logical_relative_path(path, code=ADS_RUN_GIT_GUARD)
        if not allowed or not lea._matches_allowed_file(logical, allowed):
            raise BrokerError(ADS_RUN_GIT_GUARD, f"staged path outside allowed_files: {logical}")
    return paths


def run_action(
    context: HostContext,
    payload: dict[str, Any],
    *,
    gh_json: Callable[[list[str], str], Any] | None = None,
) -> dict[str, Any]:
    argv = _parse_argv(payload)
    _deny_external_path_shapes(argv)
    _, assignment = _fresh_assignment(context, gh_json=gh_json)
    initial_signature = _assignment_signature(assignment)
    packet = assignment.packet

    command_class, reason = lea.classify_command(argv, packet, repo=context.repository_root)
    if command_class == "FORBIDDEN_MUTATION":
        raise BrokerError(ADS_RUN_DENIED, reason)
    if command_class == lea.CLASS_EDIT:
        raise BrokerError(ADS_RUN_DENIED, "command-based EDIT is forbidden; use typed ads_edit")
    if _head(argv) == "gh":
        raise BrokerError(ADS_RUN_DENIED, "raw gh is not exposed by ads_run; canonical GitHub I/O uses the Store")

    deadline = _deadline(packet)
    if command_class == lea.CLASS_BUILD_TEST:
        _validate_build_test(argv)
    if command_class == lea.CLASS_VCS_READ and _head(argv) == "git":
        _validate_git_read(argv, packet)

    effective_argv = list(argv)
    git_sub = _git_subcommand(argv) if _head(argv) == "git" else ""
    if command_class == lea.CLASS_VCS_WRITE:
        if _head(argv) != "git" or git_sub not in ("add", "commit", "push"):
            raise BrokerError(ADS_RUN_DENIED, "ads_run write authority is limited to bounded git add/commit/push")
        _, current = _fresh_assignment(context, gh_json=gh_json)
        if _assignment_signature(current) != initial_signature:
            raise BrokerError(ADS_ASSIGNMENT_UNAVAILABLE, "CURRENT Assignment changed before Git mutation")
        _guard_git_branch(packet, context=context, deadline=deadline)
        if git_sub == "add":
            _validate_git_add(argv, packet)
            _staged_paths(packet, context=context, deadline=deadline)
        elif git_sub == "commit":
            staged = _staged_paths(packet, context=context, deadline=deadline)
            if not staged:
                raise BrokerError(ADS_RUN_GIT_GUARD, "git commit refused: no allowed staged paths")
            effective_argv = _normalize_git_commit(argv)
        elif git_sub == "push":
            _guard_push_remote(packet, context=context, deadline=deadline)
            effective_argv = _normalize_git_push(argv, packet)
        _require_live_ownership(context)

    result = _exec(effective_argv, command_class, context=context, deadline=deadline)
    _require_success(result, "command stalled or timed out")
    _require_live_ownership(context)
    if command_class == lea.CLASS_VCS_WRITE and git_sub == "add" and int(result.rc) == 0:
        _staged_paths(packet, context=context, deadline=deadline)

    return {
        "ok": int(result.rc) == 0,
        "code": "ADS_RUN0" if int(result.rc) == 0 else "ADS_RUN1",
        "packet_id": packet.get("packet_id"),
        "assignment_generation": assignment.assignment_generation,
        "argv": effective_argv,
        "class": command_class,
        "reason": reason,
        "rc": int(result.rc),
        "classification": str(getattr(result, "classification", "")),
        "elapsed": float(getattr(result, "elapsed", 0.0) or 0.0),
        "output_tail": str(getattr(result, "output_tail", "") or ""),
        "terminal": False,
    }


def _read_payload(json_stdin: bool) -> dict[str, Any]:
    if not json_stdin:
        return {}
    try:
        payload = json.loads(sys.stdin.read() or "{}")
    except json.JSONDecodeError as exc:
        raise BrokerError(ADS_HOST_CONTEXT_INVALID, f"JSON stdin is invalid JSON: {exc}") from exc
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
    if operation == "run":
        return run_action(context, payload)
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
