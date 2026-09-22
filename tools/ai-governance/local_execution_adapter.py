#!/usr/bin/env python3
"""Canonical Local Execution Adapter for the Owner-centric ADS (#2688 R3).

This module is the ONE ordinary Local-Agent execution-control adapter.  It is
deliberately *not* a task queue, scheduler, Claim/Result actor, Owner
replacement, recovery path or second task database.

Frozen responsibilities (Owner packet ``R3-OWNER-LOCAL-ADAPTER-001``):

1. resolve exactly ONE Owner-prepared Local Execution Packet from the canonical
   PR/body marker; missing or ambiguous => ``NO_LOCAL_EXECUTION_PACKET`` with
   zero mutation;
2. validate repository, branch, starting remote head and accepted
   control-plane freshness through the maintained ``control_plane_guard``;
   candidate-branch governance files are never runtime Authority;
3. hold a local-only writer fence under ``.git/`` (untracked, never canonical
   task state, never a Claim DB): one mutable workspace permits exactly one
   writer token, a second independent token fails *before* mutation, release
   requires the issuing token, and an unknown/stale fence is an Owner action
   with no silent steal;
4. classify every command (``READ | EDIT | BUILD_TEST | VCS_READ |
   VCS_WRITE``) and deny forbidden mutation / temporary-helper forms *before*
   any child is started;
5. execute allowed children through the maintained observable runner
   (``START / PROGRESS / DONE|FAIL`` plus a wall deadline) without weakening the
   frozen ``<3s`` control-plane no-progress predicate;
6. re-run the stage guards at ``entry``, ``pre-write`` and ``pre-push``;
7. close the packet terminal state (HR-05 bounded correction): a successful
   packet-authorized push with ``stop_after_push`` releases the writer fence
   *inside the same invocation*, and a packet whose branch has advanced past its
   starting head is ``PACKET_CONSUMED`` — zero child execution and zero mutation
   — with only the deterministic fence release and the carrier evidence return
   still permitted;
8. fail closed on any non-fast-forward / rewound / unreadable branch movement
   (never mistaken for a benign terminal state).

Deliberately out of scope: Global Ready Queue scan, Claim, Result, Owner
recovery/merge, polling/scheduler/daemon, fixed Agent count or lane, worktree/
clone/stash isolation and any second store.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import uuid
from pathlib import Path

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import observable_process as obs  # noqa: E402

# --- stable machine codes (append-only evidence surface) ---------------------
NO_LOCAL_EXECUTION_PACKET = "NO_LOCAL_EXECUTION_PACKET"
PACKET_INVALID = "PACKET_INVALID"
PACKET_REPO_MISMATCH = "PACKET_REPO_MISMATCH"
PACKET_BRANCH_MISMATCH = "PACKET_BRANCH_MISMATCH"
PACKET_HEAD_MISMATCH = "PACKET_HEAD_MISMATCH"
PACKET_NOT_ASSIGNED = "PACKET_NOT_ASSIGNED"
CONTROL_PLANE_STALE = "CONTROL_PLANE_STALE"
WORKSPACE_FENCE_HELD = "WORKSPACE_FENCE_HELD"
WORKSPACE_FENCE_UNKNOWN = "WORKSPACE_FENCE_UNKNOWN"
COMMAND_DENIED = "COMMAND_DENIED"
CHILD_HARD_STOP = "CHILD_STALLED_OR_TIMED_OUT"
#: Terminal state of a packet whose authorized push has already landed
#: (``stop_after_push``).  A consumed packet authorizes NO child and NO
#: mutation; only the terminal cleanup / evidence return survive.
PACKET_CONSUMED = "PACKET_CONSUMED"
EVIDENCE_RETURN_FAILED = "EVIDENCE_RETURN_FAILED"
#: #2770 packet-007 local executor-identity outcomes (distinct from NO_PACKET).
EXECUTOR_IDENTITY_UNPROVISIONED = "EXECUTOR_IDENTITY_UNPROVISIONED"
EXECUTOR_IDENTITY_INVALID = "EXECUTOR_IDENTITY_INVALID"
EXECUTOR_IDENTITY_MISMATCH = "EXECUTOR_IDENTITY_MISMATCH"
EXECUTOR_IDENTITY_PROVISIONED = "EXECUTOR_IDENTITY_PROVISIONED"
#: #2926 §8.2: a NON_SOURCE_VALIDATION packet can never obtain tracked
#: source/ref mutation authority, under any stage/fence combination.
NON_SOURCE_MUTATION_FORBIDDEN = "NON_SOURCE_MUTATION_FORBIDDEN"
#: #2926 stable code: the exact ``truth_ref@truth_head`` runtime binding could not
#: be proven - stale, wrong or unreadable local/remote truth fails closed.
NON_SOURCE_TRUTH_MISMATCH = "NON_SOURCE_TRUTH_MISMATCH"
#: #2928 stable code: the exact packet checkout could not be materialized from a
#: clean idle state (dirty tree/index, in-progress Git operation, foreign writer
#: fence, wrong branch/head, wrong truth, arbitrary ref).  Nothing is invented;
#: the entry fails closed before any child.
MATERIALIZATION_REFUSED = "MATERIALIZATION_REFUSED"

EXIT_NO_PACKET = 20
EXIT_PACKET_INVALID = 21
EXIT_MISMATCH = 22
EXIT_CONTROL_PLANE_STALE = 23
EXIT_FENCE_HELD = 24
EXIT_FENCE_UNKNOWN = 25
EXIT_COMMAND_DENIED = 26
EXIT_CHILD_HARD_STOP = 27
EXIT_PACKET_CONSUMED = 28
EXIT_EVIDENCE_RETURN_FAILED = 29
EXIT_PACKET_NOT_ASSIGNED = 30
# #2770 V4-R2 packet-003: executor-specific assignment readback outcomes are
# kept distinct from "no packet", so an unreadable or ambiguous assignment can
# never masquerade as an empty task pool.
EXIT_ASSIGNMENT_READBACK_UNAVAILABLE = 31
EXIT_ASSIGNMENT_AMBIGUOUS = 32
EXIT_ASSIGNMENT_GENERATION_STALE = 33
# #2770 V4-R2 packet-007: local executor-identity provisioning outcomes.  A
# missing local identity is NEVER reported as NO_TASK / NO_PACKET, and a copied
# or replayed capability artifact is never silently accepted.
EXIT_EXECUTOR_IDENTITY_UNPROVISIONED = 34
EXIT_EXECUTOR_IDENTITY_INVALID = 35
EXIT_EXECUTOR_IDENTITY_MISMATCH = 36
# #2926: a NON_SOURCE_VALIDATION packet that tries to reach source/ref mutation
# authority stops with its own stable code.
EXIT_NON_SOURCE_MUTATION_FORBIDDEN = 37
# #2926: an unprovable NON_SOURCE truth binding stops before any child.
EXIT_NON_SOURCE_TRUTH_MISMATCH = 38
# #2928: an unsafe/impossible exact-checkout materialization stops before any child.
EXIT_MATERIALIZATION_REFUSED = 39

_CODE_EXITS = {
    NO_LOCAL_EXECUTION_PACKET: EXIT_NO_PACKET,
    PACKET_INVALID: EXIT_PACKET_INVALID,
    PACKET_REPO_MISMATCH: EXIT_MISMATCH,
    PACKET_BRANCH_MISMATCH: EXIT_MISMATCH,
    PACKET_HEAD_MISMATCH: EXIT_MISMATCH,
    PACKET_NOT_ASSIGNED: EXIT_PACKET_NOT_ASSIGNED,
    CONTROL_PLANE_STALE: EXIT_CONTROL_PLANE_STALE,
    WORKSPACE_FENCE_HELD: EXIT_FENCE_HELD,
    WORKSPACE_FENCE_UNKNOWN: EXIT_FENCE_UNKNOWN,
    COMMAND_DENIED: EXIT_COMMAND_DENIED,
    CHILD_HARD_STOP: EXIT_CHILD_HARD_STOP,
    PACKET_CONSUMED: EXIT_PACKET_CONSUMED,
    NON_SOURCE_MUTATION_FORBIDDEN: EXIT_NON_SOURCE_MUTATION_FORBIDDEN,
    NON_SOURCE_TRUTH_MISMATCH: EXIT_NON_SOURCE_TRUTH_MISMATCH,
    MATERIALIZATION_REFUSED: EXIT_MATERIALIZATION_REFUSED,
    EVIDENCE_RETURN_FAILED: EXIT_EVIDENCE_RETURN_FAILED,
    "ASSIGNMENT_READBACK_UNAVAILABLE": EXIT_ASSIGNMENT_READBACK_UNAVAILABLE,
    "ASSIGNMENT_AMBIGUOUS": EXIT_ASSIGNMENT_AMBIGUOUS,
    "ASSIGNMENT_GENERATION_STALE": EXIT_ASSIGNMENT_GENERATION_STALE,
    "ASSIGNMENT_MISMATCH": EXIT_PACKET_INVALID,
    "EXECUTOR_IDENTITY_UNPROVISIONED": EXIT_EXECUTOR_IDENTITY_UNPROVISIONED,
    "EXECUTOR_IDENTITY_INVALID": EXIT_EXECUTOR_IDENTITY_INVALID,
    "EXECUTOR_IDENTITY_MISMATCH": EXIT_EXECUTOR_IDENTITY_MISMATCH,
}

#: packet branch movement classification (see ``classify_branch_movement``)
PACKET_STATE_ALIGNED = "aligned"
PACKET_STATE_CONSUMED = "consumed"
PACKET_STATE_DIVERGED = "diverged"
#: #2926: a NON_SOURCE_VALIDATION assignment has no source branch and no push,
#: so the SOURCE branch-movement/consumed state machine never applies to it.  Its
#: runtime guard is the exact ``truth_ref@truth_head`` binding instead.
PACKET_STATE_TRUTH_BOUND = "truth_bound"

# --- canonical packet marker / schema ---------------------------------------
PACKET_MARKER = "<!-- huayan-local-execution-packet:v1 -->"
PACKET_SCHEMA = "huayan-local-execution-packet/v1"
PACKET_REQUIRED_FIELDS = (
    "schema",
    "packet_id",
    "branch",
    "expected_remote_head",
    "accepted_control_plane_commit",
    "writer_id",
    "workspace_id",
    "lease_id",
)
PACKET_ENV_VAR = "HUAYAN_LOCAL_EXECUTION_PACKET_FILE"
WRITER_ID_ENV_VAR = "HUAYAN_LOCAL_WRITER_ID"
WORKSPACE_ID_ENV_VAR = "HUAYAN_LOCAL_WORKSPACE_ID"
LEASE_ID_ENV_VAR = "HUAYAN_LOCAL_LEASE_ID"
#: #2770 packet-005: optional caller assertion of the Owner-rotated epoch.  The
#: stable writer+workspace identity discovers the canonical value; a supplied
#: value is only ever an extra proof obligation.
ASSIGNMENT_GENERATION_ENV_VAR = "HUAYAN_LOCAL_ASSIGNMENT_GENERATION"
_IDENTITY = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._:-]{0,127}$")

# --- local-only writer fence -------------------------------------------------
FENCE_SCHEMA = "huayan.local-execution-fence/v1"
FENCE_FILENAME = "huayan-local-execution-fence.json"

# --- execution policy --------------------------------------------------------
STAGES = ("entry", "pre-write", "pre-push")
#: Frozen by ``.agents/rules/local-execution-hygiene.md`` §7: control-plane
#: reads fail closed on <3s of *real* progress.  Never weakened by this adapter.
CONTROL_PLANE_NO_PROGRESS_SECONDS = 3.0
DEFAULT_WALL_DEADLINE_SECONDS = 900.0
DEFAULT_ACCEPTED_REF = "refs/remotes/origin/main"

CLASS_READ = "READ"
CLASS_EDIT = "EDIT"
CLASS_BUILD_TEST = "BUILD_TEST"
CLASS_VCS_READ = "VCS_READ"
CLASS_VCS_WRITE = "VCS_WRITE"
#: Classes that carry the ability to change tracked/source state.  They require a
#: mutation-appropriate stage *and* this invocation's live writer fence before a
#: child may be spawned (R2 P0 `5710996285` finding B).  ``BUILD_TEST`` is
#: deliberately excluded: it may write build/temp outputs but must never gain
#: tracked-source mutation authority.
_PRIVILEGED_MUTATION_CLASSES = frozenset({CLASS_EDIT, CLASS_VCS_WRITE})
_MUTATION_STAGES = ("pre-write", "pre-push")

_PYTHON_BASENAMES = frozenset(
    {"python", "python3", "python.exe", "python3.exe", "py", "py.exe"})
_SHELL_BASENAMES = frozenset(
    {"powershell", "powershell.exe", "pwsh", "pwsh.exe", "cmd", "cmd.exe",
     "bash", "sh", "zsh", "dash", "wsl", "wsl.exe"})
_VALIDATION_BASENAMES = frozenset(
    {"pytest", "ctest", "cmake", "ninja", "make", "msbuild", "dotnet",
     "ruff", "mypy", "black", "clang-tidy", "clang-format"})
#: #2928 §9: only maintained governance checkers in this directory can ever be
#: reclassified from EDIT to a read-only validation child.
_GOVERNANCE_TOOL_DIR = "tools/ai-governance/"
#: #2928 §7 (generation-2): the canonical EXACT accepted read-only validator
#: surface.  Read-only safety is never inferred from the ``check_*.py`` naming:
#: only these exact source-controlled paths are read-only validators, and even
#: then only when the packet also authorizes the path.
_ACCEPTED_READ_ONLY_VALIDATORS = frozenset({
    "tools/ai-governance/check_agent_root_contract.py",
    "tools/ai-governance/check_git_delivery_boundaries.py",
    "tools/ai-governance/check_policy_enforcement_coverage.py",
    "tools/ai-governance/check_text_encoding.py",
})
#: #2928 §5: the reusable idle baseline the generic entry may materialize from.
_IDLE_BASELINE_BRANCH = "main"
_MAINTAINED_PYTHON_MODULES = frozenset(
    {"pytest", "unittest", "json.tool", "compileall"})
_HELPER_SUFFIXES = (".py", ".ps1", ".sh", ".cmd", ".bat")
_DYNAMIC_SHELL_FLAGS = ("-c", "/c", "-command", "-encodedcommand", "-enc",
                        "--command", "-e")
_GIT_READ_SUBCOMMANDS = frozenset(
    {"status", "diff", "log", "show", "rev-parse", "ls-files", "ls-remote",
     "grep", "blame", "describe", "cat-file", "for-each-ref", "symbolic-ref",
     "merge-base", "name-rev", "shortlog", "fetch", "remote", "version",
     "check-ignore", "count-objects", "verify-commit", "var", "config"})
_GIT_WRITE_SUBCOMMANDS = frozenset({"add", "commit", "push"})
_GIT_FORBIDDEN_SUBCOMMANDS = frozenset(
    {"merge", "rebase", "cherry-pick", "reset", "stash", "worktree", "clone",
     "clean", "filter-branch", "checkout", "switch", "restore", "branch",
     "tag", "update-ref", "replace", "gc", "prune", "am", "apply", "revert",
     "pull", "remote-set-url", "submodule", "sparse-checkout"})
_PUSH_FORBIDDEN_FLAGS = ("--force", "-f", "--force-with-lease", "--delete",
                         "--mirror", "--all", "--tags", "--prune")
_GH_MUTATING = frozenset(
    {"create", "close", "reopen", "merge", "edit", "delete", "review",
     "ready", "reopen", "lock", "unlock", "transfer", "rename", "develop"})
_GH_EVIDENCE_RETURN = frozenset({"comment"})
#: `gh` families the Local Adapter may inspect read-only.  Everything outside them
#: can create/update/delete repository, workflow, release, project, secret or
#: lifecycle state and is therefore Owner authority (F1 / `5710996285`).
_GH_READ_FAMILIES = frozenset({"pr", "issue"})
_GH_READ_SUBCOMMANDS = frozenset({
    "view", "list", "status", "diff", "checks", "download", "get", "search",
    "field-list", "item-list", "list-fields", "watch", "wait",
})
#: `gh api` body flags: their presence means the call mutates, never a read.
_GH_API_BODY_FLAGS = ("-f", "--raw-field", "--field", "--input")
_GH_API_METHOD_FLAGS = ("-x", "--method")
#: Enumerated read-only executables (default-deny allowlist).  An executable that
#: is not listed here and is not handled by the maintained tool families above is
#: refused: unknown binaries such as ``node -e`` / ``perl -e`` / ``ruby -e`` or
#: copy/delete utilities can mutate the workspace while looking like inspection.
_READ_BASENAMES = frozenset({
    "cat", "type", "head", "tail", "wc", "ls", "dir", "grep", "findstr", "rg",
    "more", "where", "which", "printenv", "pwd", "echo", "true", "false",
    "uniq", "cut",
})
_FIND_BASENAMES = frozenset({"find"})
_FIND_MUTATING_FLAGS = ("-exec", "-execdir", "-ok", "-okdir", "-delete",
                        "-fprint", "-fprintf", "-fls")
#: File-ish argument shapes used by the executable ``allowed_files`` policy.
_SOURCE_SUFFIX = re.compile(
    r"\.(py|pyi|ps1|sh|cmd|bat|c|cc|cpp|cxx|h|hh|hpp|hxx|cmake|qml|json|md|txt|"
    r"yaml|yml|ui|qrc|ini|cfg|toml)$",
    re.IGNORECASE)


class AdapterStop(Exception):
    """Fail-closed adapter stop carrying a stable machine code."""

    def __init__(self, code: str, detail: str = "") -> None:
        super().__init__(detail or code)
        self.code = code
        self.detail = detail

    @property
    def exit_code(self) -> int:
        return _CODE_EXITS.get(self.code, 1)


# ---------------------------------------------------------------------------
# git plumbing (read-only helpers; every mutation stays caller-driven)
# ---------------------------------------------------------------------------
def _git(repo: Path, *args: str) -> subprocess.CompletedProcess:
    return subprocess.run(
        ["git", "-C", str(repo), *args],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        encoding="utf-8",
        errors="replace",
    )


def _git_text(repo: Path, *args: str) -> str | None:
    proc = _git(repo, *args)
    if proc.returncode != 0:
        return None
    text = proc.stdout.strip()
    return text or None


def current_head(repo: Path) -> str | None:
    return _git_text(repo, "rev-parse", "HEAD")


def current_branch(repo: Path) -> str | None:
    """Attached branch name, or ``None`` for a detached checkout."""
    return _git_text(repo, "symbolic-ref", "--quiet", "--short", "HEAD")


def origin_url(repo: Path) -> str | None:
    return _git_text(repo, "config", "--get", "remote.origin.url")


def remote_branch_head(repo: Path, branch: str) -> str | None:
    """Remote head of ``branch`` (``None`` when absent or unreadable)."""
    text = _git_text(repo, "ls-remote", "origin", f"refs/heads/{branch}")
    if not text:
        return None
    fields = text.splitlines()[0].split()
    return fields[0] if fields else None


def local_ref_head(repo: Path, ref: str) -> str | None:
    """Local remote-tracking head of ``ref`` (``None`` when absent/unreadable)."""
    return _git_text(repo, "rev-parse", "--verify", "--quiet",
                     f"refs/remotes/origin/{ref}")


def packet_carrier_kind(packet: dict) -> str:
    """Canonical carrier kind of one packet; an unknown kind fails closed."""
    kind = str(packet.get("carrier_kind") or "SOURCE").strip().upper()
    if kind not in ("SOURCE", "NON_SOURCE_VALIDATION"):
        raise AdapterStop(
            PACKET_INVALID, f"packet carrier_kind {kind!r} is not canonical")
    return kind


def is_non_source_packet(packet: dict) -> bool:
    """True for a #2926 NON_SOURCE_VALIDATION assignment."""
    return packet_carrier_kind(packet) == "NON_SOURCE_VALIDATION"


