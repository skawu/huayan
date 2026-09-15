#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Remote-main bootstrap for Huayan Developer Self-discovery.

The current checkout is workspace state, never control-plane authority.
This launcher always executes Ready resolution from the actual remote main
inside a disposable external worktree. When the Ready queue is empty it may
consume an explicitly Owner-authorized admission actuator from the active
production control carrier.

This remains the stable V2.x production bridge. V3.1 Native-v2 is not enabled
by this module.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any

SHA_RE = re.compile(r"^[0-9a-f]{40}$")
ACTUATOR_MARKER = "<!-- huayan-owner-admission-actuator:v1 -->"
EXECUTION_MARKER = "<!-- huayan-execution:v1 -->"
READY_MARKER = "<!-- ready-publication:v1 -->"
# #2274 is closed/not_planned V3 history. New production dispatch lives here.
CONTROL_ISSUE = 2550
# #2687 R2: identity resolves through the single governance profile; the legacy
# CLI seam may still inject a different repository explicitly.
from agent_governance import repository_profile  # noqa: E402

REPO = repository_profile.repository()
OWNER = repository_profile.resolve_profile().owner
_PRIORITY = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
_ACTUATOR_STATES = frozenset(
    {"authorized", "deferred", "consumed", "cancelled", "superseded"}
)
_INACTIVE_ACTUATOR_STATES = _ACTUATOR_STATES - {"authorized"}


class BootstrapError(RuntimeError):
    """Session-global control-plane failure."""


class ActuatorTaskBlocked(RuntimeError):
    """One actuator is locally blocked; independent actuator work may continue."""

    def __init__(self, issue: int, reason: str):
        super().__init__(reason)
        self.issue = issue
        self.reason = reason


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


def repo_root() -> Path:
    proc = _run(["git", "rev-parse", "--show-toplevel"], cwd=Path.cwd())
    root = Path(proc.stdout.strip()).resolve()
    if not root.exists():
        raise BootstrapError("repository root is not readable")
    return root


def remote_main_sha(root: Path) -> str:
    proc = _run(["git", "ls-remote", "origin", "refs/heads/main"], cwd=root)
    parts = proc.stdout.strip().split()
    sha = parts[0].lower() if parts else ""
    if not SHA_RE.fullmatch(sha):
        raise BootstrapError("cannot resolve actual origin/main SHA")
    return sha


def fetch_remote_main(root: Path, sha: str) -> None:
    _run(["git", "fetch", "--prune", "origin", "main"], cwd=root, capture=False)
    probe = _run(["git", "cat-file", "-e", f"{sha}^{{commit}}"], cwd=root,
                 check=False)
    if probe.returncode != 0:
        raise BootstrapError(
            f"fetched origin/main does not contain expected commit {sha}")
    reread = remote_main_sha(root)
    if reread != sha:
        raise BootstrapError(
            f"origin/main moved during bootstrap: expected {sha}, live {reread}")


def _gh_json(root: Path, endpoint: str) -> Any:
    proc = _run(["gh", "api", endpoint], cwd=root)
    try:
        return json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise BootstrapError(
            f"GitHub response is not valid JSON for {endpoint}: {exc}") from exc


def _paged_issue_comments(root: Path, issue: int) -> list[dict[str, Any]]:
    out: list[dict[str, Any]] = []
    page = 1
    while True:
        batch = _gh_json(
            root, f"repos/{REPO}/issues/{issue}/comments?per_page=100&page={page}")
        if not isinstance(batch, list):
            raise BootstrapError("Owner actuator comment snapshot is not a list")
        out.extend(x for x in batch if isinstance(x, dict))
        if len(batch) < 100:
            break
        page += 1
        if page > 1000:
            raise BootstrapError("Owner actuator pagination exceeded safety cap")
    return out


def _extract_json_after_marker(body: str, marker: str) -> dict[str, Any] | None:
    if marker not in body:
        return None
    if body.count(marker) != 1:
        raise BootstrapError("duplicate Owner admission actuator marker")
    tail = body.split(marker, 1)[1]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        raise BootstrapError("Owner admission actuator JSON block missing")
    try:
        payload = json.loads(match.group(1))
    except json.JSONDecodeError as exc:
        raise BootstrapError(f"Owner admission actuator JSON invalid: {exc}") from exc
    if not isinstance(payload, dict):
        raise BootstrapError("Owner admission actuator must be an object")
    return payload


