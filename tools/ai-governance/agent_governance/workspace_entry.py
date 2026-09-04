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
        "canonical_binding": canonical_binding,
    }
    blob = json.dumps(canon, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return "sha256:" + hashlib.sha256(blob.encode("utf-8")).hexdigest()[:24]


def _block(code: str, reason: str, evidence: dict[str, Any]) -> dict[str, Any]:
    return {"ok": False, "code": code, "reason": reason, "evidence": evidence}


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
