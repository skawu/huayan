"""Unified Workspace / Branch Entry Gate (TD14-WBS07-01, Issue #2333).

Fail-closed machine gate that must run BEFORE the first repository tracked
mutation of any task. Both Explicit Task Mode and Self-discovery Mode consume
the SAME rule through the single Runtime Action Gate dispatch (no second
checker framework, no second workspace DB).

Frozen semantics implemented here (Issue #2333):

* A. Entry first, before material write — repo identity / top-level root,
  fresh remote actual base head, workspace identity, current branch,
  branch<->task binding, ``git status`` classification, concurrent-task
  occupancy evidence, stale-base detection — all mechanically collected;
  any unreadable fact fails closed (never inferred).
* B. Workspace model (#2272 frozen) — PRIMARY_MODE by default; an explicit
  ``isolation_reason`` selects EXTERNAL_WORKTREE_MODE; a repo-internal
  nested worktree is always forbidden.
* C. Wrong branch must block before write — main/default branch on a
  pre-write phase, foreign active PR/task branches, unattributable dirty
  state, stale base, unreachable canonical branch: all BLOCK.

Stable gate codes (151..158 band reserved for this gate; never reused):

* GATE151 -- repo/workspace identity unreadable (not a git repo, ambiguous)
* GATE152 -- tracked write attempted while still on the default branch
* GATE153 -- current branch belongs to ANOTHER active Issue/PR/Work Goal
* GATE154 -- unattributable dirty workspace state (tracked or untracked)
* GATE155 -- task base is stale vs the FRESH remote main (re-anchor needed)
* GATE156 -- repo-internal nested worktree detected (forbidden)
* GATE157 -- ANOTHER active task identity occupies this workspace/branch
* GATE158 -- canonical task branch unreachable / no trustworthy binding
"""
from __future__ import annotations

import datetime
import hashlib
import json
import os
import subprocess
from dataclasses import dataclass, field
from typing import Any, Sequence

# ---------------------------------------------------------------------------
# Stable codes, modes and phases (fail-closed vocabulary).
# ---------------------------------------------------------------------------
GATE_OK = "GATE0"
GATE151 = "GATE151"
GATE152 = "GATE152"
GATE153 = "GATE153"
GATE154 = "GATE154"
GATE155 = "GATE155"
GATE156 = "GATE156"
GATE157 = "GATE157"
GATE158 = "GATE158"

WS_MODE_PRIMARY = "primary"
WS_MODE_EXTERNAL_WORKTREE = "external-worktree"
WS_MODES = frozenset({WS_MODE_PRIMARY, WS_MODE_EXTERNAL_WORKTREE})

WS_PHASE_PLAN = "plan"
WS_PHASE_PRE_WRITE = "pre-write"
WS_PHASES = frozenset({WS_PHASE_PLAN, WS_PHASE_PRE_WRITE})

DETACHED_HEAD = "HEAD"

# Executor readiness is a separate, read-only projection from the write-entry
# gate. A normal developer checkout may be a healthy Git repository while
# being unavailable for ADS execution; never describe that state as recovery
# authority or repository corruption.
EXECUTOR_WORKSPACE_READY = "EXECUTOR_WORKSPACE_READY"
EXECUTOR_CAPACITY_UNAVAILABLE = "EXECUTOR_CAPACITY_UNAVAILABLE"
WORKSPACE_DIRTY = "WORKSPACE_DIRTY"
INCOMPLETE_GIT_OPERATION = "INCOMPLETE_GIT_OPERATION"
CONTROL_PLANE_BASELINE_MISMATCH = "CONTROL_PLANE_BASELINE_MISMATCH"
EXECUTOR_IDENTITY_ABSENT = "EXECUTOR_IDENTITY_ABSENT"
PROVISIONING_SURFACE_ABSENT = "PROVISIONING_SURFACE_ABSENT"


class WorkspaceEntryCollectError(Exception):
    """Raised when mechanical workspace fact collection itself fails.

    Fail-closed: the caller must never synthesize facts after this error —
    surface it as GATE151 / GATE155 according to what could not be read.
    """