def _execution_contract(body: str) -> dict[str, Any]:
    if body.count(EXECUTION_MARKER) != 1:
        raise BootstrapError(
            "target Issue must contain exactly one huayan-execution carrier")
    tail = body.split(EXECUTION_MARKER, 1)[1]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        raise BootstrapError("target huayan-execution JSON block missing")
    try:
        wrapper = json.loads(match.group(1))
    except json.JSONDecodeError as exc:
        raise BootstrapError(f"target huayan-execution JSON invalid: {exc}") from exc
    if not isinstance(wrapper, dict):
        raise BootstrapError("target huayan-execution wrapper unreadable")
    execution = wrapper.get("huayan_execution")
    if not isinstance(execution, dict):
        raise BootstrapError("target huayan_execution object missing")
    work_goal_id = execution.get("work_goal_id")
    if not isinstance(work_goal_id, str) or not work_goal_id.strip():
        raise BootstrapError("target huayan-execution work_goal_id missing")
    return execution


def _ready_receipt(body: str) -> dict[str, Any]:
    if body.count(READY_MARKER) != 1:
        raise BootstrapError(
            "Ready read-back must contain exactly one ready-publication carrier")
    tail = body.split(READY_MARKER, 1)[1]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        raise BootstrapError("ready-publication JSON block missing")
    try:
        receipt = json.loads(match.group(1))
    except json.JSONDecodeError as exc:
        raise BootstrapError(f"ready-publication JSON invalid: {exc}") from exc
    if not isinstance(receipt, dict):
        raise BootstrapError("ready-publication carrier unreadable")
    return receipt


def _verify_actuator_target(root: Path, actuator: dict[str, Any], *,
                            require_ready: bool = False,
                            ready_epoch: str | None = None) -> dict[str, Any]:
    issue = actuator["issue"]
    issue_data = _gh_json(root, f"repos/{REPO}/issues/{issue}")
    if not isinstance(issue_data, dict):
        raise BootstrapError(f"target Issue #{issue} payload unreadable")
    if issue_data.get("state") != "open":
        raise ActuatorTaskBlocked(issue, "target Issue is no longer OPEN")
    body = str(issue_data.get("body") or "")
    try:
        execution = _execution_contract(body)
    except BootstrapError as exc:
        if require_ready:
            raise
        raise ActuatorTaskBlocked(
            issue, f"target execution contract invalid: {exc}") from exc
    live_work_goal = str(execution.get("work_goal_id") or "").strip()
    expected_work_goal = actuator["work_goal_id"].strip()
    if live_work_goal != expected_work_goal:
        raise ActuatorTaskBlocked(
            issue,
            "authorized actuator is stale: "
            f"work_goal_id={expected_work_goal!r} live={live_work_goal!r}")

    if require_ready:
        if execution.get("state") != "ready":
            raise BootstrapError(
                f"Issue #{issue} READY0 read-back state mismatch: "
                f"{execution.get('state')!r}")
        if not isinstance(ready_epoch, str) or not ready_epoch.strip():
            raise BootstrapError("READY0 result missing ready_epoch")
        receipt = _ready_receipt(body)
        if receipt.get("issue") != issue:
            raise BootstrapError("ready-publication Issue read-back mismatch")
        if receipt.get("work_goal_id") != expected_work_goal:
            raise BootstrapError("ready-publication Work Goal read-back mismatch")
        if receipt.get("ready_epoch") != ready_epoch:
            raise BootstrapError("ready-publication epoch read-back mismatch")
    return execution


def _validate_control_carrier(root: Path) -> None:
    carrier = _gh_json(root, f"repos/{REPO}/issues/{CONTROL_ISSUE}")
    if not isinstance(carrier, dict):
        raise BootstrapError("Owner dispatch control carrier payload unreadable")
    if carrier.get("state") != "open":
        raise BootstrapError(
            f"Owner dispatch control carrier #{CONTROL_ISSUE} is not OPEN")
    body = str(carrier.get("body") or "")
    if "Kind: production-control-carrier" not in body or "State: active" not in body:
        raise BootstrapError(
            f"Owner dispatch control carrier #{CONTROL_ISSUE} is not active/typed")


