#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable cross-version entry into the accepted Local Execution Adapter.

This module is a bootstrap ABI, not a second execution adapter.  A compatible
task checkout may be stale, but packet execution semantics and every maintained
ADS Python dependency used by that invocation come from one latest accepted
control-plane commit.

Trust ordering is deliberate:
1. parse the Owner packet locally and bind its repository identity;
2. validate candidate repository identity and deny candidate-local transport
   overrides before any network read capable of selecting executable Authority;
3. forward-only refresh canonical ``origin/main``;
4. project the accepted ``tools/ai-governance`` Python tree through an import
   loader backed only by that accepted Git commit;
5. enter the ONE canonical ``local_execution_adapter``.

No task history/index/product/candidate-governance source mutation, checkout,
merge, rebase, stash, worktree, clone, task selection, Claim/Result or lifecycle
Authority is permitted here.
"""
from __future__ import annotations

import importlib
import importlib.abc
import importlib.util
import json
import os
import re
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Sequence
from urllib.parse import urlsplit

BOOTSTRAP_ABI = "huayan.local-execution-bootstrap/v1"

#: Maintained executor-identity environment names (mirrors the ONE Adapter).
WRITER_ID_ENV_VAR = "HUAYAN_LOCAL_WRITER_ID"
WORKSPACE_ID_ENV_VAR = "HUAYAN_LOCAL_WORKSPACE_ID"
LEASE_ID_ENV_VAR = "HUAYAN_LOCAL_LEASE_ID"
#: #2770 packet-005: optional caller assertion of the Owner-rotated epoch.  It is
#: never required for discovery; when present the accepted Adapter proves it
#: matches the canonical CURRENT packet or fails closed as stale.
ASSIGNMENT_GENERATION_ENV_VAR = "HUAYAN_LOCAL_ASSIGNMENT_GENERATION"
DEFAULT_ACCEPTED_REF = "refs/remotes/origin/main"
PACKET_ENV_VAR = "HUAYAN_LOCAL_EXECUTION_PACKET_FILE"
PACKET_MARKER = "<!-- huayan-local-execution-packet:v1 -->"
PACKET_SCHEMA = "huayan-local-execution-packet/v1"
CANONICAL_REPOSITORY = "skawu/huayan"
GIT_PLUMBING_TIMEOUT_SECONDS = 2.5

# Authority-selecting network Git operations (the ``ls-remote`` advertisement and
# the bounded accepted-object fetch) must not ride the short plumbing bound: the
# observed canonical path takes 4.9-7.4s, so they run under their own explicit,
# fixed wall deadline with engineering margin instead of a machine-derived one.
# While such a child is alive the bootstrap emits canonical liveness strictly
# below the 3s silence invariant, so a healthy multi-second operation is
# observable rather than silent.  A stalled child is terminated and fails closed.
NETWORK_WALL_DEADLINE_SECONDS = 20.0
NETWORK_LIVENESS_INTERVAL_SECONDS = 2.0

ACCEPTED_BOOTSTRAP_UNREADABLE = "ACCEPTED_BOOTSTRAP_UNREADABLE"
ACCEPTED_ADAPTER_INVALID = "ACCEPTED_ADAPTER_INVALID"
ACCEPTED_REF_OVERRIDE_DENIED = "ACCEPTED_REF_OVERRIDE_DENIED"
BOOTSTRAP_PACKET_INVALID = "BOOTSTRAP_PACKET_INVALID"
BOOTSTRAP_REPO_MISMATCH = "BOOTSTRAP_REPO_MISMATCH"
EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE = 30
EXIT_ACCEPTED_ADAPTER_INVALID = 31
EXIT_ACCEPTED_REF_OVERRIDE_DENIED = 35
EXIT_BOOTSTRAP_PACKET_INVALID = 36
EXIT_BOOTSTRAP_REPO_MISMATCH = 37
#: #2935 stages of the accepted Local control-plane projection.
STAGE_PRE_ACTIVATION = "pre-activation"
STAGE_POST_ACTIVATION = "post-activation"
#: #2935: the post-activation development truth could not be selected/read/refreshed.
STAGE_TRUTH_UNAVAILABLE = "STAGE_TRUTH_UNAVAILABLE"
#: #2935: the post-activation development truth is divergent/rewound against main.
STAGE_TRUTH_DIVERGENT = "STAGE_TRUTH_DIVERGENT"
#: #2935 gen2 §6: the accepted-main Registry already carries the F28 strict-Git-Flow
#: contract shape but its ``development_truth_branch`` is missing, blank, non-string
#: or unsupported ⇒ malformed policy: fail closed, never downgrade to pre-activation.
STAGE_POLICY_MALFORMED = "STAGE_POLICY_MALFORMED"
EXIT_STAGE_TRUTH_UNAVAILABLE = 40
EXIT_STAGE_TRUTH_DIVERGENT = 41
EXIT_STAGE_POLICY_MALFORMED = 42
#: #2935 gen2 §6: STRUCTURE markers of the F28 strict-Git-Flow policy shape.  They
#: exist only in the post-activation Registry shape: the genuinely pre-F28 policy
#: carried ``branch_pattern`` / ``default_base`` / ``default_merge_method`` /
#: ``direct_main_write_allowed`` instead, so their presence proves the accepted-main
#: Registry already carries the strict-Git-Flow contract whose development truth
#: must then be declared.
_F28_STRICT_GIT_FLOW_MARKERS = (
    "branch_classes",
    "branch_edges",
    "branch_patterns",
    "canonical_merge_method",
    "forbidden_merge_methods",
    "direct_long_lived_write_allowed",
)
#: Registry path read from the EXACT accepted-main commit (#2935 §7).
REGISTRY_SOURCE_PATH = ".agents/registry.json"
#: The frozen Git-Flow development-truth policy key (#2935 §8).
DEVELOPMENT_TRUTH_POLICY_KEY = "development_truth_branch"

_GOVERNANCE_PREFIX = "tools/ai-governance/"
_DENIED_LOCAL_CONFIG_EXACT = frozenset(
    {
        "core.sshcommand",
        "ssh.variant",
        "remote.origin.proxy",
        "remote.origin.proxyauthmethod",
        "remote.origin.uploadpack",
    }
)


class BootstrapStop(RuntimeError):
    def __init__(self, code: str, detail: str, exit_code: int) -> None:
        super().__init__(detail)
        self.code = code
        self.detail = detail
        self.exit_code = exit_code


def packet_source_declared(argv: Sequence[str] | None = None) -> bool:
    """Whether the invocation expresses Owner-packet execution intent."""
    args = list(argv or ())
    if "--packet-file" in args:
        return True
    return bool(os.environ.get(PACKET_ENV_VAR))


def executor_assignment_argv(argv: Sequence[str] | None = None) -> list[str]:
    """Bounded identity flags for an assignment-only (no packet source) intent.

    #2770 packet-005: the *stable* discovery identity is ``writer_id +
    workspace_id``; the Owner-rotated ``lease_id``/``assignment_generation`` are
    read by the accepted Adapter from the CURRENT carrier packet, so they are
    optional here and must never gate discovery — requiring them would force an
    out-of-band lease relay before the assignment could even be found.  When the
    caller does carry them they are forwarded as a stronger assertion and the
    accepted Adapter proves they match canonically.

    Returns ``[]`` unless a complete stable identity is present from the bounded
    flags or the maintained environment, so a partial identity stays a
    fail-closed no-packet case instead of becoming a half-trusted intent.  No
    packet body is ever taken from session/cache/local stale files.
    """
    args = list(argv or ())

    def _value(flag: str, env: str) -> str:
        return (_arg_value(args, flag) or os.environ.get(env) or "").strip()

    writer = _value("--writer-id", WRITER_ID_ENV_VAR)
    workspace = _value("--workspace-id", WORKSPACE_ID_ENV_VAR)
    if not (writer and workspace):
        return []
    bounded = ["--writer-id", writer, "--workspace-id", workspace]
    lease = _value("--lease-id", LEASE_ID_ENV_VAR)
    if lease:
        bounded += ["--lease-id", lease]
    generation = _value("--assignment-generation",
                        ASSIGNMENT_GENERATION_ENV_VAR)
    if generation:
        bounded += ["--assignment-generation", generation]
    return bounded


def executor_assignment_declared(argv: Sequence[str] | None = None) -> bool:
    """Whether the invocation expresses complete executor-assignment intent."""
    return bool(executor_assignment_argv(argv))


def _arg_value(argv: Sequence[str], flag: str, default: str | None = None) -> str | None:
    try:
        index = list(argv).index(flag)
    except ValueError:
        return default
    return argv[index + 1] if index + 1 < len(argv) else default


def _git_env() -> dict[str, str]:
    """Return a bounded Git environment for Authority-selection plumbing.

    Trust boundary: the machine's normal OS/user Git installation and its
    default global/system credential/config files are operator-controlled and
    trusted. Candidate checkout config and explicit process-level Git transport
    or config injection are not trusted. The latter are stripped here so a
    Local Agent cannot redirect canonical ``github.com/skawu/huayan`` via
    ``GIT_CONFIG_COUNT``, an alternate config file, SSH command, proxy command,
    SSL-disable switch, repository/object indirection, or replace objects.
    """
    env = dict(os.environ)
    for name in (
        "GIT_DIR",
        "GIT_WORK_TREE",
        "GIT_COMMON_DIR",
        "GIT_INDEX_FILE",
        "GIT_OBJECT_DIRECTORY",
        "GIT_ALTERNATE_OBJECT_DIRECTORIES",
        "GIT_CONFIG_COUNT",
        "GIT_CONFIG_GLOBAL",
        "GIT_CONFIG_SYSTEM",
        "GIT_CONFIG_NOSYSTEM",
        "GIT_SSH",
        "GIT_SSH_COMMAND",
        "GIT_SSH_VARIANT",
        "GIT_PROXY_COMMAND",
        "GIT_SSL_NO_VERIFY",
    ):
        env.pop(name, None)
    for name in list(env):
        if name.startswith("GIT_CONFIG_KEY_") or name.startswith("GIT_CONFIG_VALUE_"):
            env.pop(name, None)
    env["GIT_NO_REPLACE_OBJECTS"] = "1"
    env["GIT_TERMINAL_PROMPT"] = "0"
    return env


def _git(repo: Path, *args: str) -> str:
    try:
        proc = subprocess.run(
            ["git", "-C", str(repo), *args],
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            encoding="utf-8",
            errors="replace",
            timeout=GIT_PLUMBING_TIMEOUT_SECONDS,
            check=False,
            env=_git_env(),
        )
    except subprocess.TimeoutExpired as exc:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"git {' '.join(args)} exceeded {GIT_PLUMBING_TIMEOUT_SECONDS}s bootstrap limit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        ) from exc
    if proc.returncode != 0:
        detail = (proc.stderr or proc.stdout).strip()
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"git {' '.join(args)} failed: {detail or f'rc={proc.returncode}'}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return proc.stdout


def _spawn_network_git(repo: Path, *args: str) -> subprocess.Popen:
    """Spawn one Authority-selecting network Git child.

    Kept as a narrow seam so the bounded-deadline and liveness contract can be
    exercised with a controlled child.  This is not a general subprocess runner.
    """
    return subprocess.Popen(
        ["git", "-C", str(repo), *args],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        encoding="utf-8",
        errors="replace",
        env=_git_env(),
    )


def _terminate_network_git(proc: subprocess.Popen) -> None:
    """Kill a stalled network child and reap it within one liveness interval."""
    try:
        proc.kill()
    except OSError:  # pragma: no cover - already gone
        pass
    try:
        proc.wait(timeout=NETWORK_LIVENESS_INTERVAL_SECONDS)
    except subprocess.TimeoutExpired:  # pragma: no cover - defensive
        pass


def _git_network(repo: Path, *args: str) -> str:
    """Run one network Git child under a bounded overall deadline with liveness.

    Local plumbing keeps ``GIT_PLUMBING_TIMEOUT_SECONDS``; a canonical network
    read gets ``NETWORK_WALL_DEADLINE_SECONDS`` and emits canonical liveness at
    ``NETWORK_LIVENESS_INTERVAL_SECONDS`` (strictly below the 3s silence bound)
    while it stays alive.  Deadline expiry or child failure terminates the child
    and returns a stable fail-closed bootstrap code.  There is no retry loop.

    This is a bootstrap-internal pre-accepted trust bridge only: after accepted
    Adapter entry, ordinary child execution remains owned by the existing
    observable-process primitive.
    """
    started = time.monotonic()
    deadline = started + NETWORK_WALL_DEADLINE_SECONDS
    label = " ".join(args)
    print(
        "PROGRESS bootstrap network git "
        f"{label} (deadline {NETWORK_WALL_DEADLINE_SECONDS:.1f}s)",
        flush=True,
    )
    proc = _spawn_network_git(repo, *args)
    while True:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            _terminate_network_git(proc)
            raise BootstrapStop(
                ACCEPTED_BOOTSTRAP_UNREADABLE,
                f"network git {label} exceeded "
                f"{NETWORK_WALL_DEADLINE_SECONDS:.1f}s bootstrap network deadline",
                EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
            )
        try:
            stdout, stderr = proc.communicate(
                timeout=min(NETWORK_LIVENESS_INTERVAL_SECONDS, remaining)
            )
        except subprocess.TimeoutExpired:
            print(
                "PROGRESS bootstrap network git still running "
                f"{time.monotonic() - started:.1f}s of "
                f"{NETWORK_WALL_DEADLINE_SECONDS:.1f}s",
                flush=True,
            )
            continue
        break
    if proc.returncode != 0:
        detail = ((stderr or "") or (stdout or "")).strip()
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"git {label} failed: {detail or f'rc={proc.returncode}'}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return stdout or ""


def resolve_repo(repo: str | os.PathLike[str] | None = None) -> Path:
    hint = Path(repo or ".").resolve()
    root = _git(hint, "rev-parse", "--show-toplevel").strip()
    if not root:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "repository root is unreadable",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return Path(root).resolve()


def _read_bootstrap_packet(argv: Sequence[str]) -> dict[str, object]:
    source = _arg_value(argv, "--packet-file")
    if source is None:
        source = os.environ.get(PACKET_ENV_VAR)
    if not source or source == "-":
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            "stable bootstrap requires a non-stdin Owner packet file",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    path = Path(source)
    try:
        body = path.read_text(encoding="utf-8", errors="strict")
    except (OSError, UnicodeError) as exc:
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            f"Owner packet file unreadable: {source}: {exc}",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        ) from exc
    if body.count(PACKET_MARKER) != 1:
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            "Owner packet must contain exactly one canonical packet marker",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    tail = body.split(PACKET_MARKER, 1)[1]
    blocks = re.findall(r"```json\s*(.*?)```", tail, re.S)
    if len(blocks) != 1:
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            f"Owner packet requires exactly one json block after marker, found {len(blocks)}",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    try:
        packet = json.loads(blocks[0])
    except json.JSONDecodeError as exc:
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            f"Owner packet JSON invalid: {exc}",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        ) from exc
    if not isinstance(packet, dict) or packet.get("schema") != PACKET_SCHEMA:
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            "Owner packet schema is missing or unsupported",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    repository = str(packet.get("repository") or "").strip().lower()
    if repository != CANONICAL_REPOSITORY:
        raise BootstrapStop(
            BOOTSTRAP_REPO_MISMATCH,
            f"packet repository {repository!r} != canonical {CANONICAL_REPOSITORY!r}",
            EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    packet_commit = str(packet.get("accepted_control_plane_commit") or "").lower()
    if not re.fullmatch(r"[0-9a-f]{40}", packet_commit):
        raise BootstrapStop(
            BOOTSTRAP_PACKET_INVALID,
            "Owner packet accepted_control_plane_commit must be a 40-hex commit id",
            EXIT_BOOTSTRAP_PACKET_INVALID,
        )
    return packet


def _canonical_repo_from_remote_url(text: str | None) -> str:
    if not text:
        return ""
    value = text.strip().replace("\\", "/")
    host = ""
    path = ""
    if value.startswith("git@") and ":" in value:
        authority, path = value.split(":", 1)
        host = authority.split("@", 1)[1]
    elif "://" in value:
        parsed = urlsplit(value)
        host = (parsed.hostname or "").lower()
        path = parsed.path
    else:
        return ""
    if host.lower() != "github.com":
        return ""
    parts = [part for part in path.strip("/").split("/") if part]
    if len(parts) != 2:
        return ""
    repo = parts[1]
    if repo.lower().endswith(".git"):
        repo = repo[:-4]
    return f"{parts[0]}/{repo}".lower()


def _candidate_transport_overrides(repo: Path) -> list[str]:
    text = _git(repo, "config", "--local", "--list")
    denied: list[str] = []
    for line in text.splitlines():
        key = line.split("=", 1)[0].strip().lower()
        if not key:
            continue
        if key.startswith("url.") or key.startswith("http."):
            denied.append(key)
            continue
        if key.startswith("include.") or key.startswith("includeif."):
            denied.append(key)
            continue
        if key in _DENIED_LOCAL_CONFIG_EXACT:
            denied.append(key)
    return sorted(set(denied))


def validate_canonical_repository(repo: Path, packet_repository: str | None = None) -> str:
    """Bind repository identity before any Authority-selecting network operation."""
    if packet_repository is not None and packet_repository.strip().lower() != CANONICAL_REPOSITORY:
        raise BootstrapStop(
            BOOTSTRAP_REPO_MISMATCH,
            f"packet repository {packet_repository!r} != canonical {CANONICAL_REPOSITORY!r}",
            EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    origin = _git(repo, "config", "--get", "remote.origin.url").strip()
    normalized = _canonical_repo_from_remote_url(origin)
    if normalized != CANONICAL_REPOSITORY:
        raise BootstrapStop(
            BOOTSTRAP_REPO_MISMATCH,
            f"checkout origin {origin!r} resolves to {normalized!r}, expected {CANONICAL_REPOSITORY!r}",
            EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    denied = _candidate_transport_overrides(repo)
    if denied:
        raise BootstrapStop(
            BOOTSTRAP_REPO_MISMATCH,
            "candidate-local Git transport override denied before accepted fetch: "
            + ", ".join(denied),
            EXIT_BOOTSTRAP_REPO_MISMATCH,
        )
    return origin


def resolve_accepted_commit(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> str:
    commit = _git(repo, "rev-parse", "--verify", f"{accepted_ref}^{{commit}}").strip().lower()
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"accepted ref {accepted_ref!r} did not resolve to a commit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return commit


def _advertised_main_commit(repo: Path) -> str:
    text = _git_network(repo, "ls-remote", "origin", "refs/heads/main").strip()
    rows = [line.split() for line in text.splitlines() if line.strip()]
    if len(rows) != 1 or len(rows[0]) < 2 or rows[0][1] != "refs/heads/main":
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "origin main advertisement is missing or ambiguous",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    commit = rows[0][0].lower()
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"origin main advertised invalid commit {commit!r}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    return commit


def refresh_accepted_ref(repo: Path, accepted_ref: str = DEFAULT_ACCEPTED_REF) -> None:
    """Forward-only refresh of canonical accepted ``origin/main``."""
    if accepted_ref != DEFAULT_ACCEPTED_REF:
        return
    validate_canonical_repository(repo)
    local_commit = resolve_accepted_commit(repo, DEFAULT_ACCEPTED_REF)
    print("PROGRESS bootstrap discover accepted origin/main", flush=True)
    remote_commit = _advertised_main_commit(repo)
    if local_commit == remote_commit:
        print("PROGRESS bootstrap accepted origin/main already current", flush=True)
        return
    print(f"PROGRESS bootstrap fetch accepted object {remote_commit[:12]}", flush=True)
    _git_network(repo, "fetch", "--no-tags", "origin", remote_commit)
    if resolve_accepted_commit(repo, remote_commit) != remote_commit:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            "fetched accepted object does not resolve to advertised commit",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    try:
        _git(repo, "merge-base", "--is-ancestor", local_commit, remote_commit)
    except BootstrapStop as exc:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"accepted origin/main rewind/divergence denied: local={local_commit} remote={remote_commit}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        ) from exc
    confirmed_remote = _advertised_main_commit(repo)
    if confirmed_remote != remote_commit:
        raise BootstrapStop(
            ACCEPTED_BOOTSTRAP_UNREADABLE,
            f"origin main changed during bootstrap: first={remote_commit} second={confirmed_remote}",
            EXIT_ACCEPTED_BOOTSTRAP_UNREADABLE,
        )
    _git(repo, "update-ref", DEFAULT_ACCEPTED_REF, remote_commit, local_commit)
    print(f"PROGRESS bootstrap accepted origin/main={remote_commit}", flush=True)


#: #2935: a selectable development-truth branch name (never an arbitrary ref).
_BRANCH_NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._/-]{0,127}$")


@dataclass(frozen=True)
class AcceptedProjection:
    """#2935: the ONE exact accepted Local runtime control-plane projection."""

    commit: str
    ref: str
    stage: str
    development_truth_branch: str = ""