def is_branch_first_packet(packet: dict) -> bool:
    """True for a #2776 round-2 branch-first SOURCE assignment.

    Such a carrier is declared as ``branch:<feature/*>`` and deliberately has no
    pre-created PR (and no no-op commit): the FIRST authorized push of this
    assignment creates the branch.  Until then the checkout legitimately sits on
    the packet base (the exact ``expected_remote_head``) and the remote branch is
    absent -- which is a legal starting state for THIS carrier form only.

    The form must be declared EXPLICITLY (``branch_first: true``); inferring it
    from a missing ``pr`` would silently relax every legacy SOURCE packet.
    """
    if is_non_source_packet(packet):
        return False
    return packet.get("branch_first") is True


def workspace_is_clean_idle(repo: Path) -> tuple[bool, str]:
    """Whether ``repo`` is a clean, idle state that is safe to materialize from."""
    status = _git_text(repo, "status", "--porcelain")
    if status:
        return False, "worktree/index is not clean"
    base = git_dir(repo)
    if base is None:
        return False, "workspace is not a git checkout"
    for marker in ("rebase-merge", "rebase-apply"):
        if (base / marker).is_dir():
            return False, f"in-progress Git operation: {marker}"
    for marker in ("MERGE_HEAD", "CHERRY_PICK_HEAD", "REVERT_HEAD"):
        if (base / marker).is_file():
            return False, f"in-progress Git operation: {marker}"
    return True, "clean idle"


def workspace_start_state(packet: dict, *, repo: Path) -> tuple[bool, str, str]:
    """#2928 §5: the ONLY legal starting states for a generic-entry transition.

    Returns ``(ok, reason, kind)`` where ``kind`` is one of:

    * ``idle_main``      - attached ``main`` sitting exactly on its fresh
      ``origin/main`` tracking ref (the reusable idle baseline);
    * ``assigned_exact`` - the checkout is already exactly what this packet
      assigns (SOURCE: the exact packet branch at the exact head; NON_SOURCE:
      the exact declared truth head).

    Any other clean branch, a recovery/legacy branch, a wrong detached state,
    a dirty tree/index, an in-progress Git operation or a foreign writer fence is
    never consumable by the generic entry.
    """
    ok, why = workspace_is_clean_idle(repo)
    if not ok:
        return False, why, ""
    head = current_head(repo)
    branch = current_branch(repo)
    if not head:
        return False, "checkout has no readable HEAD", ""
    if is_non_source_packet(packet):
        truth_head = str(packet.get("truth_head") or "").strip().lower()
        if head.lower() == truth_head:
            return True, "exact assigned truth state", "assigned_exact"
    else:
        expected = str(packet.get("expected_remote_head") or "").strip().lower()
        if branch and branch == packet.get("branch") and head.lower() == expected:
            return True, "exact assigned carrier state", "assigned_exact"
    if branch == _IDLE_BASELINE_BRANCH:
        tracked = local_ref_head(repo, _IDLE_BASELINE_BRANCH)
        if tracked and head.lower() == tracked.strip().lower():
            return True, "reusable idle main at origin/main", "idle_main"
        return False, ("attached main is not at its exact origin/main tracking "
                       "ref; the entry only starts from an idle or exact "
                       "assigned state"), ""
    where = "detached" if not branch else repr(branch)
    return False, (f"clean {where} start is neither idle main nor the exact "
                   "assigned state"), ""


def pre_materialization_guard(packet: dict, *, repo: Path,
                              accepted_ref: str = DEFAULT_ACCEPTED_REF,
                              snapshot_reader=None) -> dict:
    """#2928 §4: read-only proof that MUST complete before any fetch/checkout.

    Proves, with zero mutation, that the canonical repository identity matches,
    the accepted control-plane commit is still the current maintained
    stage-aware truth, and the starting workspace is one of the two legal §5
    states.  Only then may bounded materialization run.
    """
    _require_repository_binding(packet, repo)
    reader = snapshot_reader or _control_plane_snapshot
    snapshot = reader(repo, packet["accepted_control_plane_commit"], accepted_ref)
    if snapshot.get("packet_control_plane_stale") is True:
        raise AdapterStop(
            CONTROL_PLANE_STALE,
            "packet accepted_control_plane_commit is no longer the accepted "
            "control plane; Owner must refresh the packet")
    ok, why, start = workspace_start_state(packet, repo=repo)
    if not ok:
        raise AdapterStop(MATERIALIZATION_REFUSED, why)
    return {
        "start_state": start,
        "start_detail": why,
        "accepted_control_plane_commit": snapshot.get("accepted_commit"),
        "accepted_fingerprint": snapshot.get("accepted_fingerprint"),
        "packet_control_plane_stale": snapshot.get("packet_control_plane_stale"),
        "worktree_control_plane_stale": snapshot.get(
            "worktree_control_plane_stale"),
    }


