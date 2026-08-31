#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Remote-default-branch launcher for the Huayan Native-v2 production control plane.

The current checkout is workspace state, never control-plane authority. Ordinary
Developer execution resolves the actual remote default branch from ``origin
HEAD``, materializes that exact commit in a disposable external worktree, then
lets the remote baseline's Registry-backed Native-v2 adapter authorize execution.

Hard-cutover invariant: this launcher has no ordinary legacy Ready queue,
``huayan-execution:v1`` authority, admission actuator, Claim-v1, machine-state
or v1 fallback path. One-time legacy migration is an Owner operation outside
this Developer launcher.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SHA_RE = re.compile(r"^[0-9a-f]{40}$")
BRANCH_RE = re.compile(r"^[A-Za-z0-9._/-]+$")
AGENT_ID_ENV = "HUAYAN_AGENT_ID"


class BootstrapError(RuntimeError):
    """Session-global control-plane failure."""


def _run(cmd: list[str], *, cwd: Path, capture: bool = True,
         check: bool = True) -> subprocess.CompletedProcess:
    try:
        proc = subprocess.run(
            cmd, cwd=str(cwd), capture_output=capture, text=True,
            encoding="utf-8", errors="replace")
    except OSError as exc:
        raise BootstrapError(f"cannot execute {cmd[0]!r}: {exc}") from exc
    if check and proc.returncode != 0:
        detail = (proc.stderr or proc.stdout or "").strip()
        raise BootstrapError(
            f"command failed rc={proc.returncode}: {' '.join(cmd)}"
            + (f" :: {detail}" if detail else ""))
    return proc


def _parse_json_output(proc: subprocess.CompletedProcess, context: str) -> dict:
    raw = (proc.stdout or "").strip()
    try:
        value = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise BootstrapError(f"{context} returned invalid JSON: {exc}; {raw[:240]!r}") from exc
    if not isinstance(value, dict):
        raise BootstrapError(f"{context} returned non-object JSON")
    return value


def repo_root() -> Path:
    proc = _run(["git", "rev-parse", "--show-toplevel"], cwd=Path.cwd())
    root = Path(proc.stdout.strip()).resolve()
    if not root.exists():
        raise BootstrapError("repository root is not readable")
    return root


def remote_default_branch(root: Path) -> str:
    """Resolve exactly one remote default branch from origin HEAD, fail-closed."""
    proc = _run(["git", "ls-remote", "--symref", "origin", "HEAD"], cwd=root)
    refs: list[str] = []
    for raw in proc.stdout.splitlines():
        if not raw.startswith("ref: ") or not raw.endswith("\tHEAD"):
            continue
        ref = raw[5:-5]
        prefix = "refs/heads/"
        if not ref.startswith(prefix):
            raise BootstrapError(f"origin HEAD points outside refs/heads: {ref!r}")
        branch = ref[len(prefix):]
        if (not branch or not BRANCH_RE.fullmatch(branch) or branch.startswith("-")
                or ".." in branch or "//" in branch):
            raise BootstrapError(f"origin HEAD returned unsafe branch: {branch!r}")
        refs.append(branch)
    if len(refs) != 1:
        raise BootstrapError(
            f"cannot resolve exactly one origin default branch from HEAD: {refs!r}")
    return refs[0]


def remote_main_sha(root: Path, branch: str | None = None) -> str:
    """Compatibility name: resolve exact SHA of the live remote default branch."""
    target = branch or remote_default_branch(root)
    proc = _run(["git", "ls-remote", "origin", f"refs/heads/{target}"], cwd=root)
    rows = [line.split() for line in proc.stdout.splitlines() if line.strip()]
    if len(rows) != 1 or len(rows[0]) < 2 or rows[0][1] != f"refs/heads/{target}":
        raise BootstrapError(f"cannot resolve exact origin/{target} identity")
    sha = rows[0][0].lower()
    if not SHA_RE.fullmatch(sha):
        raise BootstrapError(f"cannot resolve exact origin/{target} SHA")
    return sha