def _advertised_branch_commit(repo: Path, branch: str) -> str:
    """Exact advertised commit of one remote branch (absent/ambiguous fails closed)."""
    text = _git_network(repo, "ls-remote", "origin", f"refs/heads/{branch}").strip()
    rows = [line.split() for line in text.splitlines() if line.strip()]
    if len(rows) != 1 or len(rows[0]) < 2 or rows[0][1] != f"refs/heads/{branch}":
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            f"remote development truth {branch!r} is missing or ambiguous",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        )
    commit = rows[0][0].lower()
    if not re.fullmatch(r"[0-9a-f]{40}", commit):
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            f"remote development truth {branch!r} advertised invalid commit {commit!r}",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        )
    return commit


def refresh_development_truth_ref(repo: Path, branch: str,
                                  ancestor_commit: str = "") -> str:
    """Forward-only refresh of the exact accepted development-truth ref (#2935 §8).

    A rewind/divergence of the local tracking ref is denied, and the advertised
    commit is re-confirmed after the fetch so a racing remote cannot be silently
    accepted.

    #2935 gen2 §7: when ``ancestor_commit`` is supplied (the exact accepted main
    commit), the main-ancestor proof runs BEFORE the local tracking ref is touched,
    so a divergent development truth can never rewrite local ref state on a
    failing path.
    """
    if not _BRANCH_NAME_RE.fullmatch(branch) or branch in {"main", "HEAD"}:
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            f"accepted-main policy declared an unusable development truth branch {branch!r}",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        )
    ref = f"refs/remotes/origin/{branch}"
    print("PROGRESS bootstrap discover accepted development truth", flush=True)
    remote_commit = _advertised_branch_commit(repo, branch)
    local_commit = ""
    try:
        local_commit = _git(
            repo, "rev-parse", "--verify", f"{ref}^{{commit}}").strip().lower()
    except BootstrapStop:
        local_commit = ""
    if not re.fullmatch(r"[0-9a-f]{40}", local_commit or ""):
        local_commit = ""
    if local_commit == remote_commit:
        return remote_commit
    print(f"PROGRESS bootstrap fetch development truth {remote_commit[:12]}", flush=True)
    _git_network(repo, "fetch", "--no-tags", "origin", remote_commit)
    if resolve_accepted_commit(repo, remote_commit) != remote_commit:
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            "fetched development truth object does not resolve to the advertised commit",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        )
    if local_commit:
        try:
            _git(repo, "merge-base", "--is-ancestor", local_commit, remote_commit)
        except BootstrapStop as exc:
            raise BootstrapStop(
                STAGE_TRUTH_DIVERGENT,
                "development truth rewind/divergence denied: "
                f"local={local_commit} remote={remote_commit}",
                EXIT_STAGE_TRUTH_DIVERGENT,
            ) from exc
    confirmed = _advertised_branch_commit(repo, branch)
    if confirmed != remote_commit:
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            "development truth changed during bootstrap: "
            f"first={remote_commit} second={confirmed}",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        )
    # #2935 gen2 §7: prove accepted main is an ancestor of the development truth
    # BEFORE any local tracking ref is created or moved, so a divergent/rewound
    # development truth fails closed without rewriting local ref state.
    if ancestor_commit:
        try:
            _git(repo, "merge-base", "--is-ancestor", ancestor_commit, remote_commit)
        except BootstrapStop as exc:
            raise BootstrapStop(
                STAGE_TRUTH_DIVERGENT,
                f"accepted main {ancestor_commit} is not an ancestor of the "
                f"post-activation development truth {branch}@{remote_commit}; the "
                "local tracking ref is left untouched",
                EXIT_STAGE_TRUTH_DIVERGENT,
            ) from exc
    if local_commit:
        _git(repo, "update-ref", ref, remote_commit, local_commit)
    else:
        _git(repo, "update-ref", ref, remote_commit)
    print(f"PROGRESS bootstrap accepted {ref}={remote_commit}", flush=True)
    return remote_commit


