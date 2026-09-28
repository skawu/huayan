"""Session-wide atomic ownership for one mutable Huayan workspace.

ADS Availability recovery (#2776 A1).

This module owns the ONE local writer-fence surface used by the Executor Host.
It deliberately carries no Task selection, queue, Claim, Result, Git lifecycle,
or process-liveness authority.  A fence record is a fail-closed ownership fact:
absence may be acquired atomically; presence is never stolen by timeout/PID/mtime.
"""
from __future__ import annotations

import datetime as _datetime
import json
import os
import re
import socket
import subprocess
import uuid
from dataclasses import dataclass
from pathlib import Path

FENCE_FILENAME = "huayan-local-execution-fence.json"
FENCE_SCHEMA = "huayan.local-execution-fence/v2"

WORKSPACE_OWNERSHIP_HELD = "WORKSPACE_OWNERSHIP_HELD"
WORKSPACE_OWNERSHIP_UNKNOWN = "WORKSPACE_OWNERSHIP_UNKNOWN"
WORKSPACE_OWNERSHIP_MISMATCH = "WORKSPACE_OWNERSHIP_MISMATCH"
WORKSPACE_OWNERSHIP_IO = "WORKSPACE_OWNERSHIP_IO"

_IDENTITY = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$")
_HEX32 = re.compile(r"^[0-9a-f]{32}$")


class WorkspaceOwnershipError(RuntimeError):
    """Stable fail-closed ownership error."""

    def __init__(self, code: str, detail: str) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class WorkspaceOwnership:
    schema: str
    repository_root: str
    writer_id: str
    workspace_id: str
    runtime_instance_id: str
    lease_id: str
    pid: int
    host: str
    acquired_at: str

    def as_dict(self) -> dict[str, object]:
        return {
            "schema": self.schema,
            "repository_root": self.repository_root,
            "writer_id": self.writer_id,
            "workspace_id": self.workspace_id,
            "runtime_instance_id": self.runtime_instance_id,
            "lease_id": self.lease_id,
            "pid": self.pid,
            "host": self.host,
            "acquired_at": self.acquired_at,
        }


def new_runtime_instance_id() -> str:
    """Return a fresh process/session identity; never Owner/Task supplied."""
    return uuid.uuid4().hex


def _canonical_root(repo: str | os.PathLike[str]) -> Path:
    try:
        return Path(repo).resolve(strict=True)
    except (OSError, RuntimeError) as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"repository root is unreadable: {exc}",
        ) from exc


def _git_dir(repo: Path) -> Path:
    # Normal checkout fast path.  Linked worktrees use a .git file and fall
    # through to Git's read-only plumbing so the one fence still lives in the
    # actual worktree git-dir rather than a guessed path.
    dotgit = repo / ".git"
    if dotgit.is_dir():
        return dotgit.resolve()
    try:
        proc = subprocess.run(
            ["git", "-C", str(repo), "rev-parse", "--absolute-git-dir"],
            check=False,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            timeout=5.0,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"workspace git-dir is unreadable: {exc}",
        ) from exc
    if proc.returncode != 0 or not (proc.stdout or "").strip():
        detail = (proc.stderr or proc.stdout or "git-dir unreadable").strip()
        raise WorkspaceOwnershipError(WORKSPACE_OWNERSHIP_UNKNOWN, detail)
    try:
        return Path(proc.stdout.strip()).resolve(strict=True)
    except (OSError, RuntimeError) as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"resolved git-dir is unreadable: {exc}",
        ) from exc


def ownership_path(repo: str | os.PathLike[str]) -> Path:
    return _git_dir(_canonical_root(repo)) / FENCE_FILENAME


def _identity(name: str, value: str) -> str:
    text = str(value or "").strip()
    if not _IDENTITY.fullmatch(text):
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"{name} must be a stable 1..128 character identity",
        )
    return text


def _hex32(name: str, value: str) -> str:
    text = str(value or "").strip().lower()
    if not _HEX32.fullmatch(text):
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"{name} must be a lowercase 32-hex identity",
        )
    return text


def _parse_record(data: object, *, expected_root: str) -> WorkspaceOwnership:
    if not isinstance(data, dict) or data.get("schema") != FENCE_SCHEMA:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership record schema is missing/unsupported",
        )
    root = str(data.get("repository_root") or "")
    if not root:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership record has no repository_root",
        )
    try:
        normalized_root = str(Path(root).resolve())
    except (OSError, RuntimeError) as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"workspace ownership repository_root is unreadable: {exc}",
        ) from exc
    if os.path.normcase(normalized_root) != os.path.normcase(expected_root):
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership record belongs to a different repository root",
        )
    pid = data.get("pid")
    if isinstance(pid, bool) or not isinstance(pid, int) or pid <= 0:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership record pid is malformed",
        )
    acquired_at = str(data.get("acquired_at") or "").strip()
    if not acquired_at:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership record acquired_at is missing",
        )
    return WorkspaceOwnership(
        schema=FENCE_SCHEMA,
        repository_root=normalized_root,
        writer_id=_identity("writer_id", str(data.get("writer_id") or "")),
        workspace_id=_identity("workspace_id", str(data.get("workspace_id") or "")),
        runtime_instance_id=_hex32(
            "runtime_instance_id", str(data.get("runtime_instance_id") or "")
        ),
        lease_id=_hex32("lease_id", str(data.get("lease_id") or "")),
        pid=pid,
        host=str(data.get("host") or ""),
        acquired_at=acquired_at,
    )