def _fetch_exact_ref(repo: Path, ref: str):
    """Bounded fetch of exactly one existing remote branch (no tags, no prune)."""
    return _git(repo, "fetch", "--no-tags", "origin",
                f"refs/heads/{ref}:refs/remotes/origin/{ref}")


def materialize_exact_checkout(packet: dict, *, repo: Path, fetcher=None,
                               switcher=None) -> dict:
    """#2928: mechanically enter the EXACT packet checkout from a clean idle state.

    SOURCE: bounded fetch of exactly the packet branch, then attach to that
    already-existing remote branch at exactly ``expected_remote_head`` (a local
    branch is only ever created as the tracking branch of that existing remote
    branch).

    NON_SOURCE_VALIDATION: bounded fetch of exactly ``truth_ref``, then place the
    checkout on exactly ``truth_head`` (detached; no branch or ref is created).

    The transition never invents a branch/ref, never rewrites history and refuses
    to act on a dirty tree/index, an in-progress Git operation, an already-held
    writer fence, a wrong branch/head, a wrong truth or an arbitrary ref.
    """
    kind = packet_carrier_kind(packet)
    ok, what, _start = workspace_start_state(packet, repo=repo)
    if not ok:
        raise AdapterStop(MATERIALIZATION_REFUSED, what)
    if read_fence(repo) is not None:
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            "a writer fence is already held in this workspace; the exact packet "
            "checkout is only materialized from a fence-free idle state")
    if is_branch_first_packet(packet):
        # #2776 round-2: nothing is fetched or created here.  A branch-first
        # SOURCE carrier simply starts from the exact packet base; its first
        # authorized push creates the branch.
        expected = str(packet.get("expected_remote_head") or "").strip().lower()
        head = current_head(repo)
        if head and head.replace("\n", "").strip().lower() == expected:
            return {
                "carrier_kind": kind, "materialized": False,
                "branch": current_branch(repo), "target": expected,
                "transition": ("branch-first base present; the first authorized "
                               f"push creates {packet.get('branch')!r}"),
            }
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            "branch-first SOURCE packet requires the exact packet base checkout")
    fetch = fetcher or _fetch_exact_ref
    run = switcher or _git

    if kind == "NON_SOURCE_VALIDATION":
        truth_ref = str(packet.get("truth_ref") or "").strip()
        truth_head = str(packet.get("truth_head") or "").strip().lower()
        if truth_ref not in _NON_SOURCE_TRUTH_REFS:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                f"truth_ref {truth_ref!r} is not a maintained truth branch")
        fetch(repo, truth_ref)
        tracked = local_ref_head(repo, truth_ref)
        if not tracked:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                f"origin/{truth_ref} is unreadable after a bounded fetch")
        if tracked.strip().lower() != truth_head:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                f"origin/{truth_ref} {tracked.strip()} != truth_head {truth_head}")
        head = current_head(repo)
        if head and head.lower() == truth_head:
            return {"carrier_kind": kind, "materialized": False, "branch": current_branch(repo),
                    "target": truth_head, "transition": f"already at {truth_head}"}
        proc = run(repo, "checkout", "--detach", truth_head)
        if proc.returncode != 0:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                f"detached checkout of the exact truth {truth_head} failed")
        head = current_head(repo)
        if not head or head.lower() != truth_head:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                "materialized checkout is not the exact truth head")
        return {"carrier_kind": kind, "materialized": True, "branch": current_branch(repo),
                "target": truth_head, "transition": f"detached checkout {truth_head}"}

    branch = str(packet.get("branch") or "").strip()
    expected = str(packet.get("expected_remote_head") or "").strip().lower()
    if not branch or not re.fullmatch(r"[0-9a-f]{40}", expected):
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            "packet carries no exact SOURCE branch/head to enter")
    fetch(repo, branch)
    remote = remote_branch_head(repo, branch)
    if not remote:
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            f"remote branch {branch!r} is unreadable after a bounded fetch")
    if remote.strip().lower() != expected:
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            f"remote branch {branch!r} {remote.strip()} != expected {expected}")
    head = current_head(repo)
    if head and head.lower() == expected and current_branch(repo) == branch:
        return {"carrier_kind": kind, "materialized": False, "branch": branch,
                "target": expected, "transition": f"already on {branch}@{expected}"}
    local = _git_text(repo, "rev-parse", "--verify", "--quiet",
                      f"refs/heads/{branch}")
    if local:
        if local.strip().lower() != expected:
            raise AdapterStop(
                MATERIALIZATION_REFUSED,
                f"local branch {branch!r} is at {local.strip()} != expected "
                f"{expected}; the entry never resets or rewrites it")
        proc = run(repo, "checkout", branch)
        transition = f"attached existing {branch}@{expected}"
    else:
        proc = run(repo, "checkout", "-b", branch, "--track", f"origin/{branch}")
        transition = f"attached existing remote {branch}@{expected}"
    if proc.returncode != 0:
        raise AdapterStop(MATERIALIZATION_REFUSED,
                          f"entry to {branch}@{expected} failed")
    head = current_head(repo)
    if not head or head.lower() != expected or current_branch(repo) != branch:
        raise AdapterStop(
            MATERIALIZATION_REFUSED,
            f"materialized checkout is not exactly {branch}@{expected}")
    return {"carrier_kind": kind, "materialized": True, "branch": branch,
            "target": expected, "transition": transition}


def git_dir(repo: Path) -> Path | None:
    text = _git_text(repo, "rev-parse", "--absolute-git-dir")
    return Path(text) if text else None


def tracked_file(repo: Path, rel_path: str) -> bool:
    """True when ``rel_path`` is a maintained (git-tracked) file."""
    proc = _git(repo, "ls-files", "--error-unmatch", "--", rel_path)
    return proc.returncode == 0


def is_fast_forward_advance(repo: Path, base: str, head: str) -> bool:
    """True when ``head`` is a fast-forward descendant of ``base``.

    Used by the later stage guards: once the packet has produced local commits,
    ``HEAD`` legitimately advances past ``starting_remote_head``, but only along
    the packet branch history (never a rewrite / non-FF history).
    """
    proc = _git(repo, "merge-base", "--is-ancestor", base, head)
    return proc.returncode == 0


def classify_branch_movement(packet: dict, *, repo: Path,
                             remote_head_resolver=None) -> str:
    """Classify the packet branch as ``aligned`` / ``consumed`` / ``diverged``.

    Canonical rule (Owner packet ``R3-OWNER-LOCAL-ADAPTER-003``)::

        PACKET_CONSUMED <=> remote_head == local_HEAD
                            AND expected_remote_head is an ancestor of that
                                common head
                            AND common head != expected_remote_head

    * ``aligned``  — the remote branch still sits on ``expected_remote_head``;
    * ``consumed`` — this packet's own authorized push landed: branch and local
      checkout agree on a fast-forward descendant of the starting head, so the
      packet is terminal with zero authority;
    * ``diverged`` — everything else: remote-only advance, local-only mismatch at
      entry, rewrite, rewind, divergence or an unreadable remote.  None of these
      may ever be mistaken for the packet's own terminal state (fail closed).

    #2926: a NON_SOURCE_VALIDATION packet binds ``truth_ref@truth_head`` and can
    never push, so the SOURCE branch-movement state machine (and therefore any
    read of the SOURCE-only ``branch`` / ``expected_remote_head`` facts) is never
    entered for it.
    """
    if is_non_source_packet(packet):
        return PACKET_STATE_TRUTH_BOUND
    resolver = remote_head_resolver or remote_branch_head
    expected = packet["expected_remote_head"]
    remote = resolver(repo, packet["branch"])
    if not remote:
        # #2776 round-2: a branch-first SOURCE carrier has no remote branch yet;
        # sitting exactly on the packet base is its legal aligned state.
        if is_branch_first_packet(packet):
            head = current_head(repo)
            if head and head.strip().lower() == expected:
                return PACKET_STATE_ALIGNED
        return PACKET_STATE_DIVERGED
    remote = remote.strip().lower()
    if remote == expected:
        return PACKET_STATE_ALIGNED
    head = current_head(repo)
    if head and remote == head.lower() \
            and is_fast_forward_advance(repo, expected, remote):
        return PACKET_STATE_CONSUMED
    return PACKET_STATE_DIVERGED


def _normalize_repo(text: str | None) -> str:
    if not text:
        return ""
    value = text.strip().lower().replace("\\", "/")
    for prefix in ("https://", "http://", "ssh://", "git@"):
        if value.startswith(prefix):
            value = value[len(prefix):]
    value = value.replace(":", "/", 1) if value.startswith("git@") else value
    if value.endswith(".git"):
        value = value[:-4]
    parts = [p for p in value.split("/") if p]
    return "/".join(parts[-2:]) if len(parts) >= 2 else value


# ---------------------------------------------------------------------------
# packet resolution
# ---------------------------------------------------------------------------
def read_packet_body(path: str | os.PathLike[str]) -> str:
    """Read the canonical PR body snapshot (``-`` means stdin)."""
    if str(path) == "-":
        return sys.stdin.read()
    return Path(path).read_text(encoding="utf-8", errors="replace")


def extract_packet(body: str) -> dict:
    """Parse exactly one Owner-prepared packet from a canonical PR body."""
    if body.count(PACKET_MARKER) == 0:
        raise AdapterStop(NO_LOCAL_EXECUTION_PACKET,
                          "no Owner packet marker in the canonical PR body")
    if body.count(PACKET_MARKER) > 1:
        raise AdapterStop(PACKET_INVALID, "duplicate Owner packet markers")
    tail = body.split(PACKET_MARKER, 1)[1]
    blocks = re.findall(r"```json\s*(.*?)```", tail, re.S)
    if len(blocks) != 1:
        raise AdapterStop(
            PACKET_INVALID,
            f"exactly one json packet block required, found {len(blocks)}")
    try:
        packet = json.loads(blocks[0])
    except json.JSONDecodeError as exc:
        raise AdapterStop(PACKET_INVALID, f"packet json unparsable: {exc}") from exc
    if not isinstance(packet, dict):
        raise AdapterStop(PACKET_INVALID, "packet json must be an object")
    return validate_packet_shape(packet)