def _accepted_policy_development_truth_branch(registry_text: str) -> str:
    """The development-truth branch declared by the EXACT accepted-main Registry.

    #2935 gen2 §6 keeps three outcomes strictly distinct:

    * no strict-Git-Flow contract (genuinely pre-F28 policy, or a Registry that
      carries no ``git_policy`` object) => ``""`` => pre-activation main projection;
    * F28 strict-Git-Flow shape with a usable declared branch => that branch;
    * F28 strict-Git-Flow shape whose ``development_truth_branch`` is missing,
      blank, non-string or unsupported => malformed policy, fail closed with
      ``STAGE_POLICY_MALFORMED`` and never downgrade to pre-activation.

    An unreadable Registry still fails closed (the policy cannot be proven at all).
    """
    try:
        data = json.loads(registry_text)
    except ValueError as exc:
        raise BootstrapStop(
            STAGE_TRUTH_UNAVAILABLE,
            f"accepted-main Registry is not readable JSON: {exc}",
            EXIT_STAGE_TRUTH_UNAVAILABLE,
        ) from exc
    policies = data.get("governance_policies") if isinstance(data, dict) else None
    git_policy = policies.get("git_policy") if isinstance(policies, dict) else None
    if not isinstance(git_policy, dict):
        # No Git-Flow contract at all: a genuinely pre-F28 (or contract-free)
        # accepted main stays compatible and projects exact main.
        return ""
    declared_present = DEVELOPMENT_TRUTH_POLICY_KEY in git_policy
    strict_shape = any(marker in git_policy for marker in _F28_STRICT_GIT_FLOW_MARKERS)
    if not declared_present:
        if strict_shape:
            raise BootstrapStop(
                STAGE_POLICY_MALFORMED,
                "accepted-main F28 strict-Git-Flow policy declares no "
                f"{DEVELOPMENT_TRUTH_POLICY_KEY}",
                EXIT_STAGE_POLICY_MALFORMED,
            )
        return ""
    declared = git_policy.get(DEVELOPMENT_TRUTH_POLICY_KEY)
    if not isinstance(declared, str):
        raise BootstrapStop(
            STAGE_POLICY_MALFORMED,
            f"accepted-main {DEVELOPMENT_TRUTH_POLICY_KEY} must be a string, got "
            f"{type(declared).__name__}",
            EXIT_STAGE_POLICY_MALFORMED,
        )
    branch = declared.strip()
    if not branch:
        raise BootstrapStop(
            STAGE_POLICY_MALFORMED,
            f"accepted-main {DEVELOPMENT_TRUTH_POLICY_KEY} is blank",
            EXIT_STAGE_POLICY_MALFORMED,
        )
    if (not _BRANCH_NAME_RE.fullmatch(branch) or branch in {"main", "HEAD"}
            or branch.startswith("refs/") or branch.startswith(".")
            or branch.endswith("/") or "//" in branch or ".." in branch):
        raise BootstrapStop(
            STAGE_POLICY_MALFORMED,
            f"accepted-main {DEVELOPMENT_TRUTH_POLICY_KEY} {branch!r} is not a "
            "usable development truth branch",
            EXIT_STAGE_POLICY_MALFORMED,
        )
    return branch