def _validate_actuator(payload: dict[str, Any]) -> dict[str, Any]:
    required = {
        "schema_version", "kind", "state", "action", "issue",
        "work_goal_id", "priority", "queue_order", "project_number",
    }
    missing = sorted(required - set(payload))
    if missing:
        raise BootstrapError(
            "Owner admission actuator missing: " + ", ".join(missing))
    if payload["schema_version"] != 1:
        raise BootstrapError("unsupported Owner admission actuator schema")
    if payload["kind"] != "owner-admission-actuator":
        raise BootstrapError("Owner admission actuator kind mismatch")
    if payload["state"] not in _ACTUATOR_STATES:
        raise BootstrapError(
            f"Owner admission actuator state invalid: {payload['state']!r}")
    if payload["action"] != "prepare-ready-v2":
        raise BootstrapError("unsupported Owner admission actuator action")
    if not isinstance(payload["issue"], int) or isinstance(payload["issue"], bool):
        raise BootstrapError("Owner admission actuator issue must be integer")
    if (not isinstance(payload["queue_order"], int)
            or isinstance(payload["queue_order"], bool)):
        raise BootstrapError("Owner admission actuator queue_order must be integer")
    if payload["priority"] not in _PRIORITY:
        raise BootstrapError("Owner admission actuator priority invalid")
    if payload["project_number"] != 2:
        raise BootstrapError("Owner admission actuator project mismatch")
    if (not isinstance(payload["work_goal_id"], str)
            or not payload["work_goal_id"].strip()):
        raise BootstrapError("Owner admission actuator work_goal_id missing")
    return payload


def discover_owner_actuators(root: Path) -> list[dict[str, Any]]:
    """Return unique authorized actuators; inactive lifecycle records are history."""
    _validate_control_carrier(root)
    records: list[dict[str, Any]] = []
    seen: set[tuple[int, str]] = set()
    for comment in _paged_issue_comments(root, CONTROL_ISSUE):
        payload = _extract_json_after_marker(
            str(comment.get("body") or ""), ACTUATOR_MARKER)
        if payload is None:
            continue
        record = _validate_actuator(payload)
        if record["state"] in _INACTIVE_ACTUATOR_STATES:
            continue

        key = (record["issue"], record["work_goal_id"])
        if key in seen:
            raise BootstrapError(
                "duplicate authorized Owner admission actuator for "
                f"Issue #{record['issue']} / {record['work_goal_id']}")
        seen.add(key)

        issue_data = _gh_json(root, f"repos/{REPO}/issues/{record['issue']}")
        if not isinstance(issue_data, dict) or issue_data.get("state") != "open":
            continue
        body = str(issue_data.get("body") or "")
        if ('"state": "ready"' in body
                and READY_MARKER in body):
            continue
        records.append(record)
    records.sort(
        key=lambda x: (_PRIORITY[x["priority"]], x["queue_order"], x["issue"]))
    return records


def _probe_ready(control_root: Path, profile: str | None) -> tuple[bool, str]:
    cmd = [
        sys.executable,
        str(control_root / "tools/ai-governance/self_discovery_core.py"),
        "--request", "run current ready work",
        "--no-claim",
    ]
    if profile:
        cmd += ["--profile", profile]
    proc = _run(cmd, cwd=control_root, capture=True, check=False)
    text = (proc.stdout or "") + (proc.stderr or "")
    if proc.returncode != 0:
        raise BootstrapError(
            f"remote-main Ready probe failed rc={proc.returncode}: {text.strip()}")
    selected = "selected package:" in text
    clean = "clean-exit: no eligible ready Package" in text
    if selected == clean:
        raise BootstrapError(
            "Ready probe did not produce exactly one selected/clean outcome")
    return selected, text


def _consume_one_actuator(control_root: Path,
                          actuator: dict[str, Any]) -> dict[str, Any]:
    """Consume one actuator; READY-PREP-BLOCK is task-local, not session-global."""
    _verify_actuator_target(control_root, actuator)
    cmd = [
        sys.executable,
        str(control_root / "tools/ai-governance/prepare_ready_v2.py"),
        "--issue", str(actuator["issue"]),
        "--project-number", str(actuator["project_number"]),
        "--project-owner", OWNER,
        "--repo", REPO,
        "--json",
    ]
    proc = _run(cmd, cwd=control_root, capture=True, check=False)
    text = (proc.stdout or "") + (proc.stderr or "")
    try:
        result = json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise BootstrapError(
            f"Owner admission actuator output invalid JSON: {exc}; {text.strip()}") from exc

    if proc.returncode != 0:
        if (isinstance(result, dict)
                and result.get("ok") is False
                and result.get("code") == "READY-PREP-BLOCK"
                and result.get("issue") == actuator["issue"]):
            raise ActuatorTaskBlocked(
                actuator["issue"], str(result.get("reason") or "READY-PREP-BLOCK"))
        raise BootstrapError(
            f"Owner admission actuator failed for Issue #{actuator['issue']}: "
            + text.strip())

    if result.get("ok") is not True or result.get("code") != "READY0":
        raise BootstrapError(
            f"Owner admission actuator did not return READY0: {result!r}")
    ready_epoch = result.get("ready_epoch")
    if not isinstance(ready_epoch, str) or not ready_epoch.strip():
        raise BootstrapError("Owner admission actuator READY0 missing ready_epoch")
    _verify_actuator_target(
        control_root, actuator, require_ready=True, ready_epoch=ready_epoch)
    print(
        f"owner-actuator: READY0 Issue #{actuator['issue']} "
        f"ready_epoch={ready_epoch}")
    return result