def validate_packet_shape(packet: dict) -> dict:
    """Static validation only: never touches the repository or the network."""
    shape_kind = str(packet.get("carrier_kind") or "SOURCE").strip().upper()
    if shape_kind not in ("SOURCE", "NON_SOURCE_VALIDATION"):
        raise AdapterStop(
            PACKET_INVALID,
            f"packet carrier_kind {shape_kind!r} is not canonical")
    required = PACKET_REQUIRED_FIELDS
    if shape_kind == "NON_SOURCE_VALIDATION":
        # #2926 §8.2: a non-source packet binds an exact truth ref/head instead
        # of a source branch/head, so those SOURCE facts are replaced, never
        # defaulted.
        required = tuple(field for field in PACKET_REQUIRED_FIELDS
                         if field not in ("branch", "expected_remote_head"))
        for field in ("truth_ref", "truth_head"):
            if not str(packet.get(field) or "").strip():
                raise AdapterStop(
                    PACKET_INVALID,
                    f"non-source packet requires an exact {field}")
    missing = [field for field in required if not packet.get(field)]
    if missing:
        raise AdapterStop(PACKET_INVALID,
                          f"missing required packet fields: {sorted(missing)}")
    if packet["schema"] != PACKET_SCHEMA:
        raise AdapterStop(
            PACKET_INVALID,
            f"unsupported packet schema {packet['schema']!r}")
    head = (str(packet["expected_remote_head"]).strip().lower()
            if shape_kind == "SOURCE" else "")
    truth_head = (str(packet.get("truth_head") or "").strip().lower()
                  if shape_kind == "NON_SOURCE_VALIDATION" else "")
    plane = str(packet["accepted_control_plane_commit"]).strip().lower()
    for name, value in (("expected_remote_head", head),
                        ("truth_head", truth_head),
                        ("accepted_control_plane_commit", plane)):
        if not value:
            continue
        if not re.fullmatch(r"[0-9a-f]{40}", value):
            raise AdapterStop(PACKET_INVALID,
                              f"{name} must be a 40-hex commit id")
    normalized = dict(packet)
    if shape_kind == "SOURCE":
        normalized["expected_remote_head"] = head
    else:
        normalized["truth_head"] = truth_head
    normalized["accepted_control_plane_commit"] = plane
    for name in ("writer_id", "workspace_id"):
        value = str(normalized.get(name) or "").strip()
        if not _IDENTITY.fullmatch(value):
            raise AdapterStop(
                PACKET_INVALID,
                f"{name} must be a stable 1..128 character executor identity")
        normalized[name] = value
    lease_id = str(normalized.get("lease_id") or "").strip().lower()
    if not re.fullmatch(r"[0-9a-f]{32}", lease_id):
        raise AdapterStop(PACKET_INVALID,
                          "lease_id must be a 32-hex Owner assignment")
    normalized["lease_id"] = lease_id
    budget = normalized.get("temporary_helper_budget", 0)
    if isinstance(budget, bool) or not isinstance(budget, int) or budget < 0:
        raise AdapterStop(PACKET_INVALID,
                          "temporary_helper_budget must be a non-negative int")
    normalized["temporary_helper_budget"] = budget
    normalized["allow_commit"] = bool(normalized.get("allow_commit", False))
    normalized["allow_push"] = bool(normalized.get("allow_push", False))
    # #2926 §8.2: a NON_SOURCE_VALIDATION assignment has zero tracked source/ref
    # mutation authority under every stage/fence combination, and it binds an
    # exact truth ref/head instead of a source branch.  A packet that claims any
    # mutation fact here is invalid - the adapter never downgrades it silently.
    carrier_kind = str(normalized.get("carrier_kind") or "SOURCE").strip().upper()
    if carrier_kind not in ("SOURCE", "NON_SOURCE_VALIDATION"):
        raise AdapterStop(
            PACKET_INVALID, f"packet carrier_kind {carrier_kind!r} is not canonical")
    if carrier_kind == "NON_SOURCE_VALIDATION":
        if normalized["allow_commit"] or normalized["allow_push"]:
            raise AdapterStop(
                NON_SOURCE_MUTATION_FORBIDDEN,
                "non-source assignment must declare allow_commit=false and "
                "allow_push=false")
        if (str(normalized.get("branch") or "").strip()
                or str(normalized.get("expected_remote_head") or "").strip()):
            raise AdapterStop(
                NON_SOURCE_MUTATION_FORBIDDEN,
                "non-source assignment must not bind a source branch or head")
        truth_ref = str(normalized.get("truth_ref") or "").strip()
        if truth_ref not in ("develop", "main"):
            raise AdapterStop(
                PACKET_INVALID,
                "non-source assignment requires a maintained truth_ref")
        truth_head = str(normalized.get("truth_head") or "").strip().lower()
        if not re.fullmatch(r"[0-9a-f]{40}", truth_head):
            raise AdapterStop(
                PACKET_INVALID,
                "non-source assignment truth_head must be an exact 40-hex commit")
        normalized["truth_ref"] = truth_ref
        normalized["truth_head"] = truth_head
    normalized["carrier_kind"] = carrier_kind
    normalized["stop_after_push"] = bool(
        normalized.get("stop_after_push", True))
    deadline = normalized.get("wall_deadline_seconds",
                              DEFAULT_WALL_DEADLINE_SECONDS)
    try:
        deadline = float(deadline)
    except (TypeError, ValueError) as exc:
        raise AdapterStop(PACKET_INVALID,
                          "wall_deadline_seconds must be numeric") from exc
    if not (0 < deadline <= 24 * 3600):
        raise AdapterStop(PACKET_INVALID,
                          "wall_deadline_seconds out of range")
    normalized["wall_deadline_seconds"] = deadline
    return normalized


def validate_executor_assignment(
    packet: dict, *, writer_id: str | None, workspace_id: str | None,
    lease_id: str | None = None,
    assignment_generation: int | None = None,
) -> dict:
    """Prove this invocation is the sole Owner-assigned packet consumer.

    #2770 packet-005: ``writer_id + workspace_id`` is the stable discovery
    identity, so the Owner-rotated ``lease_id``/``assignment_generation`` are
    optional at this seam.  A caller-supplied lease/generation is a stronger
    assertion that must match the canonical packet; when omitted, the canonical
    packet values become this invocation's resolved assignment epoch.
    """
    actual_writer = str(writer_id or "").strip()
    actual_workspace = str(workspace_id or "").strip()
    actual_lease = str(lease_id or "").strip().lower()
    expected_writer = packet["writer_id"]
    expected_workspace = packet["workspace_id"]
    expected_lease = packet["lease_id"]
    if (actual_writer != expected_writer
            or actual_workspace != expected_workspace):
        raise AdapterStop(
            PACKET_NOT_ASSIGNED,
            "packet is assigned to "
            f"writer={expected_writer!r}/workspace={expected_workspace!r}; this "
            f"invocation is writer={actual_writer!r}/"
            f"workspace={actual_workspace!r}")
    if actual_lease and actual_lease != expected_lease:
        raise AdapterStop(
            PACKET_NOT_ASSIGNED,
            "caller-asserted lease does not match the packet lease: "
            f"packet={expected_lease!r} caller={actual_lease!r}")
    canonical_generation = packet.get("assignment_generation")
    if isinstance(canonical_generation, bool) or not isinstance(
            canonical_generation, int):
        canonical_generation = None
    if (assignment_generation is not None
            and assignment_generation != canonical_generation):
        raise AdapterStop(
            "ASSIGNMENT_GENERATION_STALE",
            f"caller-asserted generation {assignment_generation} is stale "
            f"against canonical generation {canonical_generation!r}")
    return {
        "writer_id": actual_writer,
        "workspace_id": actual_workspace,
        "lease_id": actual_lease or expected_lease,
        "lease_source": "caller" if actual_lease else "canonical",
        "assignment_generation": (assignment_generation
                                  if assignment_generation is not None
                                  else canonical_generation),
        "assignment": "matched",
    }


def _repository_slug(repo: Path) -> str:
    """``owner/name`` of the canonical origin, or ``""`` when unresolvable."""
    text = (origin_url(repo) or "").strip()
    if not text:
        return ""
    text = text.removesuffix(".git")
    head = text.split("/", 1)[0]
    if ":" in head:
        text = text.split(":", 1)[1]
    parts = [part for part in text.split("/") if part]
    if len(parts) < 2:
        return ""
    return f"{parts[-2]}/{parts[-1]}"


def _default_assignment_read(repo: Path):
    """Maintained read transport used by the assignment fresh-read."""
    from agent_governance.github_store import GitHubStore

    slug = _repository_slug(repo)
    if not slug:
        raise AdapterStop(
            "ASSIGNMENT_READBACK_UNAVAILABLE",
            "canonical origin cannot be resolved to owner/name")
    store = GitHubStore(slug)

    def read(command: list[str], context: str):
        return store.json(["gh", *command], context)

    return read


def _resolve_assignment_packet(
    *,
    repo: Path,
    writer_id: str,
    workspace_id: str,
    lease_id: str | None,
    assignment_generation: int | None = None,
    assignment_reader=None,
) -> tuple[dict, str]:
    """Fresh-read this executor's ONE canonical assignment (#2770 packet-003)."""
    import owner_dispatcher as od

    reader = assignment_reader or _default_assignment_read(repo)
    slug = _repository_slug(repo)
    if not slug:
        raise AdapterStop(
            "ASSIGNMENT_READBACK_UNAVAILABLE",
            "canonical origin cannot be resolved to owner/name")
    try:
        assignment = od.resolve_executor_assignment(
            gh_json=reader,
            repository=slug,
            writer_id=writer_id,
            workspace_id=workspace_id,
            lease_id=lease_id,
            generation=assignment_generation,
        )
    except od.AssignmentReadbackError as exc:
        raise AdapterStop(exc.code, exc.detail) from exc
    print(f"PROGRESS assignment fresh-read {assignment.source}", flush=True)
    return dict(assignment.packet), assignment.source


def _local_executor_identity(repo: Path):
    """Recover THIS workspace's validated stable identity or stop fail-closed.

    #2770 packet-007: the workspace-bound local capability is read from Git
    metadata only.  Absence, corruption and copy/replay into another physical
    workspace/repository each keep their own distinct stable code.
    """
    from agent_governance import workspace_entry as we

    try:
        return we.validate_executor_identity(repo)
    except we.ExecutorIdentityError as exc:
        raise AdapterStop(exc.code, exc.detail) from exc


def run_identity_provisioning(args, worktree: Path, payload: dict) -> int:
    """Explicit bounded Owner-authorized local identity provisioning.

    Reachable only through the dedicated ``--provision-executor-identity`` flag
    with explicit identity values, never from an ordinary/scheduled invocation,
    and it refuses while another mutable invocation holds the writer fence.  It
    writes a workspace-bound Git-metadata capability only: no lease/generation,
    no tracked-file change, no lifecycle Authority.
    """
    from agent_governance import workspace_entry as we

    print("START local-execution-adapter provision-executor-identity", flush=True)
    payload["stage"] = "provision-identity"
    if read_fence(worktree):
        payload["code"] = WORKSPACE_FENCE_HELD
        payload["detail"] = ("a writer fence is held in this workspace; "
                             "identity provisioning refuses")
        _print_evidence(payload)
        return EXIT_FENCE_HELD
    try:
        identity = we.provision_executor_identity(
            worktree, writer_id=args.writer_id, workspace_id=args.workspace_id,
            replace=bool(args.replace_executor_identity))
    except we.ExecutorIdentityError as exc:
        payload["code"] = exc.code
        payload["detail"] = exc.detail
        print(f"FAIL {exc.code} {exc.detail}", flush=True)
        _print_evidence(payload)
        return _CODE_EXITS.get(exc.code, 1)
    payload["ok"] = True
    payload["code"] = "EXECUTOR_IDENTITY_PROVISIONED"
    payload["executor_identity"] = identity.as_dict()
    payload["detail"] = (
        "workspace-bound stable executor identity provisioned; the receipt is "
        "local capability only (no lease/generation, no lifecycle Authority)")
    _print_evidence(payload)
    print("DONE local-execution-adapter EXECUTOR_IDENTITY_PROVISIONED",
          flush=True)
    return 0


def _resolve_assignment_or_acquire(
    *,
    repo: Path,
    writer_id: str,
    workspace_id: str,
    lease_id: str | None,
    assignment_generation: int | None,
    assignment_reader=None,
    assignment_acquirer=None,
) -> tuple[dict, str]:
    """Canonical CURRENT assignment, or the Worker acquisition seam (#2776).

    The readback stays the ONLY ordinary path.  Only when it proves that *zero*
    CURRENT assignment binds this executor/workspace (`NO_LOCAL_EXECUTION_PACKET`)
    may an explicitly injected ``assignment_acquirer`` provide the materialized
    Assignment of an Owner-admitted READY task.  Every other outcome (unreadable,
    ambiguous, mismatched, stale) keeps failing closed, and with no acquirer
    injected the historical behaviour is byte-for-byte unchanged.

    The acquisition *loop* deliberately lives in the outer Worker continuity
    entry: this adapter only integrates resolve/acquire and then runs the
    unchanged materialization/guard/fence/stage path.
    """
    import owner_dispatcher as _od

    try:
        return _resolve_assignment_packet(
            repo=repo, writer_id=writer_id, workspace_id=workspace_id,
            lease_id=lease_id, assignment_generation=assignment_generation,
            assignment_reader=assignment_reader)
    except AdapterStop as stop:
        if assignment_acquirer is None or stop.code != _od.ASSIGNMENT_NOT_FOUND:
            raise
        acquired = assignment_acquirer(repo=repo, writer_id=writer_id,
                                       workspace_id=workspace_id)
        if not acquired:
            raise
        packet, source = acquired
        print(f"PROGRESS worker pool acquired assignment from {source}",
              flush=True)
        return dict(packet), str(source)