def resolve_accepted_projection(
    repo: Path,
    accepted_ref: str = DEFAULT_ACCEPTED_REF,
    *,
    refresh: bool = True,
) -> AcceptedProjection:
    """#2935: select the ONE exact accepted Local runtime projection.

    ``main`` is authenticated/refreshed FIRST and stays the bootstrap trust
    anchor.  Stage policy is read from the EXACT accepted-main Registry object -
    never from the candidate/worktree Registry, the packet, the workspace branch,
    the repository default branch, CLI/env or the client/model.

    * pre-activation (accepted main declares no development-truth contract): the
      projection is exact accepted main;
    * post-activation (accepted main declares ``development_truth_branch``): the
      exact remote development truth is mandatory, accepted main must be an
      ancestor of it, its tracking ref is refreshed forward-only, and that exact
      commit/ref becomes the projection.

    Missing/unreadable/ambiguous/rewound/divergent post-activation development
    truth fails closed before any Adapter load or task materialization.
    """
    if refresh:
        refresh_accepted_ref(repo, accepted_ref)
    main_commit = resolve_accepted_commit(repo, accepted_ref)
    registry_text = read_control_source(repo, main_commit, REGISTRY_SOURCE_PATH)
    branch = _accepted_policy_development_truth_branch(registry_text)
    if not branch:
        print("PROGRESS bootstrap stage=pre-activation projection=main", flush=True)
        return AcceptedProjection(commit=main_commit, ref=accepted_ref,
                                  stage=STAGE_PRE_ACTIVATION)
    truth_commit = refresh_development_truth_ref(repo, branch,
                                                 ancestor_commit=main_commit)
    try:
        _git(repo, "merge-base", "--is-ancestor", main_commit, truth_commit)
    except BootstrapStop as exc:
        raise BootstrapStop(
            STAGE_TRUTH_DIVERGENT,
            f"accepted main {main_commit} is not an ancestor of the post-activation "
            f"development truth {branch}@{truth_commit}",
            EXIT_STAGE_TRUTH_DIVERGENT,
        ) from exc
    ref = f"refs/remotes/origin/{branch}"
    print(f"PROGRESS bootstrap stage=post-activation projection={branch}", flush=True)
    return AcceptedProjection(commit=truth_commit, ref=ref,
                              stage=STAGE_POST_ACTIVATION,
                              development_truth_branch=branch)