def run_remote_control_plane(control_root: Path, profile: str | None,
                             no_claim: bool) -> int:
    selected, probe_text = _probe_ready(control_root, profile)
    if not selected:
        actuators = discover_owner_actuators(control_root)
        if not actuators:
            sys.stdout.write(probe_text)
            print("bootstrap clean-exit: no Ready and no authorized Owner admission actuator")
            return 0

        local_blocks: list[str] = []
        for actuator in actuators:
            print(
                f"owner-actuator: consume Issue #{actuator['issue']} "
                f"priority={actuator['priority']} queue_order={actuator['queue_order']}")
            try:
                _consume_one_actuator(control_root, actuator)
            except ActuatorTaskBlocked as exc:
                diagnostic = f"Issue #{exc.issue}: {exc.reason}"
                local_blocks.append(diagnostic)
                print(f"owner-actuator: task-local BLOCK {diagnostic}")
                continue

            selected, probe_text = _probe_ready(control_root, profile)
            if not selected:
                raise BootstrapError(
                    "Owner actuator returned READY0 but Ready resolver still found no candidate")
            break

        if not selected:
            sys.stdout.write(probe_text)
            print("bootstrap clean-exit: no Ready; authorized Owner actuators blocked task-locally")
            for diagnostic in local_blocks:
                print(f"bootstrap local-block: {diagnostic}")
            return 0

    if no_claim:
        sys.stdout.write(probe_text)
        return 0

    cmd = [
        sys.executable,
        str(control_root / "tools/ai-governance/self_discovery_core.py"),
        "--request", "run current ready work",
    ]
    if profile:
        cmd += ["--profile", profile]
    proc = _run(cmd, cwd=control_root, capture=False, check=False)
    return proc.returncode


def main(argv: list[str] | None = None) -> int:
    # RB-06 hard cutover: the ORDINARY path is the Native-v2 control plane
    # (WC/Queue/Claim/Resolver/execution modules).  The legacy v1 actuator
    # bootstrap is retained ONLY behind the explicit bounded --legacy-audit
    # switch and is never an ordinary fallback.
    args_list = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args_list:
        return _legacy_bootstrap_main(args_list)
    return run_native_v2_session(argv)


def _legacy_bootstrap_main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="[LEGACY AUDIT ONLY] v1 actuator control plane")
    parser.add_argument("--legacy-audit", action="store_true")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    root = repo_root()
    sha = remote_main_sha(root)
    fetch_remote_main(root, sha)

    parent = Path(tempfile.mkdtemp(prefix="huayan-control-plane-")).resolve()
    control_root = parent / "main"
    added = False
    try:
        _run(["git", "worktree", "add", "--detach", "--force",
              str(control_root), sha], cwd=root, capture=False)
        added = True
        print(f"control-plane: remote-main@{sha}")
        return run_remote_control_plane(control_root, args.profile, args.no_claim)
    except BootstrapError as exc:
        print(f"BOOTSTRAP BLOCK: {exc}", file=sys.stderr)
        return 1
    finally:
        if added:
            subprocess.run(
                ["git", "worktree", "remove", "--force", str(control_root)],
                cwd=str(root), capture_output=True, text=True,
                encoding="utf-8", errors="replace")
        shutil.rmtree(parent, ignore_errors=True)