@dataclass(frozen=True)
class WorkspaceFacts:
    """Mechanically collected workspace facts (NEVER self-reported).

    All fields are raw observations; every decision below is a pure function
    over these facts so tests can inject them deterministically.
    """

    repo_root: str
    current_branch: str
    detached_head: bool
    tracked_dirty: tuple[str, ...]
    untracked: tuple[str, ...]
    remote_main_sha: str | None
    main_is_ancestor_of_head: bool | None
    nested_worktree_paths: tuple[str, ...] = ()
    # #2333 B2: current HEAD SHA so the freshness fingerprint also reacts to
    # new commits landing on the task branch between receipt and write.
    head_sha: str | None = None
    # Names only; never expose local marker paths in public evidence.
    git_operation_markers: tuple[str, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "repo_root": self.repo_root,
            "current_branch": self.current_branch,
            "detached_head": self.detached_head,
            "tracked_dirty_count": len(self.tracked_dirty),
            "untracked_count": len(self.untracked),
            "remote_main_sha": self.remote_main_sha,
            "main_is_ancestor_of_head": self.main_is_ancestor_of_head,
            "nested_worktree_paths": list(self.nested_worktree_paths),
            "head_sha": self.head_sha,
            "git_operation_markers": list(self.git_operation_markers),
        }


def _norm(path: str) -> str:
    return os.path.normcase(os.path.abspath(path))


def _run_git(args: Sequence[str], *, timeout: float = 30.0) -> subprocess.CompletedProcess:
    try:
        proc = subprocess.run(
            ["git"] + list(args),
            capture_output=True, text=True, encoding="utf-8",
            errors="replace", timeout=timeout,
        )
    except (OSError, subprocess.TimeoutExpired) as exc:
        raise WorkspaceEntryCollectError(f"git {' '.join(args[:3])} failed: {exc}") from exc
    return proc