def read_ownership(repo: str | os.PathLike[str]) -> WorkspaceOwnership | None:
    root = _canonical_root(repo)
    path = _git_dir(root) / FENCE_FILENAME
    if not path.exists():
        return None
    try:
        text = path.read_text(encoding="utf-8", errors="strict")
        data = json.loads(text)
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            f"workspace ownership record is unreadable; preserve for recovery: {exc}",
        ) from exc
    return _parse_record(data, expected_root=str(root))


def _same_identity(
    record: WorkspaceOwnership,
    *,
    writer_id: str,
    workspace_id: str,
    runtime_instance_id: str,
    lease_id: str,
) -> bool:
    return (
        record.writer_id == writer_id
        and record.workspace_id == workspace_id
        and record.runtime_instance_id == runtime_instance_id
        and record.lease_id == lease_id
    )


def acquire_ownership(
    repo: str | os.PathLike[str],
    *,
    writer_id: str,
    workspace_id: str,
    runtime_instance_id: str,
    lease_id: str,
) -> WorkspaceOwnership:
    """Atomically acquire the one mutable-workspace Host ownership record.

    O_CREAT|O_EXCL is the arbitration primitive.  There is no read-then-write
    acquisition and no takeover path.  A present malformed record is preserved.
    """
    root = _canonical_root(repo)
    writer = _identity("writer_id", writer_id)
    workspace = _identity("workspace_id", workspace_id)
    runtime = _hex32("runtime_instance_id", runtime_instance_id)
    lease = _hex32("lease_id", lease_id)
    path = _git_dir(root) / FENCE_FILENAME
    record = WorkspaceOwnership(
        schema=FENCE_SCHEMA,
        repository_root=str(root),
        writer_id=writer,
        workspace_id=workspace,
        runtime_instance_id=runtime,
        lease_id=lease,
        pid=os.getpid(),
        host=socket.gethostname(),
        acquired_at=_datetime.datetime.now(_datetime.timezone.utc).isoformat(),
    )
    payload = (json.dumps(record.as_dict(), ensure_ascii=False, sort_keys=True)
               + "\n").encode("utf-8")
    flags = os.O_WRONLY | os.O_CREAT | os.O_EXCL
    if hasattr(os, "O_BINARY"):
        flags |= os.O_BINARY
    created = False
    fd: int | None = None
    try:
        fd = os.open(path, flags, 0o600)
        created = True
        view = memoryview(payload)
        while view:
            written = os.write(fd, view)
            if written <= 0:
                raise OSError("short write while publishing workspace ownership")
            view = view[written:]
        os.fsync(fd)
    except FileExistsError as exc:
        try:
            live = read_ownership(root)
        except WorkspaceOwnershipError:
            raise
        if live is None:  # race where another exact owner released after EEXIST
            raise WorkspaceOwnershipError(
                WORKSPACE_OWNERSHIP_HELD,
                "workspace ownership raced with another runtime; retry is not automatic",
            ) from exc
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_HELD,
            "workspace is already owned by "
            f"runtime={live.runtime_instance_id[:12]}… "
            f"lease={live.lease_id[:12]}…; no silent takeover",
        ) from exc
    except OSError as exc:
        if created:
            try:
                os.unlink(path)
            except OSError:
                pass
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_IO,
            f"workspace ownership publication failed: {exc}",
        ) from exc
    finally:
        if fd is not None:
            try:
                os.close(fd)
            except OSError:
                pass

    try:
        live = read_ownership(root)
    except WorkspaceOwnershipError:
        # This invocation created the file and failed its own exact readback.
        # It may roll back only that just-created artifact before returning.
        try:
            os.unlink(path)
        except OSError:
            pass
        raise
    if live is None or not _same_identity(
        live,
        writer_id=writer,
        workspace_id=workspace,
        runtime_instance_id=runtime,
        lease_id=lease,
    ):
        try:
            os.unlink(path)
        except OSError:
            pass
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_UNKNOWN,
            "workspace ownership exact readback mismatch",
        )
    return live


def require_ownership(
    repo: str | os.PathLike[str],
    *,
    writer_id: str,
    workspace_id: str,
    runtime_instance_id: str,
    lease_id: str,
) -> WorkspaceOwnership:
    writer = _identity("writer_id", writer_id)
    workspace = _identity("workspace_id", workspace_id)
    runtime = _hex32("runtime_instance_id", runtime_instance_id)
    lease = _hex32("lease_id", lease_id)
    live = read_ownership(repo)
    if live is None:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_MISMATCH,
            "no workspace Host ownership is active",
        )
    if not _same_identity(
        live,
        writer_id=writer,
        workspace_id=workspace,
        runtime_instance_id=runtime,
        lease_id=lease,
    ):
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_MISMATCH,
            "workspace Host ownership identity mismatch; foreign runtime preserved",
        )
    return live


def release_ownership(
    repo: str | os.PathLike[str],
    *,
    writer_id: str,
    workspace_id: str,
    runtime_instance_id: str,
    lease_id: str,
) -> None:
    """Release only exact-own ownership.  Foreign/malformed state is preserved."""
    live = require_ownership(
        repo,
        writer_id=writer_id,
        workspace_id=workspace_id,
        runtime_instance_id=runtime_instance_id,
        lease_id=lease_id,
    )
    path = ownership_path(repo)
    # Re-read immediately before unlink so a replaced/malformed record is never
    # deleted based on a stale in-memory observation.
    current = read_ownership(repo)
    if current is None or current != live:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_MISMATCH,
            "workspace ownership changed before exact-own release; preserve it",
        )
    try:
        path.unlink()
    except OSError as exc:
        raise WorkspaceOwnershipError(
            WORKSPACE_OWNERSHIP_IO,
            f"exact-own workspace ownership release failed: {exc}",
        ) from exc