def read_control_source(repo: Path, commit: str, path: str) -> str:
    print(f"PROGRESS bootstrap read accepted {path}", flush=True)
    return _git(repo, "show", f"{commit}:{path}")


def _accepted_python_module_map(repo: Path, commit: str) -> dict[str, tuple[str | None, bool]]:
    """Map importable maintained governance modules to paths in one accepted commit."""
    text = _git(
        repo,
        "ls-tree",
        "-r",
        "--name-only",
        commit,
        "--",
        _GOVERNANCE_PREFIX.rstrip("/"),
    )
    modules: dict[str, tuple[str | None, bool]] = {}
    for path in text.splitlines():
        if not path.startswith(_GOVERNANCE_PREFIX) or not path.endswith(".py"):
            continue
        rel = path[len(_GOVERNANCE_PREFIX):]
        parts = rel.split("/")
        if parts[-1] == "__init__.py":
            module_parts = parts[:-1]
            is_package = True
        else:
            module_parts = parts[:-1] + [parts[-1][:-3]]
            is_package = False
        if not module_parts or any(not part.isidentifier() for part in module_parts):
            continue
        name = ".".join(module_parts)
        current = modules.get(name)
        if current is not None and current != (path, is_package):
            raise BootstrapStop(
                ACCEPTED_ADAPTER_INVALID,
                f"accepted control-plane module collision for {name!r}",
                EXIT_ACCEPTED_ADAPTER_INVALID,
            )
        modules[name] = (path, is_package)

    # Synthesize namespace parents only when the accepted tree has no explicit
    # __init__.py for that package.  They still resolve only accepted children.
    for name in list(modules):
        parent = name.rpartition(".")[0]
        while parent:
            modules.setdefault(parent, (None, True))
            parent = parent.rpartition(".")[0]
    if "local_execution_adapter" not in modules:
        raise BootstrapStop(
            ACCEPTED_ADAPTER_INVALID,
            "accepted control plane has no importable local_execution_adapter",
            EXIT_ACCEPTED_ADAPTER_INVALID,
        )
    return modules