def collect_workspace_facts(
    repo_root: str,
    *,
    remote: str = "origin",
    default_branch: str = "main",
    remote_main_sha: str | None = None,
    timeout: float = 30.0,
) -> WorkspaceFacts:
    """Collect live workspace facts mechanically. Never synthesizes values.

    ``remote_main_sha`` lets a caller inject a freshly read remote base SHA
    (e.g. already fetched once by the Self-discovery resolver). When absent it
    is read live via ``git ls-remote``; failure raises (fail-closed).
    """
    probe = _run_git(["-C", repo_root, "rev-parse", "--show-toplevel"], timeout=timeout)
    if probe.returncode != 0:
        raise WorkspaceEntryCollectError(
            f"not a git repository / unreadable identity: {probe.stderr.strip()}")
    top_level = probe.stdout.strip().splitlines()[-1].strip()

    br = _run_git(["-C", top_level, "rev-parse", "--abbrev-ref", "HEAD"], timeout=timeout)
    if br.returncode != 0:
        raise WorkspaceEntryCollectError(f"cannot read current branch: {br.stderr.strip()}")
    current_branch = br.stdout.strip()
    detached = current_branch == DETACHED_HEAD

    hd = _run_git(["-C", top_level, "rev-parse", "HEAD"], timeout=timeout)
    head_sha: str | None = None
    if hd.returncode == 0:
        candidate = hd.stdout.strip()
        if candidate:
            head_sha = candidate
    # An unborn branch (fresh repo, no commits) keeps head_sha None; the stale
    # base containment check below will fail closed in that situation anyway.

    st = _run_git(["-C", top_level, "status", "--porcelain=v1", "-uall"], timeout=timeout)
    if st.returncode != 0:
        raise WorkspaceEntryCollectError(f"cannot classify git status: {st.stderr.strip()}")
    tracked_dirty: list[str] = []
    untracked: list[str] = []
    for line in st.stdout.splitlines():
        if not line.strip():
            continue
        if line.startswith("??"):
            untracked.append(line[3:].strip())
        else:
            tracked_dirty.append(line)

    git_operation_markers: list[str] = []
    for marker in ("REBASE_HEAD", "MERGE_HEAD", "CHERRY_PICK_HEAD",
                   "REVERT_HEAD", "sequencer", "rebase-merge",
                   "rebase-apply", "index.lock"):
        marker_probe = _run_git(
            ["-C", top_level, "rev-parse", "--git-path", marker],
            timeout=timeout)
        if marker_probe.returncode != 0:
            raise WorkspaceEntryCollectError(
                f"cannot inspect git operation marker {marker!r}: "
                f"{marker_probe.stderr.strip()}")
        marker_path = marker_probe.stdout.strip()
        if not os.path.isabs(marker_path):
            marker_path = os.path.join(top_level, marker_path)
        if os.path.exists(marker_path):
            git_operation_markers.append(marker)

    nested: list[str] = []
    wt = _run_git(["-C", top_level, "worktree", "list", "--porcelain"], timeout=timeout)
    if wt.returncode == 0:
        main_root_norm = _norm(top_level)
        paths = [
            ln[len("worktree "):].strip()
            for ln in wt.stdout.splitlines()
            if ln.startswith("worktree ")
        ]
        for candidate in paths[1:]:
            cand_norm = _norm(candidate)
            inside_repo = cand_norm == main_root_norm or cand_norm.startswith(
                main_root_norm + os.sep)
            if not inside_repo:
                continue
            linked = _run_git(
                ["-C", candidate, "rev-parse", "--show-toplevel"], timeout=timeout)
            if linked.returncode == 0:
                nested.append(candidate)
            else:
                nested.append(candidate)

    fresh_sha = remote_main_sha
    if not fresh_sha:
        ls = _run_git(["-C", top_level, "ls-remote", remote, default_branch],
                      timeout=timeout)
        if ls.returncode != 0:
            raise WorkspaceEntryCollectError(
                f"cannot read fresh remote {remote}/{default_branch} head: "
                f"{ls.stderr.strip()}")
        tokens = ls.stdout.split()
        sha = tokens[0] if tokens else ""
        if len(sha) < 7 or not all(c in "0123456789abcdefABCDEF" for c in sha):
            raise WorkspaceEntryCollectError("unreadable remote main SHA")
        fresh_sha = sha

    ancestor = _run_git(
        ["-C", top_level, "merge-base", "--is-ancestor", fresh_sha, "HEAD"],
        timeout=timeout)
    if ancestor.returncode == 0:
        main_is_ancestor = True
    elif ancestor.returncode == 1:
        main_is_ancestor = False
    else:
        main_is_ancestor = None  # undetermined (e.g. unborn/detached edge) -> BLOCK

    return WorkspaceFacts(
        repo_root=top_level,
        current_branch=current_branch,
        detached_head=detached,
        tracked_dirty=tuple(tracked_dirty),
        untracked=tuple(untracked),
        remote_main_sha=fresh_sha,
        main_is_ancestor_of_head=main_is_ancestor,
        nested_worktree_paths=tuple(nested),
        head_sha=head_sha,
        git_operation_markers=tuple(git_operation_markers),
    )