def fetch_remote_main(root: Path, branch: str, sha: str) -> None:
    """Fetch and reread one immutable remote-default-branch snapshot."""
    before_branch = remote_default_branch(root)
    if before_branch != branch:
        raise BootstrapError(
            f"origin default branch moved during bootstrap: expected {branch!r}, live {before_branch!r}")
    _run(["git", "fetch", "--prune", "origin", branch], cwd=root, capture=False)
    probe = _run(["git", "cat-file", "-e", f"{sha}^{{commit}}"], cwd=root,
                 check=False)
    if probe.returncode != 0:
        raise BootstrapError(
            f"fetched origin/{branch} does not contain expected commit {sha}")
    after_branch = remote_default_branch(root)
    if after_branch != branch:
        raise BootstrapError(
            f"origin default branch moved during bootstrap: expected {branch!r}, live {after_branch!r}")
    reread = remote_main_sha(root, branch)
    if reread != sha:
        raise BootstrapError(
            f"origin/{branch} moved during bootstrap: expected {sha}, live {reread}")


def verify_remote_profile_default_branch(control_root: Path, live_branch: str) -> None:
    """Cross-check remote-current Registry profile against origin HEAD.

    This reads only the detached remote baseline, never the caller checkout.
    """
    path = control_root / ".agents" / "registry.json"
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise BootstrapError(f"remote Native-v2 Registry unreadable: {exc}") from exc
    policies = data.get("governance_policies") if isinstance(data, dict) else None
    profile = policies.get("native_v2_control_plane") if isinstance(policies, dict) else None
    git_policy = policies.get("git_policy") if isinstance(policies, dict) else None
    configured = profile.get("default_branch") if isinstance(profile, dict) else None
    git_default = git_policy.get("default_base") if isinstance(git_policy, dict) else None
    if configured != live_branch or git_default != live_branch:
        raise BootstrapError(
            "remote Registry default branch disagrees with origin HEAD: "
            f"origin={live_branch!r} profile={configured!r} git_policy={git_default!r}")


def resolve_agent_id(explicit: str | None = None) -> str:
    value = (explicit or os.environ.get(AGENT_ID_ENV) or "").strip()
    if not value:
        raise BootstrapError(
            f"Agent-instance identity missing: pass --agent-id or set {AGENT_ID_ENV}")
    if any(ch.isspace() for ch in value):
        raise BootstrapError("Agent-instance identity must not contain whitespace")
    return value