def resolve_packet(
    packet_file: str | os.PathLike[str] | None,
    *,
    repo: Path | None = None,
    writer_id: str | None = None,
    workspace_id: str | None = None,
    lease_id: str | None = None,
    assignment_generation: int | None = None,
    assignment_reader=None,
    assignment_acquirer=None,
) -> tuple[dict, str]:
    """Return ``(packet, source)`` or raise a fail-closed ``AdapterStop``.

    An explicit ``--packet-file`` (or the packet env var) keeps working exactly
    as before.  When no explicit source is supplied but the executor identity is
    bound, the canonical CURRENT assignment is fresh-read from the OPEN carrier
    PR bodies instead of trusting session/task cache; zero, multiple, unreadable,
    mismatched or stale assignments all fail closed before Git/fence/child.
    """
    source = packet_file or os.environ.get(PACKET_ENV_VAR)
    if not source:
        if writer_id and workspace_id:
            return _resolve_assignment_or_acquire(
                repo=repo or Path.cwd(),
                writer_id=writer_id,
                workspace_id=workspace_id,
                lease_id=lease_id,
                assignment_generation=assignment_generation,
                assignment_reader=assignment_reader,
                assignment_acquirer=assignment_acquirer)
        explicit = bool(str(writer_id or "").strip()
                        or str(workspace_id or "").strip())
        if explicit:
            # A partial explicit identity is never silently widened with the
            # local capability; it stays the historical fail-closed no-packet.
            raise AdapterStop(
                NO_LOCAL_EXECUTION_PACKET,
                "no canonical packet source (--packet-file / "
                f"{PACKET_ENV_VAR}) was provided")
        # #2770 packet-007: recover the validated workspace-bound stable identity
        # of THIS physical workspace; a missing/invalid/foreign receipt fails
        # closed with its own distinct code before any Git/fence/child work.
        identity = _local_executor_identity(repo or Path.cwd())
        return _resolve_assignment_or_acquire(
            repo=repo or Path.cwd(),
            writer_id=identity.writer_id,
            workspace_id=identity.workspace_id,
            lease_id=None,
            assignment_generation=None,
            assignment_reader=assignment_reader,
            assignment_acquirer=assignment_acquirer)
    path = Path(source) if str(source) != "-" else None
    if path is not None and not path.is_file():
        raise AdapterStop(NO_LOCAL_EXECUTION_PACKET,
                          f"packet file not found: {source}")
    packet = extract_packet(read_packet_body(source))
    if assignment_generation is not None:
        canonical_generation = packet.get("assignment_generation")
        if assignment_generation != canonical_generation:
            raise AdapterStop(
                "ASSIGNMENT_GENERATION_STALE",
                f"caller-asserted generation {assignment_generation} is stale "
                f"against packet generation {canonical_generation!r}")
    return packet, str(source)


# ---------------------------------------------------------------------------
# stage guards
# ---------------------------------------------------------------------------
def _control_plane_snapshot(repo: Path, packet_commit: str,
                            accepted_ref: str = DEFAULT_ACCEPTED_REF) -> dict:
    import control_plane_guard as cpg

    try:
        return cpg.snapshot(repo, accepted_ref, "HEAD", packet_commit)
    except Exception as exc:  # noqa: BLE001 - fail closed on any read failure
        raise AdapterStop(
            CONTROL_PLANE_STALE,
            f"accepted control-plane unreadable: {exc}") from exc


#: #2926: NON_SOURCE truth refs are the maintained truth branches only.
_NON_SOURCE_TRUTH_REFS = frozenset({"develop", "main"})


def _require_repository_binding(packet: dict, repo: Path) -> None:
    declared_repo = packet.get("repository")
    if not declared_repo:
        return
    actual_repo = _normalize_repo(origin_url(repo))
    if _normalize_repo(str(declared_repo)) != actual_repo:
        raise AdapterStop(
            PACKET_REPO_MISMATCH,
            f"packet repository {declared_repo!r} != checkout {actual_repo!r}")


def _validate_non_source_truth_binding(
    packet: dict, *, repo: Path, accepted_ref: str, resolver, reader,
    local_ref_resolver=None,
) -> dict:
    """Prove the NON_SOURCE ``truth_ref@truth_head`` runtime state (fail closed).

    #2926 §8.2: a NON_SOURCE_VALIDATION assignment binds no source branch and may
    never move one, so its guard is an exact truth binding instead of SOURCE
    branch/head equality:

    * ``truth_ref`` is a maintained truth branch and ``truth_head`` an exact
      40-hex commit;
    * the fresh remote truth head equals ``truth_head`` (stale/wrong/unreadable
      remote truth fails closed);
    * the local execution state is exactly the truth commit: the checked-out
      ``HEAD`` and the local ``origin/<truth_ref>`` tracking ref both equal
      ``truth_head`` (stale/wrong/unreadable local truth fails closed);
    * the accepted control plane is still current.

    The returned fact shape carries no SOURCE-only branch/remote-head facts, so no
    caller can index an absent SOURCE field for this carrier kind.
    """
    truth_ref = str(packet.get("truth_ref") or "").strip()
    truth_head = str(packet.get("truth_head") or "").strip().lower()
    if truth_ref not in _NON_SOURCE_TRUTH_REFS:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"non-source truth_ref {truth_ref!r} is not a maintained truth branch")
    if not re.fullmatch(r"[0-9a-f]{40}", truth_head):
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            "non-source truth_head must be an exact 40-hex commit")
    head = current_head(repo)
    if head is None:
        raise AdapterStop(NON_SOURCE_TRUTH_MISMATCH,
                          "checkout has no readable HEAD")
    if head.lower() != truth_head:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"checkout HEAD {head} != non-source truth_head {truth_head}")
    local_reader = local_ref_resolver or local_ref_head
    local = local_reader(repo, truth_ref)
    if not local:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"local truth ref origin/{truth_ref} is unreadable (fail closed)")
    if local.strip().lower() != truth_head:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"local truth ref origin/{truth_ref} {local.strip()} != truth_head "
            f"{truth_head}")
    remote = resolver(repo, truth_ref)
    if not remote:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"remote truth branch {truth_ref!r} is unreadable (fail closed)")
    if remote.strip().lower() != truth_head:
        raise AdapterStop(
            NON_SOURCE_TRUTH_MISMATCH,
            f"remote truth {truth_ref} head {remote.strip()} != truth_head "
            f"{truth_head}")
    snapshot = reader(repo, packet["accepted_control_plane_commit"], accepted_ref)
    if snapshot.get("packet_control_plane_stale") is True:
        raise AdapterStop(
            CONTROL_PLANE_STALE,
            "packet accepted_control_plane_commit is no longer the accepted "
            "control plane; Owner must refresh the packet")
    branch = current_branch(repo)
    return {
        "head": head,
        "branch": branch,
        "remote_head": None,
        "checkout": "attached" if branch else "detached",
        "carrier_kind": "NON_SOURCE_VALIDATION",
        "truth_ref": truth_ref,
        "truth_head": truth_head,
        "packet_state": PACKET_STATE_TRUTH_BOUND,
        "accepted_control_plane_commit": snapshot.get("accepted_commit"),
        "accepted_fingerprint": snapshot.get("accepted_fingerprint"),
        "packet_control_plane_stale": snapshot.get("packet_control_plane_stale"),
        "worktree_control_plane_stale": snapshot.get(
            "worktree_control_plane_stale"),
    }


def validate_packet_binding(
    packet: dict,
    *,
    repo: Path,
    accepted_ref: str = DEFAULT_ACCEPTED_REF,
    remote_head_resolver=None,
    snapshot_reader=None,
    allow_local_advance: bool = False,
    packet_state: str = PACKET_STATE_ALIGNED,
    local_ref_resolver=None,
) -> dict:
    """Validate repository / branch / head / control-plane binding.

    The git/guard seams resolve at call time so a hostile or drifted workspace
    cannot pin the adapter to a stale implementation in the defaults.

    ``entry`` requires the checkout to sit exactly on the packet starting head.
    The later stage guards (``pre-write`` / ``pre-push``) additionally accept a
    fast-forward local advance, because the packet's own commits legitimately
    move ``HEAD`` forward; the remote branch must still be at the starting head.
    """
    resolver = remote_head_resolver or remote_branch_head
    reader = snapshot_reader or _control_plane_snapshot
    _require_repository_binding(packet, repo)
    if is_non_source_packet(packet):
        # #2926 §8.2: no source branch, no branch movement, no consumed
        # semantics.  The runtime guard is the exact truth_ref@truth_head state,
        # and no SOURCE-only field is indexed for this carrier kind.
        return _validate_non_source_truth_binding(
            packet, repo=repo, accepted_ref=accepted_ref, resolver=resolver,
            reader=reader, local_ref_resolver=local_ref_resolver)

    expected = packet["expected_remote_head"]
    head = current_head(repo)
    if head is None:
        raise AdapterStop(PACKET_HEAD_MISMATCH, "checkout has no readable HEAD")
    if head.lower() != expected:
        advanced = (allow_local_advance
                    and is_fast_forward_advance(repo, expected, head.lower()))
        if not advanced:
            raise AdapterStop(
                PACKET_HEAD_MISMATCH,
                f"checkout HEAD {head} != packet expected_remote_head "
                f"{expected} (fast-forward local advance required)")

    branch = current_branch(repo)
    if branch and branch != packet["branch"]:
        # #2776 round-2: a branch-first SOURCE carrier has no branch yet, so the
        # checkout legitimately sits on the idle base branch until the first
        # authorized push creates the packet branch.  Any other branch still
        # fails closed.
        if not (is_branch_first_packet(packet)
                and branch == _IDLE_BASELINE_BRANCH):
            raise AdapterStop(
                PACKET_BRANCH_MISMATCH,
                f"checked-out branch {branch!r} != packet branch "
                f"{packet['branch']!r}")

    if packet_state == PACKET_STATE_CONSUMED:
        # HR-05 bounded correction: a consumed packet is terminal.  The stale
        # starting head may not gate the two remaining terminal actions, and no
        # head equality may re-open packet authority.
        return {
            "head": head,
            "branch": branch,
            "remote_head": None,
            "checkout": "attached" if branch else "detached",
            "accepted_control_plane_commit": None,
            "accepted_fingerprint": None,
            "packet_control_plane_stale": None,
            "worktree_control_plane_stale": None,
            "packet_state": PACKET_STATE_CONSUMED,
        }

    remote = resolver(repo, packet["branch"])
    if not remote:
        # #2776 round-2: for a branch-first SOURCE carrier the remote branch does
        # not exist yet (the first authorized push creates it), so absence is
        # legal exactly here and the local HEAD equality above is the binding.
        if not is_branch_first_packet(packet):
            raise AdapterStop(
                PACKET_HEAD_MISMATCH,
                f"remote branch {packet['branch']!r} is unreadable (fail closed)")
    elif remote.strip().lower() != expected:
        raise AdapterStop(
            PACKET_HEAD_MISMATCH,
            f"remote branch head {remote.strip()} != expected {expected}")

    snapshot = reader(repo, packet["accepted_control_plane_commit"],
                      accepted_ref)
    if snapshot.get("packet_control_plane_stale") is True:
        raise AdapterStop(
            CONTROL_PLANE_STALE,
            "packet accepted_control_plane_commit is no longer the accepted "
            "control plane; Owner must refresh the packet")
    return {
        "head": head,
        "branch": branch,
        "remote_head": (remote or "").strip(),
        "checkout": "attached" if branch else "detached",
        "packet_state": PACKET_STATE_ALIGNED,
        "accepted_control_plane_commit": snapshot.get("accepted_commit"),
        "accepted_fingerprint": snapshot.get("accepted_fingerprint"),
        "packet_control_plane_stale": snapshot.get("packet_control_plane_stale"),
        "worktree_control_plane_stale": snapshot.get(
            "worktree_control_plane_stale"),
    }