class _AcceptedGitImportLoader(importlib.abc.MetaPathFinder, importlib.abc.Loader):
    """Import maintained ADS modules exclusively from one accepted Git commit."""

    def __init__(
        self,
        repo: Path,
        commit: str,
        modules: dict[str, tuple[str | None, bool]],
    ) -> None:
        self.repo = repo
        self.commit = commit
        self.modules = modules
        self.loaded_names: set[str] = set()

    def find_spec(self, fullname, path=None, target=None):  # noqa: ANN001
        item = self.modules.get(fullname)
        if item is None:
            return None
        _, is_package = item
        spec = importlib.util.spec_from_loader(fullname, self, is_package=is_package)
        if spec is not None:
            spec.origin = f"<git:{self.commit}:{fullname}>"
        return spec

    def create_module(self, spec):  # noqa: ANN001
        return None

    def exec_module(self, module):  # noqa: ANN001
        name = module.__name__
        path, is_package = self.modules[name]
        self.loaded_names.add(name)
        module.__file__ = f"<git:{self.commit}:{path or name}>"
        module.__package__ = name if is_package else name.rpartition(".")[0]
        if is_package:
            module.__path__ = [f"<git:{self.commit}:{name}>"]
        if path is None:
            return
        source = read_control_source(self.repo, self.commit, path)
        exec(compile(source, module.__file__, "exec"), module.__dict__)