def compute_workspace_facts_fingerprint(
    facts: WorkspaceFacts | None,
    *,
    canonical_binding: str | None = None,
) -> str | None:
    """Deterministic fingerprint of the mechanically collected workspace (#2333 B2).

    Covers at least: repo/workspace identity, current branch, current HEAD,
    fresh remote main SHA, tracked/untracked/nested-worktree state, base
    containment, and the canonical task-branch binding. ``None`` (no facts or
    an unbound scene) is itself representable so a partially collected scene
    can never be confused with a bound one.

    This value participates in Trusted Receipt / request freshness: an ALLOW
    receipt issued for one mechanical scene is rejected after the scene changes
    (branch switch, new dirty file, base movement, rebinding).
    """
    if facts is None:
        return None
    canon = {
        "repo_root": facts.repo_root,
        "current_branch": facts.current_branch,
        "detached_head": facts.detached_head,
        "tracked_dirty": list(facts.tracked_dirty),
        "untracked": list(facts.untracked),
        "remote_main_sha": facts.remote_main_sha,
        "main_is_ancestor_of_head": facts.main_is_ancestor_of_head,
        "nested_worktree_paths": list(facts.nested_worktree_paths),
        "head_sha": facts.head_sha,
        "git_operation_markers": list(facts.git_operation_markers),
        "canonical_binding": canonical_binding,
    }
    blob = json.dumps(canon, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return "sha256:" + hashlib.sha256(blob.encode("utf-8")).hexdigest()[:24]


def _block(code: str, reason: str, evidence: dict[str, Any]) -> dict[str, Any]:
    return {"ok": False, "code": code, "reason": reason, "evidence": evidence}


def evaluate_executor_readiness(
    facts: WorkspaceFacts | None,
    *,
    identity_valid: bool,
    provisioning_surface_available: bool,
    idle_branch: str = "main",
) -> dict[str, Any]:
    """Classify executor capacity without authorizing any mutation.

    ``repository_health`` answers whether Git facts were readable. It is
    intentionally independent from ``executor_readiness``: a healthy,
    developer-owned branch with an intentional dirty change is unavailable
    capacity, not a corrupt repository and not a recovery instruction.
    """
    if facts is None or not facts.repo_root:
        return {
            "ok": False,
            "code": EXECUTOR_CAPACITY_UNAVAILABLE,
            "repository_health": "UNREADABLE",
            "executor_readiness": "UNAVAILABLE",
            "reasons": ["WORKSPACE_FACTS_UNAVAILABLE"],
            "safe_action": "PRESERVE_AND_REPORT",
        }

    reasons: list[str] = []
    if facts.tracked_dirty or facts.untracked:
        reasons.append(WORKSPACE_DIRTY)
    if facts.git_operation_markers:
        reasons.append(INCOMPLETE_GIT_OPERATION)
    if (facts.current_branch != idle_branch or
            facts.main_is_ancestor_of_head is not True):
        reasons.append(CONTROL_PLANE_BASELINE_MISMATCH)
    if not identity_valid:
        reasons.append(EXECUTOR_IDENTITY_ABSENT)
    if not provisioning_surface_available:
        reasons.append(PROVISIONING_SURFACE_ABSENT)

    if reasons:
        return {
            "ok": False,
            "code": EXECUTOR_CAPACITY_UNAVAILABLE,
            "repository_health": "USABLE",
            "executor_readiness": "UNAVAILABLE",
            "reasons": reasons,
            "safe_action": "PRESERVE_AND_REPORT",
        }
    return {
        "ok": True,
        "code": EXECUTOR_WORKSPACE_READY,
        "repository_health": "USABLE",
        "executor_readiness": "AVAILABLE",
        "reasons": [],
        "safe_action": "CLAIM_MAY_BE_REQUESTED",
    }


def evaluate_workspace_entry(
    facts: WorkspaceFacts | None,
    *,
    phase: str,
    mode: str = WS_MODE_PRIMARY,
    canonical_branch: str | None = None,
    isolation_reason: str | None = None,
    default_branch: str = "main",
    other_open_pr_head_branches: Sequence[str] = (),
    other_active_task_branches: Sequence[str] = (),
) -> dict[str, Any]:
    """Pure fail-closed decision over injected facts (acceptance matrix 1..10).

    Returns a ``GateDecision.as_dict()``-shaped mapping so the Runtime Action
    Gate can adopt it without importing cycles.
    """
    def _ev(extra: dict[str, Any] | None = None) -> dict[str, Any]:
        ev: dict[str, Any] = {
            "phase": phase, "mode": mode,
            "canonical_branch": canonical_branch,
        }
        if facts is not None:
            ev["facts"] = facts.as_dict()
        if extra:
            ev.update(extra)
        return ev

    if facts is None or not facts.repo_root:
        return _block(GATE151,
                      "enter-task has no mechanically collected workspace facts; "
                      "refusing to self-report (fail-closed)", {})

    if phase not in WS_PHASES or mode not in WS_MODES:
        return _block(GATE151,
                      f"invalid phase/mode ({phase!r}, {mode!r}); ambiguous entry is blocked",
                      {})
    if facts.nested_worktree_paths:
        return _block(GATE156,
                      "repo-internal nested worktree detected (forbidden by #2272/#2278)",
                      {"paths": list(facts.nested_worktree_paths)[:20]})

    if mode == WS_MODE_EXTERNAL_WORKTREE and not (isolation_reason or "").strip():
        return _block(GATE154,
                      "external-worktree entry requires an explicit isolation_reason "
                      "(unknown user state is never silently ignored)",
                      {"reason": None})

    if facts.tracked_dirty or facts.untracked:
        sample = list(facts.tracked_dirty[:10]) + list(facts.untracked[:10])
        return _block(GATE154,
                      "workspace carries unattributable dirty state; old/new tasks "
                      "must not share one workspace (no broad-directory exemption)",
                      {"sample": sample,
                       "tracked_dirty_count": len(facts.tracked_dirty),
                       "untracked_count": len(facts.untracked)})

    if facts.main_is_ancestor_of_head is not True:
        return _block(GATE155,
                      "cannot prove the task sits on top of the FRESH remote main "
                      "head (stale base); re-anchor before first tracked write",
                      {"remote_main_sha": facts.remote_main_sha})

    if facts.current_branch == DETACHED_HEAD:
        return _block(GATE158,
                      "detached HEAD cannot be bound to the task identity; "
                      "checkout the canonical task branch before entry",
                      {"current_branch": DETACHED_HEAD})


    if facts.current_branch == default_branch:
        if phase == WS_PHASE_PRE_WRITE:
            return _block(GATE152,
                          "first tracked write attempted while still on the default "
                          f"branch {default_branch!r}; create and switch to the "
                          "canonical task branch before writing",
                          {})
        return {
            "ok": True, "code": GATE_OK,
            "reason": "entry plan ok: clean fresh-base default checkout; "
                      "create-and-switch-to-canonical-task-branch BEFORE first "
                      "tracked write",
            "evidence": {
                **_ev(),
                "required_action":
                    "create-and-switch-to-canonical-task-branch-before-first-tracked-write",
            },
        }

    if facts.current_branch in set(other_open_pr_head_branches):
        return _block(GATE153,
                      "current branch is the head of an open PR of ANOTHER active "
                      "Issue/Work Goal (wrong workspace for this task)",
                      {"current_branch": facts.current_branch})

    if facts.current_branch in set(other_active_task_branches):
        return _block(GATE157,
                      "another active task identity occupies this workspace/branch "
                      "(two identities must never share one workspace)",
                      {"current_branch": facts.current_branch})

    if canonical_branch is None:
        return _block(GATE158,
                      "no canonical task-branch binding resolved for this Issue; "
                      "entry on the current branch would authorize invisible scope",
                      {"current_branch": facts.current_branch})

    if facts.current_branch != canonical_branch:
        if phase == WS_PHASE_PRE_WRITE:
            return _block(GATE158,
                          "first tracked write must happen ON the canonical task "
                          "branch; current branch does not match and switching is "
                          "part of the entry step",
                          {"current_branch": facts.current_branch,
                           "canonical_branch": canonical_branch})
        return {
            "ok": True, "code": GATE_OK,
            "reason": "entry plan ok: clean reusable state; switch to the "
                      "canonical task branch (existing one is recovered, not recreated)",
            "evidence": {
                **_ev({"required_action": "switch-to-canonical-task-branch"}),
            },
        }

    return {
        "ok": True, "code": GATE_OK,
        "reason": ("task entry ALLOW: correct repo, clean isolated workspace, "
                   "fresh remote base, canonical task branch checked out"),
        "evidence": {**_ev(), "resume_or_reuse": True},
    }


# ---------------------------------------------------------------------------
# #2770 V4-R2 packet-007: workspace-bound LOCAL EXECUTOR IDENTITY.
#
# One-time local capability/config, deliberately NOT canonical lifecycle
# Authority and NOT a second registry: it lives in this physical workspace's
# Git metadata directory (``git rev-parse --git-path``), never in tracked task
# source, never in the Store, and never carries lease/generation.  Its only job
# is to let a fresh process recover the stable executor identity
# (``writer_id + workspace_id``) without Human/chat/session relay, while
# mechanically rejecting a copy/replay into another physical workspace or
# repository.
# ---------------------------------------------------------------------------
IDENTITY_FILENAME = "huayan-local-executor-identity.json"
IDENTITY_SCHEMA = "huayan.local-executor-identity/v1"

EXECUTOR_IDENTITY_UNPROVISIONED = "EXECUTOR_IDENTITY_UNPROVISIONED"
EXECUTOR_IDENTITY_INVALID = "EXECUTOR_IDENTITY_INVALID"
EXECUTOR_IDENTITY_MISMATCH = "EXECUTOR_IDENTITY_MISMATCH"


class ExecutorIdentityError(RuntimeError):
    """Fail-closed local executor-identity outcome carrying a stable code."""

    def __init__(self, code: str, detail: str = "") -> None:
        super().__init__(detail or code)
        self.code = code
        self.detail = detail


@dataclass(frozen=True)
class LocalExecutorIdentity:
    """Stable local executor identity bound to ONE physical workspace."""

    writer_id: str
    workspace_id: str
    repository: str
    repo_root: str
    git_dir: str
    git_common_dir: str
    provisioned_at: str

    def as_dict(self) -> dict[str, Any]:
        return {
            "writer_id": self.writer_id,
            "workspace_id": self.workspace_id,
            "repository": self.repository,
            "repo_root": self.repo_root,
            "git_dir": self.git_dir,
            "git_common_dir": self.git_common_dir,
            "provisioned_at": self.provisioned_at,
        }

    def argv(self) -> list[str]:
        """Bounded discovery flags: stable identity only (never lease)."""
        return ["--writer-id", self.writer_id,
                "--workspace-id", self.workspace_id]


def _git_text(repo: str | os.PathLike[str], *args: str) -> str:
    proc = _run_git(["-C", str(repo), *args])
    if proc.returncode != 0:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            f"git {' '.join(args)} failed: "
            f"{(proc.stderr or proc.stdout or '').strip()[:200]}")
    return (proc.stdout or "").strip()