def run_stage_guard(stage: str, packet: dict, *, repo: Path,
                    fence_token: str | None = None,
                    accepted_ref: str = DEFAULT_ACCEPTED_REF,
                    remote_head_resolver=None,
                    snapshot_reader=None,
                    packet_state: str = PACKET_STATE_ALIGNED,
                    local_ref_resolver=None) -> dict:
    """Re-run the guard for one stage (``entry`` / ``pre-write`` / ``pre-push``)."""
    if stage not in STAGES:
        raise AdapterStop(PACKET_INVALID, f"unknown stage {stage!r}")
    facts = validate_packet_binding(
        packet, repo=repo, accepted_ref=accepted_ref,
        remote_head_resolver=remote_head_resolver,
        snapshot_reader=snapshot_reader,
        allow_local_advance=stage in ("pre-write", "pre-push"),
        packet_state=packet_state,
        local_ref_resolver=local_ref_resolver)
    # #2926 §8.2: the writer fence guards mutation authority.  A NON_SOURCE
    # assignment has zero mutation authority, so it is never asked to hold one.
    if stage in ("pre-write", "pre-push") and not is_non_source_packet(packet):
        require_fence(repo, fence_token)
    facts["stage"] = stage
    return facts


# ---------------------------------------------------------------------------
# local-only writer fence (``.git/``, untracked, never canonical state)
# ---------------------------------------------------------------------------
def fence_path(repo: Path) -> Path:
    base = git_dir(repo)
    if base is None:
        raise AdapterStop(WORKSPACE_FENCE_UNKNOWN,
                          "workspace is not a git checkout")
    return base / FENCE_FILENAME


def read_fence(repo: Path) -> dict | None:
    path = fence_path(repo)
    if not path.exists():
        return None
    try:
        record = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        raise AdapterStop(
            WORKSPACE_FENCE_UNKNOWN,
            f"writer fence is unreadable ({exc}); Owner action required, "
            "no silent takeover") from exc
    if not isinstance(record, dict) or not record.get("token"):
        raise AdapterStop(
            WORKSPACE_FENCE_UNKNOWN,
            "writer fence is malformed; Owner action required, no silent takeover")
    return record


def acquire_fence(repo: Path, token: str | None = None) -> str:
    """Acquire the single writer token for this mutable workspace."""
    existing = read_fence(repo)
    if existing is not None:
        if token and existing["token"] == token:
            return existing["token"]
        raise AdapterStop(
            WORKSPACE_FENCE_HELD,
            f"workspace already fenced by token {existing['token'][:8]}… "
            f"(pid={existing.get('pid')}, host={existing.get('host')}); a "
            "second independent writer must not mutate this workspace")
    issued = token or uuid.uuid4().hex
    record = {
        "schema": FENCE_SCHEMA,
        "token": issued,
        "pid": os.getpid(),
        "host": os.environ.get("COMPUTERNAME") or os.environ.get("HOSTNAME") or "",
        "acquired_at": _utcnow(),
    }
    path = fence_path(repo)
    path.write_text(json.dumps(record, ensure_ascii=False, sort_keys=True),
                    encoding="utf-8")
    return issued


def require_fence(repo: Path, token: str | None) -> str:
    existing = read_fence(repo)
    if existing is None:
        raise AdapterStop(WORKSPACE_FENCE_HELD,
                          "no writer fence is held for this workspace")
    if not token or existing["token"] != token:
        raise AdapterStop(WORKSPACE_FENCE_HELD,
                          "writer fence token mismatch (release/acquire first)")
    return existing["token"]


def release_fence(repo: Path, token: str | None) -> None:
    existing = read_fence(repo)
    if existing is None:
        raise AdapterStop(WORKSPACE_FENCE_UNKNOWN,
                          "no writer fence to release")
    if not token or existing["token"] != token:
        raise AdapterStop(WORKSPACE_FENCE_HELD,
                          "release requires the issuing token (no silent steal)")
    fence_path(repo).unlink()


def release_own_fence(repo: Path, owned_token: str | None) -> str:
    """Release ONLY the fence this invocation itself acquired (F13).

    #2770 epoch-13 F13 ``own_fence_terminal_cleanup``: a terminal fail-closed
    exit must not strand the token this invocation acquired, or the workspace
    self-locks and only an Owner-side intervention can recover it (the exact
    packet-009 defect).  Ownership is proven by **exact token equality** against
    the live fence record, so a foreign, stale or already-released fence is never
    stolen or removed; the outcome is returned as machine-readable evidence.

    Returns one of ``no-own-token`` / ``already-released`` /
    ``foreign-fence-preserved`` / ``released``.
    """
    if not owned_token:
        return "no-own-token"
    existing = read_fence(repo)
    if existing is None:
        return "already-released"
    if existing.get("token") != owned_token:
        # Never release a fence this invocation did not acquire.
        return "foreign-fence-preserved"
    fence_path(repo).unlink()
    return "released"


def _utcnow() -> str:
    import datetime

    return datetime.datetime.now(datetime.timezone.utc).isoformat()


# ---------------------------------------------------------------------------
# command classification (never executes anything)
# ---------------------------------------------------------------------------
def _deny(reason: str):
    return ("FORBIDDEN_MUTATION", reason)


def _require_mutation_binding(command_class: str, stage: str,
                              token: str | None, repo: Path,
                              packet: dict | None = None) -> None:
    """Bind a mutation-capable child to the right stage and live writer fence.

    R2 P0 ``5710996285`` finding B: a tracked-file/ref-mutating command must never
    run at ``stage=entry`` and must never run without this invocation holding the
    workspace writer fence, so ``mutation_authority`` can no longer stay false
    while a mutating child is actually allowed.

    #2926 §8.2: for a NON_SOURCE_VALIDATION assignment the denial is stronger and
    unconditional - no stage and no fence can ever admit a mutation class, because
    the carrier carries zero tracked source/ref mutation authority.
    """
    if command_class not in _PRIVILEGED_MUTATION_CLASSES:
        return
    if packet is not None and is_non_source_packet(packet):
        raise AdapterStop(
            NON_SOURCE_MUTATION_FORBIDDEN,
            f"{command_class} command refused: a NON_SOURCE_VALIDATION assignment "
            "carries zero source/ref mutation authority under any stage/fence")
    if stage not in _MUTATION_STAGES:
        raise AdapterStop(
            COMMAND_DENIED,
            f"{command_class} command refused at stage={stage}: mutation is only "
            f"authorized at {'/'.join(_MUTATION_STAGES)}")
    if not token:
        raise AdapterStop(
            COMMAND_DENIED,
            f"{command_class} command refused without this invocation's writer "
            "fence token")
    require_fence(repo, token)


def classify_command(argv, packet: dict, *, repo: Path | None = None):
    """Return ``(class, reason)`` for one candidate command."""
    parts = [str(part) for part in argv]
    command_class, reason = _classify_command_inner(parts, packet, repo)
    return _enforce_executable_policy(command_class, reason, parts, packet)


def _classify_command_inner(parts, packet: dict, repo: Path | None):
    if not parts or not parts[0].strip():
        return _deny("empty command")
    head = Path(parts[0]).name.lower()
    tail = parts[1:]
    joined = " ".join(parts)

    if "<<" in joined or "<<<" in joined:
        return _deny("here-document / stdin script form")
    if re.search(r"(?i)(^|[\s;&|])iex([\s;&|]|$)|invoke-expression|"
                 r"-encodedcommand|\bpowershell\s+-enc\b", joined):
        return _deny("dynamic / encoded shell execution")

    if head in _PYTHON_BASENAMES:
        return _classify_python(parts, tail, repo, packet)
    if head == "git":
        return _classify_git(parts, tail, packet)
    if head == "gh":
        return _classify_gh(parts, tail, packet)
    if head in _SHELL_BASENAMES:
        if any(flag in [a.lower() for a in tail] for flag in _DYNAMIC_SHELL_FLAGS):
            return _deny(f"dynamic command string via {head}")
        return _deny(f"unmaintained shell/script entry {head}")
    if head.endswith(_HELPER_SUFFIXES):
        return _deny(f"directly executed script form {head}")
    if head in _VALIDATION_BASENAMES:
        return (CLASS_BUILD_TEST, f"maintained build/test tool {head}")
    if head in _FIND_BASENAMES:
        if any(flag in tail for flag in _FIND_MUTATING_FLAGS):
            return _deny("find with a mutating action")
        return (CLASS_READ, f"enumerated read-only command {head}")
    if head in _READ_BASENAMES:
        return (CLASS_READ, f"enumerated read-only command {head}")
    # Default-deny: an unknown executable is not inherently read-only
    # (node -e / perl -e / ruby -e / copy / delete utilities can mutate the
    # workspace).  Only enumerated read-only tools and the explicitly handled
    # maintained tool families above may execute.
    return _deny(f"unknown executable {head} (default-deny)")


def _path_arguments(argv) -> list[str]:
    """Path-like non-flag arguments of one command (allowed_files policy input)."""
    targets: list[str] = []
    for arg in [str(part) for part in argv[1:]]:
        if arg.startswith("-"):
            continue
        if "/" in arg or "\\" in arg or _SOURCE_SUFFIX.search(arg):
            targets.append(arg)
    return targets


def _matches_allowed_file(path: str, allowed: tuple[str, ...]) -> bool:
    import fnmatch
    import posixpath

    normalized = posixpath.normpath(str(path).replace("\\", "/"))
    for entry in allowed:
        pattern = str(entry).replace("\\", "/").strip()
        if not pattern:
            continue
        if normalized == pattern or fnmatch.fnmatch(normalized, pattern):
            return True
        if pattern.endswith("/") and normalized.startswith(pattern):
            return True
        if pattern.endswith("/**"):
            prefix = pattern[:-3].rstrip("/") + "/"
            if normalized.startswith(prefix):
                return True
    return False


def _enforce_executable_policy(command_class, reason, parts, packet):
    """Make `allowed_files` / `allowed_maintained_tools` executable policy (F1).

    A packet that authorizes no maintained tool, or no file surface, cannot have
    its declared scope bypassed by simply invoking a tracked tool: the mutation
    surface is refused before any child is spawned.
    """
    if command_class not in _PRIVILEGED_MUTATION_CLASSES:
        return (command_class, reason)
    tools = tuple(str(tool) for tool in (packet.get("allowed_maintained_tools") or ()))
    allowed_files = tuple(str(entry) for entry in (packet.get("allowed_files") or ()))
    invocation = " ".join(parts)
    if command_class != CLASS_EDIT:
        return (command_class, reason)
    if not tools:
        return _deny(
            "packet authorizes no maintained tool "
            "(allowed_maintained_tools is empty)")
    if not any(tool and tool in invocation for tool in tools):
        return _deny(
            "maintained tool is not in the packet's allowed_maintained_tools")
    if not allowed_files:
        return _deny(
            "packet declares no allowed_files; the EDIT surface is not authorized")
    targets = _path_arguments(parts)
    if not targets:
        return _deny(
            "EDIT command carries no file target for allowed_files enforcement")
    if not all(_matches_allowed_file(target, allowed_files) for target in targets):
        return _deny("EDIT target is outside the packet's allowed_files")
    return (command_class, reason)


def _is_authorized_read_only_validator(script: str, packet: dict | None) -> bool:
    """#2928 §9: an EXACT packet-authorized read-only governance checker.

    The path must be listed verbatim in this packet's
    ``allowed_maintained_tools``, live in the governance tool directory and be a
    ``check_*`` entry point.  Only those accepted read-only validators are
    reclassified for a NON_SOURCE validation assignment; arbitrary tracked Python
    keeps its EDIT/default-denied classification.
    """
    if not packet:
        return False
    normalized = str(script or "").strip().replace("\\", "/")
    allowed = tuple(str(tool).strip().replace("\\", "/")
                    for tool in (packet.get("allowed_maintained_tools") or ()))
    if normalized not in allowed:
        return False
    # #2928 §7 (generation-2): BOTH the packet authorization and membership of
    # the canonical exact read-only validator surface are required.  Naming such
    # as ``check_*.py`` never infers read-only safety by itself.
    return normalized in _ACCEPTED_READ_ONLY_VALIDATORS