_GOVERNANCE_ROOT_PARTS = ("tools", "ai-governance")


def _governance_root_of(text: str | os.PathLike[str] | None) -> Path | None:
    """Return the ``tools/ai-governance`` root that contains ``text``, if any.

    Every Huayan worktree, fixture and repository copy exposes maintained
    governance modules under its own ``tools/ai-governance`` root, while the
    accepted projection is supplied from Git objects instead.  All such roots are
    therefore alternate (untrusted) for the duration of an accepted invocation --
    not just the one belonging to the current candidate repository.
    """
    if text is None:
        return None
    try:
        candidate = Path(str(text)).resolve()
    except (OSError, RuntimeError, ValueError):
        return None
    parts = candidate.parts
    for index in range(len(parts) - 1):
        if (
            parts[index].lower() == _GOVERNANCE_ROOT_PARTS[0]
            and parts[index + 1].lower() == _GOVERNANCE_ROOT_PARTS[1]
        ):
            return Path(*parts[: index + 2])
    return None


def _is_untrusted_governance_path(text: str | os.PathLike[str] | None) -> bool:
    """True when ``text`` is an alternate governance root, or reachable through one.

    Covers both a direct ``.../tools/ai-governance`` location and a worktree root
    that contains one, so ordinary ``sys.path`` resolution cannot reach stale
    maintained modules while accepted code runs.  Unrelated paths, standard
    library and third-party locations are never flagged.
    """
    if text is None:
        return False
    if _governance_root_of(text) is not None:
        return True
    try:
        candidate = Path(str(text)).resolve()
    except (OSError, RuntimeError, ValueError):
        return False
    try:
        return (
            candidate / _GOVERNANCE_ROOT_PARTS[0] / _GOVERNANCE_ROOT_PARTS[1]
        ).is_dir()
    except OSError:  # pragma: no cover - unreadable entry stays untouched
        return False


def _owned_module_names(modules: dict[str, tuple[str | None, bool]]) -> set[str]:
    """Names the accepted projection owns, including package parents it supplies."""
    owned = set(modules)
    for name in list(modules):
        parent = name.rpartition(".")[0]
        while parent:
            owned.add(parent)
            parent = parent.rpartition(".")[0]
    return owned


def _ambient_module_snapshot(
    modules: dict[str, tuple[str | None, bool]]
) -> dict[str, object]:
    """Detach ambient cached modules that could bypass the accepted projection.

    Two disjoint rules, both required to keep accepted imports authoritative:

    * governance-root ownership: any cached module whose ``__file__`` lives under
      *any* alternate Huayan ``tools/ai-governance`` root -- the candidate
      repository, another worktree, a fixture or a repository copy -- is detached,
      including names absent from the accepted map, so stale/ambient fallback
      stays 0 and an unknown accepted dependency fails closed instead of being
      satisfied from a different governance root;
    * accepted name ownership: any cached module whose *name* the accepted
      projection owns is detached regardless of the cached object's origin path,
      so an ambient object cached from anywhere else cannot shadow the accepted
      Git-backed module.

    Unrelated names are never touched.
    """
    detached: dict[str, object] = {}
    for name, module in list(sys.modules.items()):
        filename = getattr(module, "__file__", None)
        if filename and _is_untrusted_governance_path(str(filename)):
            detached.setdefault(name, module)
    for name in _owned_module_names(modules):
        if name in sys.modules:
            detached.setdefault(name, sys.modules[name])
    for name in detached:
        sys.modules.pop(name, None)
    return detached


def _without_governance_paths() -> list[str]:
    """Drop every alternate governance root from ``sys.path`` for the invocation.

    Only entries that are (or contain) an alternate ``tools/ai-governance`` root
    are removed, so an unknown accepted dependency can no longer be satisfied by
    path lookup through another worktree/fixture while unrelated paths, the
    standard library and third-party imports keep resolving exactly as before.
    """
    original = list(sys.path)
    sys.path[:] = [
        entry for entry in original if not _is_untrusted_governance_path(entry)
    ]
    return original


def _run_loaded_adapter(commit: str, argv: Sequence[str], repo: Path) -> int:
    """Execute accepted adapter with a complete accepted governance import projection."""
    module_map = _accepted_python_module_map(repo, commit)
    detached_modules = _ambient_module_snapshot(module_map)
    original_path = _without_governance_paths()
    finder = _AcceptedGitImportLoader(repo, commit, module_map)
    owned_names = _owned_module_names(module_map)
    original_meta_path = list(sys.meta_path)
    sys.meta_path.insert(0, finder)
    try:
        adapter = importlib.import_module("local_execution_adapter")
        entry = getattr(adapter, "run_local_execution_adapter", None)
        if not callable(entry):
            raise BootstrapStop(
                ACCEPTED_ADAPTER_INVALID,
                "accepted local_execution_adapter has no callable run_local_execution_adapter",
                EXIT_ACCEPTED_ADAPTER_INVALID,
            )
        return int(entry(list(argv), repo=repo))
    except BootstrapStop:
        raise
    except Exception as exc:  # noqa: BLE001 - accepted dependency/load failure => fail closed
        raise BootstrapStop(
            ACCEPTED_ADAPTER_INVALID,
            f"accepted adapter load/execute failed: {type(exc).__name__}: {exc}",
            EXIT_ACCEPTED_ADAPTER_INVALID,
        ) from exc
    finally:
        # Deterministic restore on every success/failure path: exact meta_path,
        # the accepted projection's own modules dropped, then the pre-existing
        # ambient module objects put back by identity.
        sys.meta_path[:] = original_meta_path
        for name in sorted(owned_names, key=lambda value: value.count("."), reverse=True):
            sys.modules.pop(name, None)
        for name, module in detached_modules.items():
            sys.modules[name] = module
        sys.path[:] = original_path