# --------------------------------------------------------------------------- #
# Native-v2 ordinary path (RB-06 hard cutover, #2579 packet).
# The ONE global Native-v2 queue is the ONLY ordinary entry: Open tasks ->
# exactly-one Work Control v2 -> deterministic Native Queue -> resolver ->
# (claim -> continuation -> execution modules delivered by RB-01..05).
# Queue empty is a normal terminal for the run, never a v1 fallback signal.
# --------------------------------------------------------------------------- #
def native_v2_queue_candidates(gh_json=None,
                               existing=None) -> list[dict[str, Any]]:
    """Deterministic candidate ordering straight from Work Controls.

    #2687 R2: enumeration is **page-bounded, not Issue-count bounded**.  The
    Issues LIST payload already carries ``body``, so Work Controls are parsed
    directly from the paged list response and no per-Issue GET is issued for
    enumeration.  The previous implementation did ``1 + N`` round-trips (list,
    then one detail GET per open Issue), which made intake minutes-scale at
    production Issue counts and is precisely the N+1 pattern R2 removes.

    ``existing`` lets a caller hand over an already-read page-bounded snapshot so
    a single execution does not enumerate the same queue twice.
    """
    import native_v2 as _nv2
    from agent_governance import work_control_v2 as _wc

    if existing is not None:
        listing = existing
    else:
        gh_json = gh_json or _nv2._gh_json
        listing = _read_open_issue_pages(gh_json)
    candidates: list[dict[str, Any]] = []
    for entry in listing or []:
        if not isinstance(entry, dict) or "pull_request" in entry:
            continue
        issue = int(entry.get("number"))
        control, code, diag = _wc.parse_work_control(str(entry.get("body") or ""))
        if code == _wc.WC2_MISSING:
            continue  # not a Native-v2 task
        candidates.append({"issue": issue, "control": control,
                           "control_code": code, "diagnosis": diag})
    candidates.sort(key=lambda c: (
        _wc._PRIORITY_ORDER.get(getattr(c["control"], "priority", "P9"), 9)
        if c["control"] else 9,
        getattr(c["control"], "queue_order", 1 << 30) if c["control"] else 1 << 30,
        c["issue"]))
    return candidates


def _read_open_issue_pages(gh_json, *, per_page: int = 100,
                           max_pages: int = 200) -> list[dict[str, Any]]:
    """Read every OPEN Issue page, refusing a partial snapshot.

    Bounded by ``max_pages`` and by monotonic cursor advance; a non-advancing
    cursor fails closed rather than looping.
    """
    out: list[dict[str, Any]] = []
    seen: set[str] = set()
    page = 1
    while True:
        if page > max_pages:
            raise BootstrapError(
                f"open issue enumeration exceeded {max_pages} pages")
        batch = gh_json(
            ["gh", "api", "--method", "GET",
             f"repos/{REPO}/issues?state=open&per_page={per_page}&page={page}"],
            f"open issues p{page}")
        if not isinstance(batch, list):
            raise BootstrapError(f"open issue page {page} unreadable")
        if not batch:
            return out
        signature = "|".join(str((item or {}).get("number")) for item in batch)
        if signature in seen:
            raise BootstrapError(
                f"open issue page {page} repeated; cursor not advancing")
        seen.add(signature)
        out.extend(item for item in batch if isinstance(item, dict))
        if len(batch) < per_page:
            return out
        page += 1


def run_native_v2_session(argv: list[str] | None = None, *,
                          agent_id: str = "local-senior-dev",
                          executor_profile: str = "HR-DEV-01",
                          gh_json=None,
                          resolver=None) -> int:
    """Ordinary Native-v2 session: ONE global queue, zero v1 fallback."""
    import json as _json

    import native_v2 as _nv2

    parser = argparse.ArgumentParser(
        description="Run the Native-v2 Developer control plane (one global queue)")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--agent-id", default=agent_id)
    parser.add_argument("--issue", type=int, default=None,
                        help="explicit task pointer (single-issue resolution)")
    parser.add_argument("--no-claim", action="store_true")
    args = parser.parse_args(argv)

    if resolver is None:
        def resolver(issue: int, *, stage: str):
            return _nv2.resolve_pre_claim(
                issue, agent_id=args.agent_id,
                executor_profile=executor_profile, gh_json=gh_json)

    issues = [args.issue] if args.issue else \
        [c["issue"] for c in native_v2_queue_candidates(gh_json)]
    stopped = None
    for issue in issues:
        try:
            decision = resolver(issue, stage="pre-claim")
        except _nv2.NativeV2Error as exc:
            stopped = {"issue": issue, "kind": "BLOCK",
                       "code": "B-TRANSPORT", "reason": str(exc)}
            break
        if decision.kind == "EXECUTE":
            print(_json.dumps({
                "ok": True, "queue_empty": False, "v1_fallback": False,
                "selected_issue": issue, "decision": decision.__dict__,
                "next_steps": ("publish Claim v2 -> post-claim resolver -> "
                               "developer execution context -> continuation")}))
            return 0
        if decision.kind == "BLOCK":
            stopped = {"issue": issue, "kind": decision.kind,
                       "code": decision.code, "reason": decision.reason}
            break
    payload = {"ok": True, "queue_empty": True, "v1_fallback": False,
               "stopped": stopped}
    print(_json.dumps(payload))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