def _classify_python(parts, tail, repo: Path | None, packet: dict | None = None):
    if "-c" in tail:
        return _deny("python -c inline script")
    if "-m" in tail:
        index = tail.index("-m")
        module = tail[index + 1] if index + 1 < len(tail) else ""
        if module in _MAINTAINED_PYTHON_MODULES:
            return (CLASS_BUILD_TEST,
                    f"maintained python module {module}")
        return _deny(f"python -m {module or '<missing>'} is not a maintained tool")
    script = next((arg for arg in tail if not arg.startswith("-")), None)
    if not script:
        return _deny("python child without a maintained script")
    if not script.endswith(".py"):
        return _deny(f"python child target {script!r} is not a .py tool")
    if repo is None or not tracked_file(repo, script):
        return _deny(
            f"{script!r} is not a maintained (git-tracked) tool; generated or "
            "temporary helpers are forbidden (temporary_helper_budget)")
    if _is_authorized_read_only_validator(script, packet):
        return (CLASS_BUILD_TEST,
                f"packet-authorized read-only governance validator {script}")
    return (CLASS_EDIT, f"maintained python tool {script}")


def _classify_git(parts, tail, packet: dict):
    subcommand = next((arg for arg in tail if not arg.startswith("-")), "")
    if subcommand in _GIT_READ_SUBCOMMANDS:
        return (CLASS_VCS_READ, f"git {subcommand} (read/inspect)")
    if subcommand in _GIT_FORBIDDEN_SUBCOMMANDS:
        return _deny(f"git {subcommand} is not delegated to the Local Agent")
    if subcommand not in _GIT_WRITE_SUBCOMMANDS:
        return _deny(f"unclassified git subcommand {subcommand or '<missing>'!r}")
    if subcommand == "push":
        lowered = [arg.lower() for arg in tail]
        for flag in _PUSH_FORBIDDEN_FLAGS:
            if flag in lowered:
                return _deny(f"git push {flag} (force/delete) is forbidden")
        if any(arg.startswith("+") for arg in tail):
            return _deny("git push with a forced refspec is forbidden")
        if not packet.get("allow_push"):
            return _deny("packet does not authorize push")
        if not _push_targets_branch(tail, packet["branch"]):
            return _deny(
                f"git push must target the packet branch {packet['branch']!r}")
        return (CLASS_VCS_WRITE, "packet-authorized fast-forward push")
    if not packet.get("allow_commit"):
        return _deny(f"packet does not authorize git {subcommand}")
    return (CLASS_VCS_WRITE, f"packet-authorized git {subcommand}")


def _push_targets_branch(tail, branch: str) -> bool:
    for arg in tail:
        if arg.startswith("-"):
            continue
        candidate = arg.split(":")[-1]
        candidate = candidate.removeprefix("refs/heads/")
        if candidate == branch:
            return True
    return False


def _classify_gh(parts, tail, packet: dict):
    """Default-deny `gh` classification (F1 / R2 P0 `5710996285`).

    Raw mutation capability must never fall through as a read: `gh api`
    POST/PATCH/PUT/DELETE and the repo/workflow/release/project/secret/lifecycle
    families are Owner authority, not Local Adapter capability.
    """
    lowered = [str(arg).lower() for arg in tail]
    head = lowered[0] if lowered else ""
    if head == "api":
        if _gh_api_is_read_only(tail[1:]):
            return (CLASS_VCS_READ, "gh api read-only GET inspection")
        return _deny("raw gh api mutation is Owner authority")
    if head in _GH_READ_FAMILIES:
        if any(arg in _GH_EVIDENCE_RETURN for arg in lowered):
            numbers = [arg for arg in tail if arg.isdigit()]
            carrier = {str(packet.get("issue")) if packet.get("issue") else "",
                       str(packet.get("pr")) if packet.get("pr") else ""}
            if numbers and all(number in carrier for number in numbers):
                return (CLASS_VCS_WRITE,
                        "evidence return to the packet carrier")
            return _deny(
                "gh comment is limited to the packet carrier evidence return")
        if any(arg in _GH_MUTATING for arg in lowered):
            return _deny("gh lifecycle mutation is Owner authority")
        if any(arg in _GH_READ_SUBCOMMANDS for arg in lowered):
            return (CLASS_VCS_READ, "gh read-only inspection")
        return _deny(f"unclassified gh {head} subcommand")
    return _deny(
        f"gh {head or '?'} is Owner authority, not Local Adapter capability")


def _gh_api_is_read_only(tail) -> bool:
    """`gh api` counts as a read only when it is an explicit body-less GET."""
    methods: list[str] = []
    arguments = [str(arg) for arg in tail]
    for index, arg in enumerate(arguments):
        lowered = arg.lower()
        if lowered in _GH_API_BODY_FLAGS:
            return False
        if lowered in _GH_API_METHOD_FLAGS:
            if index + 1 >= len(arguments):
                return False
            methods.append(arguments[index + 1].lower())
    return all(method == "get" for method in methods)


def command_requires_no_progress_limit(command_class: str) -> float | None:
    """Control-plane reads keep the frozen ``<3s`` no-progress predicate."""
    if command_class == CLASS_VCS_READ:
        return CONTROL_PLANE_NO_PROGRESS_SECONDS
    return None


def execute_command(argv, command_class: str, *, repo: Path,
                    deadline: float) -> obs.ObservableResult:
    """Execute one allowed child through the maintained observable runner."""
    return obs.run_observable(
        [str(part) for part in argv],
        step_id=f"adapter-{command_class.lower()}",
        cwd=str(repo),
        timeout=deadline,
        no_progress_limit=command_requires_no_progress_limit(command_class),
        command_summary=" ".join(str(part) for part in argv),
    )


# ---------------------------------------------------------------------------
# adapter entry
# ---------------------------------------------------------------------------
def _evidence(**payload) -> dict:
    base = {
        "schema": "huayan.local-execution-adapter/v1",
        "ok": False,
        "code": "",
        "detail": "",
        "stage": "entry",
        "packet_id": "",
        "packet_issue": None,
        "packet_branch": "",
        "expected_remote_head": "",
        "writer_id": "",
        "workspace_id": "",
        "lease_id": "",
        "assignment": "",
        "head": "",
        "branch": None,
        "checkout": "",
        "remote_head": "",
        "accepted_control_plane_commit": "",
        "accepted_fingerprint": "",
        "packet_control_plane_stale": None,
        "worktree_control_plane_stale": None,
        "fence": {"state": "released", "token": ""},
        "packet_state": PACKET_STATE_ALIGNED,
        "post_push_cleanup": "",
        "temporary_helper_budget": 0,
        "command": {"argv": [], "class": "", "reason": ""},
        "child": {},
        "mutation_authority": False,
        "lifecycle_authority": False,
        "temporary_helpers_created": 0,
    }
    base.update(payload)
    return base


def _print_evidence(payload: dict) -> None:
    print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)


def _guard_facts_into(payload: dict, packet: dict, facts: dict) -> dict:
    payload["packet_id"] = packet["packet_id"]
    payload["packet_issue"] = packet.get("issue")
    kind = packet_carrier_kind(packet)
    payload["carrier_kind"] = kind
    if kind == "NON_SOURCE_VALIDATION":
        # #2926: a non-source packet carries no SOURCE-only branch/head facts, so
        # the evidence projection must never index them.
        payload["packet_branch"] = None
        payload["expected_remote_head"] = None
        payload["packet_truth_ref"] = packet["truth_ref"]
        payload["packet_truth_head"] = packet["truth_head"]
    else:
        payload["packet_branch"] = packet["branch"]
        payload["expected_remote_head"] = packet["expected_remote_head"]
    payload["accepted_control_plane_commit"] = packet[
        "accepted_control_plane_commit"]
    payload["temporary_helper_budget"] = packet["temporary_helper_budget"]
    payload.update({key: facts.get(key) for key in (
        "head", "branch", "checkout", "remote_head",
        "accepted_control_plane_commit", "accepted_fingerprint",
        "packet_control_plane_stale", "worktree_control_plane_stale")})
    return payload


def _is_push_command(argv) -> bool:
    return (len(argv) >= 2 and str(argv[0]).lower() in {"git", "git.exe"}
            and str(argv[1]).lower() == "push")


def _post_push_terminal_cleanup(worktree: Path, token: str | None,
                                payload: dict, packet: dict) -> None:
    """HR-05 item 2: a successful packet-authorized push releases the fence.

    The release happens **inside the same adapter invocation** as the push, so
    no later step has to re-enter through the (now stale) packet starting head.
    """
    if not packet.get("stop_after_push"):
        return
    if not token:
        payload["post_push_cleanup"] = "no-fence-token"
        return
    try:
        release_fence(worktree, token)
    except AdapterStop as stop:
        payload["post_push_cleanup"] = f"failed:{stop.code}"
        raise AdapterStop(
            stop.code,
            f"post-push terminal cleanup failed: {stop.detail}") from stop
    payload["fence"] = {"state": "released", "token": ""}
    payload["post_push_cleanup"] = "writer-fence-released"
    print("PROGRESS post-push terminal cleanup: writer fence released",
          flush=True)


def _return_evidence(args, packet: dict, worktree: Path, payload: dict) -> None:
    """Return the local evidence to the packet carrier through the adapter."""
    carrier = packet.get("pr") or packet.get("issue")
    if not carrier:
        raise AdapterStop(
            PACKET_INVALID,
            "packet declares no carrier (pr/issue) for the evidence return")
    kind = "pr" if packet.get("pr") else "issue"
    argv = ["gh", kind, "comment", str(carrier),
            "--body-file", str(args.return_evidence)]
    command_class, reason = classify_command(argv, packet, repo=worktree)
    payload["command"] = {"argv": argv, "class": command_class, "reason": reason}
    if command_class == "FORBIDDEN_MUTATION":
        raise AdapterStop(COMMAND_DENIED, reason)
    print(f"PROGRESS evidence return: {reason}", flush=True)
    result = execute_command(argv, command_class, repo=worktree,
                            deadline=DEFAULT_WALL_DEADLINE_SECONDS)
    payload["child"] = {
        "rc": result.rc,
        "classification": result.classification,
        "elapsed": round(result.elapsed, 3),
        "stalled": result.stalled,
        "timed_out": result.timed_out,
    }
    if result.stalled or result.timed_out or result.rc != 0:
        raise AdapterStop(
            EVIDENCE_RETURN_FAILED,
            f"evidence return failed (rc={result.rc}, "
            f"{result.classification})")


def run_consumed_terminal(args, packet: dict, worktree: Path,
                          payload: dict) -> int:
    """Terminal actions of a consumed packet: zero child, zero mutation.

    Only the deterministic writer-fence release and the evidence return to the
    packet carrier survive; nothing re-opens packet mutation authority.
    """
    if args.run or args.acquire_fence or args.stage in ("pre-write", "pre-push"):
        raise AdapterStop(
            PACKET_CONSUMED,
            "packet already consumed by its authorized push (stop_after_push): a "
            "consumed packet authorizes no child execution and no mutation")
    if args.release_fence:
        release_fence(worktree, args.release_fence)
        payload["fence"] = {"state": "released", "token": ""}
        print("PROGRESS consumed terminal: writer fence released", flush=True)
    elif args.return_evidence:
        existing = read_fence(worktree)
        payload["fence"] = {
            "state": "held" if existing else "released",
            "token": (existing or {}).get("token", ""),
        }
    if args.return_evidence:
        _return_evidence(args, packet, worktree, payload)
        payload["fence"] = {"state": "released", "token": ""}
        print("PROGRESS consumed terminal: evidence returned to the carrier",
              flush=True)
    payload["ok"] = True
    payload["code"] = PACKET_CONSUMED
    payload["mutation_authority"] = False
    payload["lifecycle_authority"] = False
    if args.release_fence or args.return_evidence:
        payload["detail"] = "consumed terminal: " + "+".join(
            name for name, flag in (("release-fence", args.release_fence),
                                    ("return-evidence", args.return_evidence))
            if flag)
        _print_evidence(payload)
        print("DONE local-execution-adapter", flush=True)
        return 0
    payload["detail"] = "consumed packet; zero child execution, zero mutation"
    _print_evidence(payload)
    print(f"DONE local-execution-adapter {PACKET_CONSUMED}", flush=True)
    return EXIT_PACKET_CONSUMED