def run_native(control_root: Path, *, agent_id: str, profile: str | None,
               issue: int | None, no_claim: bool) -> int:
    entry = control_root / "tools/ai-governance/native_v2.py"
    workspace_entry = control_root / "tools/ai-governance/native_v2_workspace.py"
    execute_entry = control_root / "tools/ai-governance/native_v2_execute.py"
    if not entry.is_file() or not workspace_entry.is_file() or not execute_entry.is_file():
        raise BootstrapError(
            "remote default branch does not contain complete Native-v2 production entry; fail-closed")
    cmd = [sys.executable, str(entry), "--agent-id", agent_id]
    if profile:
        cmd += ["--profile", profile]
    if issue is not None:
        cmd += ["--issue", str(issue)]
    if no_claim:
        cmd.append("--no-claim")
    proc = _run(cmd, cwd=control_root, capture=True, check=False)
    if proc.returncode != 0:
        sys.stdout.write(proc.stdout or "")
        sys.stderr.write(proc.stderr or "")
        return proc.returncode
    result = _parse_json_output(proc, "Native-v2 resolver")

    selected = result.get("selected")
    if no_claim or not isinstance(selected, dict):
        print(json.dumps(result, ensure_ascii=False, indent=2))
        return 0

    claim = selected.get("claim")
    if not isinstance(claim, dict):
        raise BootstrapError("Native-v2 selected context missing winning Claim")
    start_sha = str(claim.get("start_sha") or "").lower()
    branch = str(selected.get("canonical_branch") or "")
    mode = str(selected.get("mode") or "")
    number = selected.get("issue")
    if not isinstance(number, int) or not SHA_RE.fullmatch(start_sha) or not branch:
        raise BootstrapError("Native-v2 selected context incomplete for workspace handoff")

    ws_cmd = [
        sys.executable, str(workspace_entry),
        "--issue", str(number),
        "--branch", branch,
        "--start-sha", start_sha,
        "--mode", mode,
        "--control-root", str(control_root),
    ]
    ws_proc = _run(ws_cmd, cwd=control_root, capture=True, check=False)
    if ws_proc.returncode != 0:
        sys.stdout.write(ws_proc.stdout or "")
        sys.stderr.write(ws_proc.stderr or "")
        return ws_proc.returncode
    workspace = _parse_json_output(ws_proc, "Native-v2 workspace")
    if workspace.get("ok") is not True or not isinstance(workspace.get("workspace"), dict):
        raise BootstrapError("Native-v2 workspace did not return WORKSPACE-V2-READY")

    # S2-B1: post-Claim second-pass EXECUTE drives the real authority-neutral
    # closure (implement delta -> validation -> commit -> push -> exactly-one
    # Draft PR -> Result v2) in the SAME invocation, terminating only at the
    # canonical Result v2 / waiting-review terminal or a real canonical
    # BLOCK / needs-decision.  A context/handoff termination is not the frozen
    # Developer closure and is no longer produced.
    ex_cmd = [
        sys.executable, str(execute_entry),
        "--issue", str(number),
        "--dispatch-id", str(selected.get("dispatch_id") or ""),
        "--work-goal-id", str(selected.get("work_goal_id") or ""),
        "--package-id", str(selected.get("package_id") or ""),
        "--route", str(selected.get("route") or ""),
        "--branch", branch,
        "--workspace", str((workspace["workspace"] or {}).get("path") or ""),
        "--start-sha", start_sha,
        "--agent-id", agent_id,
        "--validation-profile", str(selected.get("validation_profile") or ""),
    ]
    ex_proc = _run(ex_cmd, cwd=control_root, capture=True, check=False)
    sys.stdout.write(ex_proc.stdout or "")
    if ex_proc.returncode not in (0, 3):
        sys.stderr.write(ex_proc.stderr or "")
        return ex_proc.returncode
    execution = _parse_json_output(ex_proc, "Native-v2 execution closure")

    result["execution"] = execution
    result["code"] = execution.get("code")
    result["blocked"] = bool(execution.get("blocked"))
    result["needs_decision"] = bool(execution.get("needs_decision"))
    result["must_continue"] = bool(execution.get("blocked"))
    result["next"] = ("Owner review of the published Result v2"
                      if execution.get("code") == "RESULT-V2-WAITING-REVIEW"
                      else "resolve the canonical BLOCK reported by the execution closure")
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Run Native-v2 Huayan control plane from actual remote default branch")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--issue", type=int, default=None)
    parser.add_argument("--agent-id", default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    try:
        agent_id = resolve_agent_id(args.agent_id)
        root = repo_root()
        branch = remote_default_branch(root)
        sha = remote_main_sha(root, branch)
        fetch_remote_main(root, branch, sha)

        parent = Path(tempfile.mkdtemp(prefix="huayan-native-v2-")).resolve()
        control_root = parent / "default"
        added = False
        try:
            _run(["git", "worktree", "add", "--detach", "--force",
                  str(control_root), sha], cwd=root, capture=False)
            added = True
            verify_remote_profile_default_branch(control_root, branch)
            print(f"control-plane: native-v2 remote-default={branch}@{sha}")
            return run_native(
                control_root, agent_id=agent_id, profile=args.profile,
                issue=args.issue, no_claim=args.no_claim)
        finally:
            if added:
                subprocess.run(
                    ["git", "worktree", "remove", "--force", str(control_root)],
                    cwd=str(root), capture_output=True, text=True,
                    encoding="utf-8", errors="replace")
            shutil.rmtree(parent, ignore_errors=True)
    except BootstrapError as exc:
        print(f"BOOTSTRAP BLOCK: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