def _runtime_accepted_ref(argv: Sequence[str], explicit_ref: str | None) -> str:
    requested = str(explicit_ref or _arg_value(argv, "--accepted-ref", DEFAULT_ACCEPTED_REF))
    if requested != DEFAULT_ACCEPTED_REF:
        raise BootstrapStop(
            ACCEPTED_REF_OVERRIDE_DENIED,
            f"packet execution accepted_ref override denied: {requested!r}; Authority is {DEFAULT_ACCEPTED_REF!r}",
            EXIT_ACCEPTED_REF_OVERRIDE_DENIED,
        )
    return DEFAULT_ACCEPTED_REF


def run_accepted_local_execution_adapter(
    argv: Sequence[str] | None = None,
    *,
    repo: str | os.PathLike[str] | None = None,
    accepted_ref: str | None = None,
) -> int:
    """Load and execute the ONE adapter from latest accepted Huayan control plane."""
    args = list(sys.argv[1:] if argv is None else argv)
    repo_arg = repo or _arg_value(args, "--repo", ".")
    payload = {
        "schema": BOOTSTRAP_ABI,
        "ok": False,
        "code": "",
        "repository": CANONICAL_REPOSITORY,
        "accepted_ref": DEFAULT_ACCEPTED_REF,
        "accepted_commit": "",
        "mutation_authority": False,
        "lifecycle_authority": False,
    }
    print("START local-execution-bootstrap", flush=True)
    try:
        ref = _runtime_accepted_ref(args, accepted_ref)
        # #2770 packet-004: two bounded intents enter latest accepted code.  An
        # explicit packet source keeps the accepted R1 path byte-for-byte (the
        # packet is still read and validated before any repository work); a
        # COMPLETE executor identity with no packet source is a bounded
        # assignment intent that must never execute stale in-worktree code
        # directly and never trusts a packet body from cache/session state.
        identity: list[str] = []
        packet: dict[str, object] | None = None
        if packet_source_declared(args):
            packet = _read_bootstrap_packet(args)
        else:
            identity = executor_assignment_argv(args)
            if not identity:
                packet = _read_bootstrap_packet(args)
        worktree = resolve_repo(repo_arg)
        print(f"PROGRESS bootstrap repo={worktree}", flush=True)
        if identity:
            payload["intent"] = "executor-assignment"
            print("PROGRESS bootstrap intent=executor-assignment", flush=True)
            # Repository identity is validated before any Authority-selecting
            # network read, exactly as the packet path does.
            validate_canonical_repository(worktree, None)
        else:
            validate_canonical_repository(worktree, str(packet["repository"]))
        print(f"PROGRESS bootstrap repository={CANONICAL_REPOSITORY}", flush=True)
        # #2935: main is the first/root trust anchor; the stage policy is read
        # from that exact accepted-main Registry and selects the ONE projection.
        projection = resolve_accepted_projection(worktree, ref)
        commit = projection.commit
        payload["accepted_commit"] = commit
        payload["accepted_ref"] = projection.ref
        payload["stage"] = projection.stage
        payload["development_truth_branch"] = projection.development_truth_branch
        print(f"PROGRESS bootstrap accepted_commit={commit}", flush=True)
        payload["ok"] = True
        payload["code"] = "BOOTSTRAP-OK"
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print("PROGRESS enter accepted local-execution-adapter", flush=True)
        forward = list(args)
        for index in range(0, len(identity), 2):
            if identity[index] not in forward:
                forward.extend(identity[index:index + 2])
        # #2935 §10: the exact selected remote-tracking ref is forwarded so the
        # Adapter's control-plane guard compares against the SAME projection that
        # supplied its code.  A caller-supplied ref may never contradict it.
        declared_ref = _arg_value(forward, "--accepted-ref")
        if declared_ref is None:
            forward.extend(["--accepted-ref", projection.ref])
        elif declared_ref != projection.ref:
            raise BootstrapStop(
                ACCEPTED_REF_OVERRIDE_DENIED,
                f"caller accepted_ref {declared_ref!r} contradicts the selected "
                f"accepted projection {projection.ref!r}",
                EXIT_ACCEPTED_REF_OVERRIDE_DENIED,
            )
        return _run_loaded_adapter(commit, forward, worktree)
    except BootstrapStop as stop:
        payload["code"] = stop.code
        payload["detail"] = stop.detail
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print(f"FAIL {stop.code} {stop.detail}", flush=True)
        return stop.exit_code
    except (OSError, SyntaxError, ValueError) as exc:
        payload["code"] = ACCEPTED_ADAPTER_INVALID
        payload["detail"] = str(exc)
        print(json.dumps(payload, ensure_ascii=False, sort_keys=True), flush=True)
        print(f"FAIL {ACCEPTED_ADAPTER_INVALID} {exc}", flush=True)
        return EXIT_ACCEPTED_ADAPTER_INVALID


def main(argv: Sequence[str] | None = None) -> int:
    return run_accepted_local_execution_adapter(sys.argv[1:] if argv is None else argv)


if __name__ == "__main__":
    raise SystemExit(main())