def _repository_slug(repo: str | os.PathLike[str]) -> str:
    """``owner/name`` of the canonical origin, or ``""`` when unresolvable."""
    try:
        text = _git_text(repo, "remote", "get-url", "origin")
    except ExecutorIdentityError:
        return ""
    text = text.removesuffix(".git")
    head = text.split("/", 1)[0]
    if ":" in head:
        text = text.split(":", 1)[1]
    parts = [part for part in text.split("/") if part]
    if len(parts) < 2:
        return ""
    return f"{parts[-2]}/{parts[-1]}"


def _identity_binding(repo: str | os.PathLike[str]) -> dict[str, str]:
    """Mechanically resolved facts that bind identity to THIS physical workspace.

    ``git_dir``/``git_common_dir`` are per-worktree Git metadata locations, so a
    receipt copied into another clone (or another worktree of the same clone)
    can never keep validating here.
    """
    root = os.path.realpath(str(repo))
    git_dir = _git_text(repo, "rev-parse", "--absolute-git-dir")
    common = _git_text(repo, "rev-parse", "--git-common-dir")
    if not os.path.isabs(common):
        common = os.path.join(root, common)
    return {
        "repository": _repository_slug(repo),
        "repo_root": _norm(root),
        "git_dir": _norm(os.path.realpath(git_dir)),
        "git_common_dir": _norm(os.path.realpath(common)),
    }