def run_local_execution_adapter(argv=None, *, repo=None,
                                assignment_acquirer=None) -> int:
    """Single canonical entry: resolve -> guard -> fence -> classify -> run.

    ``assignment_acquirer`` is an explicit seam for the outer Worker continuity
    entry (#2776): it may supply an acquired READY-task Assignment only when the
    canonical CURRENT assignment readback proves there is none.  It is never a
    lifecycle loop and never enabled implicitly.
    """
    args = parse_args(sys.argv[1:] if argv is None else argv)
    worktree = Path(repo or args.repo).resolve()
    payload = _evidence(stage=args.stage)
    #: F13: the token THIS invocation acquired (only ``--acquire-fence`` makes a
    #: token ours; a caller-supplied ``--fence-token``/``--release-fence`` is an
    #: assertion about someone else's fence and must never be released here.
    owned_token: str | None = None

    def _terminal_own_fence_cleanup() -> None:
        """Release our own fence on a terminal exit; never steal a foreign one."""
        outcome = release_own_fence(worktree, owned_token)
        payload["own_fence_cleanup"] = outcome
        if outcome == "released":
            payload["fence"] = {"state": "released", "token": ""}
        print(f"PROGRESS own-fence terminal cleanup: {outcome}", flush=True)

    if args.provision_executor_identity:
        return run_identity_provisioning(args, worktree, payload)
    print("START local-execution-adapter", flush=True)
    print("PROGRESS resolve the single Owner-prepared packet", flush=True)
    try:
        packet, source = resolve_packet(
            args.packet_file, repo=worktree, writer_id=args.writer_id,
            workspace_id=args.workspace_id, lease_id=args.lease_id,
            assignment_generation=args.assignment_generation,
            assignment_acquirer=assignment_acquirer)
        print(f"PROGRESS packet {packet['packet_id']} from {source}", flush=True)
        payload = _guard_facts_into(payload, packet, {})
        assignment = validate_executor_assignment(
            packet, writer_id=args.writer_id, workspace_id=args.workspace_id,
            lease_id=args.lease_id,
            assignment_generation=args.assignment_generation)
        payload.update(assignment)
        print(
            "PROGRESS packet assignment matched "
            f"writer={assignment['writer_id']} "
            f"workspace={assignment['workspace_id']} "
            f"lease={assignment['lease_id'][:12]} "
            f"lease_source={assignment['lease_source']} "
            f"generation={assignment['assignment_generation']}", flush=True)
        # #2928 §7/§8: a packet resolved from the canonical assignment readback is
        # the GENERIC Developer entry, so the exact checkout is materialized
        # mechanically here.  An explicit ``--packet-file`` invocation keeps the
        # pre-#2928 behaviour unless it opts in, so no existing caller changes.
        if (args.materialize_exact_checkout
                or str(source).startswith(("pr:", "issue:"))):
            # #2928 §4: the read-only pre-guard proves repository identity,
            # control-plane freshness and a legal starting state BEFORE any
            # bounded fetch/checkout can touch checkout or tracking state.
            payload["pre_materialization"] = pre_materialization_guard(
                packet, repo=worktree, accepted_ref=args.accepted_ref)
            transition = materialize_exact_checkout(packet, repo=worktree)
            payload["materialization"] = transition
            print("PROGRESS materialize exact checkout "
                  f"{transition['transition']}", flush=True)
        state = classify_branch_movement(packet, repo=worktree)
        payload["packet_state"] = state
        print(f"PROGRESS packet state {state}", flush=True)
        if state == PACKET_STATE_DIVERGED:
            # #2926: the diverged message is kind-aware - a NON_SOURCE packet has
            # no SOURCE branch/head facts to index.
            raise AdapterStop(
                PACKET_HEAD_MISMATCH,
                (f"non-source truth {packet.get('truth_ref')}@"
                 f"{packet.get('truth_head')} is not provable at entry (fail closed)"
                 if is_non_source_packet(packet) else
                 f"branch {packet['branch']!r} is neither on the packet starting "
                 f"head {packet['expected_remote_head']} nor a fast-forward "
                 "advance of it (fail closed)"))
        if state == PACKET_STATE_CONSUMED:
            return run_consumed_terminal(args, packet, worktree, payload)
        facts = validate_packet_binding(
            packet, repo=worktree, accepted_ref=args.accepted_ref,
            allow_local_advance=args.stage in ("pre-write", "pre-push"),
            packet_state=state)
        payload = _guard_facts_into(payload, packet, facts)
        print(
            "PROGRESS entry guard PACKET-OK "
            f"head={str(facts['head'])[:12]} "
            f"packet_stale={facts['packet_control_plane_stale']}", flush=True)

        token = args.fence_token or args.release_fence
        if args.acquire_fence:
            token = acquire_fence(worktree, args.fence_token)
            owned_token = token
            print("PROGRESS writer fence acquired", flush=True)
        elif token:
            require_fence(worktree, token)
        else:
            existing = read_fence(worktree)
            payload["fence"] = {
                "state": "held" if existing else "released",
                "token": (existing or {}).get("token", ""),
            }
        if token:
            payload["fence"] = {"state": "held", "token": token}
            # #2926 §8.2: a NON_SOURCE_VALIDATION assignment keeps zero mutation
            # authority even while a writer fence happens to be held.
            payload["mutation_authority"] = not is_non_source_packet(packet)

        facts = run_stage_guard(args.stage, packet, repo=worktree,
                                fence_token=token,
                                accepted_ref=args.accepted_ref)
        payload = _guard_facts_into(payload, packet, facts)
        payload["ok"] = True
        payload["code"] = "PACKET-OK"
        payload["detail"] = f"packet bound to this checkout at stage {args.stage}"

        if args.run:
            command_class, reason = classify_command(
                args.run, packet, repo=worktree)
            payload["command"] = {"argv": list(args.run),
                                  "class": command_class, "reason": reason}
            if command_class == "FORBIDDEN_MUTATION":
                raise AdapterStop(COMMAND_DENIED, reason)
            _require_mutation_binding(command_class, args.stage, token, worktree, packet)
            print(f"PROGRESS run {command_class}: {reason}", flush=True)
            result = execute_command(
                args.run, command_class, repo=worktree,
                deadline=args.wall_deadline_seconds or packet[
                    "wall_deadline_seconds"])
            payload["child"] = {
                "rc": result.rc,
                "classification": result.classification,
                "elapsed": round(result.elapsed, 3),
                "stalled": result.stalled,
                "timed_out": result.timed_out,
            }
            if result.stalled or result.timed_out:
                raise AdapterStop(
                    CHILD_HARD_STOP,
                    f"child {result.classification} "
                    f"(stalled={result.stalled}, timed_out={result.timed_out})")
            if result.rc == 0 and _is_push_command(args.run):
                _post_push_terminal_cleanup(worktree, token, payload, packet)
            if result.rc != 0:
                payload["ok"] = False
                payload["code"] = "CHILD-EXIT-NONZERO"
                payload["detail"] = f"child exited with rc={result.rc}"
                # F13: the child has already terminated, so nothing can still be
                # mutating; a non-zero child is a terminal fail-closed exit and
                # must not strand the token this invocation acquired.
                _terminal_own_fence_cleanup()
                _print_evidence(payload)
                print("FAIL local-execution-adapter", flush=True)
                return result.rc

        if args.release_fence:
            release_fence(worktree, args.release_fence)
            payload["fence"] = {"state": "released", "token": ""}
            print("PROGRESS writer fence released", flush=True)

        # Evidence return is an explicit packet-authorized terminal action on
        # an aligned packet as well as on a consumed packet.  Do not silently
        # ignore --return-evidence after the normal stage guard.
        if args.return_evidence:
            _return_evidence(args, packet, worktree, payload)

        _print_evidence(payload)
        print("DONE local-execution-adapter", flush=True)
        return 0
    except AdapterStop as stop:
        payload["ok"] = False
        payload["code"] = stop.code
        payload["detail"] = stop.detail
        payload["mutation_authority"] = False
        payload["lifecycle_authority"] = False
        # F13: every terminal fail-closed exit (head/packet drift, command
        # denial, validation or evidence failure, child hard stop) releases the
        # exact token this invocation acquired; a foreign/stale fence is kept.
        _terminal_own_fence_cleanup()
        _print_evidence(payload)
        print(f"FAIL {stop.code} {stop.detail}", flush=True)
        return stop.exit_code
    except OSError as exc:  # pragma: no cover - unexpected filesystem failure
        payload["ok"] = False
        payload["code"] = WORKSPACE_FENCE_UNKNOWN
        payload["detail"] = f"adapter I/O failure: {exc}"
        _terminal_own_fence_cleanup()
        _print_evidence(payload)
        print(f"FAIL {payload['code']} {payload['detail']}", flush=True)
        return EXIT_FENCE_UNKNOWN


def _env_assignment_generation() -> int | None:
    """Optional caller generation assertion from the maintained environment.

    A non-numeric value is treated as "not asserted" (the canonical packet epoch
    is then adopted), so only an explicit assertion can ever fail closed.
    """
    raw = (os.environ.get(ASSIGNMENT_GENERATION_ENV_VAR) or "").strip()
    return int(raw) if raw.isdigit() else None


def parse_args(argv=None):
    parser = argparse.ArgumentParser(
        prog="local_execution_adapter",
        description=(
            "ONE canonical Local Execution Adapter: resolve the single Owner "
            "packet, guard control-plane/branch/head, fence the mutable "
            "workspace, classify commands, run allowed children observably."),
    )
    parser.add_argument("--repo", default=".", help="Repo working tree")
    parser.add_argument("--packet-file",
                        default=os.environ.get(PACKET_ENV_VAR),
                        help="Canonical PR body containing the packet marker "
                             "(``-`` reads stdin)")
    parser.add_argument("--stage", choices=STAGES, default="entry")
    parser.add_argument("--writer-id", default=os.environ.get(WRITER_ID_ENV_VAR),
                        help="Pre-provisioned Local writer identity")
    parser.add_argument("--workspace-id",
                        default=os.environ.get(WORKSPACE_ID_ENV_VAR),
                        help="Pre-provisioned mutable workspace identity")
    parser.add_argument("--lease-id",
                        default=os.environ.get(LEASE_ID_ENV_VAR),
                        help="Owner-issued assignment lease identity (optional: "
                             "the canonical CURRENT packet supplies it when the "
                             "stable writer+workspace identity discovers the "
                             "assignment)")
    parser.add_argument("--assignment-generation",
                        type=int, default=_env_assignment_generation(),
                        help="Optional caller assertion of the Owner-rotated "
                             "assignment generation; when supplied it must match "
                             "the canonical CURRENT packet or fail closed")
    parser.add_argument("--accepted-ref", default=DEFAULT_ACCEPTED_REF)
    parser.add_argument("--materialize-exact-checkout", action="store_true",
                        help="#2928: from a clean idle state mechanically enter "
                             "the EXACT packet checkout (SOURCE branch@head or "
                             "NON_SOURCE truth_ref@truth_head) before the entry "
                             "guard; nothing is invented and a dirty/foreign-"
                             "fence/wrong-head state fails closed")
    parser.add_argument("--fence-token", default=None)
    parser.add_argument("--acquire-fence", action="store_true")
    parser.add_argument("--release-fence", default=None, metavar="TOKEN")
    parser.add_argument("--provision-executor-identity", action="store_true",
                        help="Explicit bounded Owner-authorized setup: bind the "
                             "stable writer/workspace identity to THIS physical "
                             "workspace as a local Git-metadata capability "
                             "(never lease/generation, never tracked state)")
    parser.add_argument("--replace-executor-identity", action="store_true",
                        help="Allow replacing an already provisioned local "
                             "executor identity (explicit re-provisioning)")
    parser.add_argument("--wall-deadline-seconds", type=float, default=None)
    parser.add_argument("--return-evidence", default=None, metavar="FILE",
                        help="Return local evidence to the packet carrier "
                             "(allowed in the consumed terminal too)")
    parser.add_argument("--run", nargs=argparse.REMAINDER, default=None,
                        help="Classify and execute one maintained command")
    return parser.parse_args([] if argv is None else list(argv))


def main(argv=None) -> int:
    return run_local_execution_adapter(sys.argv[1:] if argv is None else argv)


if __name__ == "__main__":
    raise SystemExit(main())