def identity_path(repo: str | os.PathLike[str]) -> str:
    """Git-metadata path of the local identity receipt for this workspace."""
    try:
        raw = _git_text(repo, "rev-parse", "--git-path", IDENTITY_FILENAME)
    except ExecutorIdentityError:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID, "workspace is not a git checkout") from None
    if not os.path.isabs(raw):
        raw = os.path.join(os.path.realpath(str(repo)), raw)
    return raw


def read_executor_identity(
    repo: str | os.PathLike[str],
) -> LocalExecutorIdentity | None:
    """Return the provisioned identity, or ``None`` when none is present.

    A receipt that exists but is unreadable / off-schema fails closed as
    ``EXECUTOR_IDENTITY_INVALID`` instead of being treated as unprovisioned.
    """
    path = identity_path(repo)
    if not os.path.isfile(path):
        return None
    try:
        with open(path, "r", encoding="utf-8") as handle:
            record = json.load(handle)
    except (OSError, json.JSONDecodeError) as exc:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            f"local executor identity is unreadable ({exc})") from exc
    if not isinstance(record, dict) or record.get("schema") != IDENTITY_SCHEMA:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            "local executor identity does not carry the canonical schema")
    fields = ("writer_id", "workspace_id", "repository", "repo_root",
              "git_dir", "git_common_dir", "provisioned_at")
    values: dict[str, str] = {}
    for name in fields:
        value = record.get(name)
        if not isinstance(value, str) or not value.strip():
            raise ExecutorIdentityError(
                EXECUTOR_IDENTITY_INVALID,
                f"local executor identity field {name!r} is missing")
        values[name] = value.strip()
    return LocalExecutorIdentity(**values)


def validate_executor_identity(
    repo: str | os.PathLike[str],
) -> LocalExecutorIdentity:
    """Recover the receipt for THIS physical workspace or fail closed.

    Distinct outcomes: unprovisioned (no receipt), invalid (unreadable /
    off-schema) and mismatch (a receipt that belongs to another physical
    workspace or repository, i.e. a copied/replayed capability artifact).
    """
    identity = read_executor_identity(repo)
    if identity is None:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_UNPROVISIONED,
            "no local executor identity is provisioned for this workspace")
    binding = _identity_binding(repo)
    if not binding["repository"]:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_MISMATCH,
            "canonical origin is unresolvable; local identity cannot be bound")
    mismatched: list[str] = []
    if identity.repository != binding["repository"]:
        mismatched.append("repository")
    for name in ("repo_root", "git_dir", "git_common_dir"):
        if _norm(identity.as_dict()[name]) != binding[name]:
            mismatched.append(name)
    if mismatched:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_MISMATCH,
            "local executor identity belongs to another physical "
            f"workspace/repository ({', '.join(sorted(mismatched))})")
    return identity


def provision_executor_identity(
    repo: str | os.PathLike[str],
    *,
    writer_id: str,
    workspace_id: str,
    replace: bool = False,
) -> LocalExecutorIdentity:
    """Explicitly bind a stable executor identity to this physical workspace.

    This is bounded Owner-authorized setup: it requires explicit identity values,
    refuses to silently overwrite an existing receipt, never writes lease or
    generation, and re-reads its own result so a partial write cannot be
    mistaken for a provisioned capability.
    """
    writer = str(writer_id or "").strip()
    workspace = str(workspace_id or "").strip()
    if not writer or not workspace:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            "provisioning requires an explicit writer_id and workspace_id")
    path = identity_path(repo)
    if os.path.isfile(path) and not replace:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            "this workspace already carries a local executor identity; "
            "re-provisioning is an explicit replace")
    binding = _identity_binding(repo)
    if not binding["repository"]:
        raise ExecutorIdentityError(
            EXECUTOR_IDENTITY_INVALID,
            "canonical origin is unresolvable; refusing to provision identity")
    record = {
        "schema": IDENTITY_SCHEMA,
        "writer_id": writer,
        "workspace_id": workspace,
        **binding,
        "provisioned_at": datetime.datetime.now(
            datetime.timezone.utc).replace(microsecond=0).isoformat(),
    }
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(record, handle, ensure_ascii=False, indent=2, sort_keys=True)
        handle.write("\n")
    return validate_executor_identity(repo)
