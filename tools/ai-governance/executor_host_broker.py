#!/usr/bin/env python3
"""Canonical ADS Executor Host Action Broker (#2776 Availability A0-A3).

The accepted context/edit/run implementation lives in the private sibling
``_executor_host_broker_core`` after a source-only extraction. This public
module remains the ONE Host Action Broker entry and adds semantic terminalization
through the already-frozen Result-v2 channel. No OpenCode/Host/process return
code, command success, push success or empty queue is a Task terminal; only a
successful explicit ``terminal`` call may publish the durable Result. Session
ownership stays with the Host launcher until the controlled child has exited and
the exact Result has been read back.
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from dataclasses import dataclass
from pathlib import Path
from types import SimpleNamespace
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import _executor_host_broker_core as _core  # noqa: E402
from _executor_host_broker_core import *  # noqa: F401,F403,E402
import native_v2_result as result_v2  # noqa: E402
from agent_governance import github_store as github_store  # noqa: E402
from agent_governance import roles as role_model  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

ENV_EXECUTOR_PROFILE = "HUAYAN_ADS_EXECUTOR_PROFILE"
ADS_TERMINAL_INVALID = "ADS_TERMINAL_INVALID"
ADS_TERMINAL_CONTROL_REFUSED = "ADS_TERMINAL_CONTROL_REFUSED"
ADS_TERMINAL_HYGIENE_REFUSED = "ADS_TERMINAL_HYGIENE_REFUSED"
ADS_TERMINAL_DELIVERY_REFUSED = "ADS_TERMINAL_DELIVERY_REFUSED"
ADS_TERMINAL_RESULT_REFUSED = "ADS_TERMINAL_RESULT_REFUSED"
ADS_TERMINAL_WRITE_REFUSED = "ADS_TERMINAL_WRITE_REFUSED"
# Retained as an append-only/stable machine-code surface. Exact-own release is
# now performed by the Host launcher after controlled child exit/readback.
ADS_TERMINAL_RELEASE_REFUSED = "ADS_TERMINAL_RELEASE_REFUSED"
_RESULT0 = "RESULT0"
_SHA40 = re.compile(r"^[0-9a-f]{40}$")


def _canonical_executor_profile(value: Any, *, error_code: str) -> str:
    """Normalize compatibility input and require one enabled Executor Profile."""
    raw = str(value or "").strip()
    if not raw:
        raise BrokerError(error_code, "Executor Profile is missing")
    try:
        canonical = role_model.normalize_role_id(raw)
    except role_model.RoleModelError as exc:
        raise BrokerError(error_code, f"invalid Executor Profile: {exc}") from exc
    if role_model.role_family(canonical) != "executor":
        raise BrokerError(
            error_code,
            f"profile {canonical!r} is not an Executor Profile",
        )
    if not role_model.is_enabled_profile(canonical):
        raise BrokerError(
            error_code,
            f"Executor Profile {canonical!r} is not enabled by the Project Role Manifest",
        )
    return canonical


@dataclass(frozen=True)
class HostContext(_core.HostContext):
    """A0 Host identity including semantic Executor Profile.

    Synthetic unit contexts keep the Huayan developer profile default for
    compatibility; production ``from_env`` never defaults it. Legacy Role IDs
    may arrive as compatibility input, but the Host Context stores only the
    canonical enabled Executor Profile.
    """

    executor_profile: str = "EXECUTOR.DEVELOPER"

    @classmethod
    def from_env(cls, env: dict[str, str] | None = None) -> "HostContext":
        values = os.environ if env is None else env
        base = _core.HostContext.from_env(values)
        profile = str(values.get(ENV_EXECUTOR_PROFILE) or "").strip()
        if not profile:
            raise BrokerError(
                ADS_HOST_CONTEXT_MISSING,
                f"maintained Host launcher did not bind: {ENV_EXECUTOR_PROFILE}",
            )
        canonical_profile = _canonical_executor_profile(
            profile, error_code=ADS_HOST_CONTEXT_MISSING)
        return cls(
            repository_root=base.repository_root,
            repository=base.repository,
            writer_id=base.writer_id,
            workspace_id=base.workspace_id,
            runtime_instance_id=base.runtime_instance_id,
            lease_id=base.lease_id,
            executor_profile=canonical_profile,
        )


def _terminal_payload(payload: dict[str, Any]) -> tuple[str, str, dict[str, Any]]:
    status = str(payload.get("status") or "").strip()
    summary = str(payload.get("summary") or "").strip()
    raw = payload.get("evidence_json")
    if status not in result_v2.RESULT_STATUSES:
        raise BrokerError(
            ADS_TERMINAL_INVALID,
            f"status must be one of {tuple(result_v2.RESULT_STATUSES)!r}",
        )
    if not summary or len(summary) > 4000:
        raise BrokerError(ADS_TERMINAL_INVALID, "summary must be 1..4000 characters")
    if not isinstance(raw, str) or not raw.strip():
        raise BrokerError(ADS_TERMINAL_INVALID, "evidence_json must be a JSON object string")
    try:
        evidence = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise BrokerError(ADS_TERMINAL_INVALID, f"evidence_json is invalid JSON: {exc}") from exc
    if not isinstance(evidence, dict):
        raise BrokerError(ADS_TERMINAL_INVALID, "evidence_json must decode to an object")
    if "host-terminal-summary" in evidence:
        raise BrokerError(
            ADS_TERMINAL_INVALID,
            "evidence key 'host-terminal-summary' is reserved by the Host Broker",
        )
    evidence = dict(evidence)
    evidence["host-terminal-summary"] = summary
    return status, summary, evidence


def _terminal_store(context: HostContext) -> github_store.GitHubStore:
    try:
        capability = github_store.WriteCapability(
            "Executor Host explicit semantic Result publication",
            writer_id=context.writer_id,
            workspace_id=context.workspace_id,
            lease_id=context.lease_id,
        )
        return github_store.GitHubStore(
            context.repository,
            repo_root=context.repository_root,
            write_capability=capability,
        )
    except github_store.GitHubStoreError as exc:
        raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, str(exc)) from exc


def _fresh_control(store: Any, assignment: Any, context: HostContext) -> wc.WorkControlV2:
    packet = assignment.packet
    try:
        issue = int(packet.get("issue") or 0)
        issue_data = store.read_issue(issue)
    except (ValueError, TypeError, github_store.GitHubStoreError) as exc:
        raise BrokerError(ADS_TERMINAL_CONTROL_REFUSED, f"fresh task Issue unreadable: {exc}") from exc
    if issue <= 0 or str(issue_data.get("state") or "") != "open":
        raise BrokerError(ADS_TERMINAL_CONTROL_REFUSED, "CURRENT task Issue is not OPEN/readable")
    control, code, diagnosis = wc.parse_work_control(str(issue_data.get("body") or ""))
    if code != wc.WC2_OK or control is None:
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            f"CURRENT Work Control unreadable ({code}: {diagnosis})",
        )
    expected = {
        "issue": packet.get("issue"),
        "work_goal_id": packet.get("work_goal_id"),
        "package_id": packet.get("package_id"),
        "dispatch_id": packet.get("dispatch_id"),
        "round": packet.get("round"),
    }
    observed = {
        "issue": control.issue,
        "work_goal_id": control.work_goal_id,
        "package_id": control.package_id,
        "dispatch_id": control.dispatch_id,
        "round": control.round,
    }
    if any(str(observed[key]) != str(expected[key]) for key in expected):
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            f"CURRENT Work Control no longer matches Assignment binding: expected={expected!r} observed={observed!r}",
        )
    if control.state != wc.STATE_READY:
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            f"CURRENT Work Control state={control.state!r} is not executable",
        )
    control_profile = _canonical_executor_profile(
        control.executor_profile, error_code=ADS_TERMINAL_CONTROL_REFUSED)
    if control_profile != context.executor_profile:
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            "CURRENT Work Control executor_profile does not match Host profile",
        )
    return control


def _local_terminal_hygiene(context: HostContext, packet: dict[str, Any]) -> str:
    """Prove this Host still owns one clean Assignment branch before terminal."""
    deadline = _core._deadline(packet)
    branch = _core._git_text(
        ["git", "symbolic-ref", "--quiet", "--short", "HEAD"],
        context=context, deadline=deadline)
    if branch != str(packet.get("branch") or ""):
        raise BrokerError(
            ADS_TERMINAL_HYGIENE_REFUSED,
            f"checked-out branch {branch!r} != Assignment branch {packet.get('branch')!r}",
        )
    dirty = _core._git_text(
        ["git", "status", "--porcelain=v1", "--untracked-files=all"],
        context=context, deadline=deadline)
    if dirty:
        raise BrokerError(
            ADS_TERMINAL_HYGIENE_REFUSED,
            "workspace is not clean; terminal publication would orphan mutable state",
        )
    head = _core._git_text(
        ["git", "rev-parse", "HEAD"], context=context, deadline=deadline).lower()
    if not _SHA40.fullmatch(head):
        raise BrokerError(ADS_TERMINAL_HYGIENE_REFUSED, "local HEAD is not exact 40-hex")
    _core._require_live_ownership(context)
    return head


def _waiting_review_binding(store: Any, packet: dict[str, Any], *,
                            local_head: str, context: HostContext) -> tuple[int, str]:
    try:
        pr_number = int(packet.get("pr") or 0)
        pr = store.read_pr(pr_number)
    except (TypeError, ValueError, github_store.GitHubStoreError) as exc:
        raise BrokerError(ADS_TERMINAL_DELIVERY_REFUSED, f"delivery PR unreadable: {exc}") from exc
    if pr_number <= 0 or str(pr.get("state") or "") != "open":
        raise BrokerError(ADS_TERMINAL_DELIVERY_REFUSED, "waiting-review requires the CURRENT OPEN delivery PR")
    head = pr.get("head") or {}
    live_sha = str(head.get("sha") or "").strip().lower()
    live_branch = str(head.get("ref") or "").strip()
    live_repo = str(((head.get("repo") or {}).get("full_name")) or "").strip()
    if not _SHA40.fullmatch(live_sha):
        raise BrokerError(ADS_TERMINAL_DELIVERY_REFUSED, "delivery PR head SHA unreadable")
    if live_branch != str(packet.get("branch") or "") or live_repo != context.repository:
        raise BrokerError(
            ADS_TERMINAL_DELIVERY_REFUSED,
            "delivery PR does not bind the Assignment branch in the canonical repository",
        )
    try:
        branch_head = str(store.read_branch_head(live_branch) or "").strip().lower()
    except github_store.GitHubStoreError as exc:
        raise BrokerError(ADS_TERMINAL_DELIVERY_REFUSED, str(exc)) from exc
    if branch_head != live_sha or local_head != live_sha:
        raise BrokerError(
            ADS_TERMINAL_DELIVERY_REFUSED,
            "waiting-review requires local HEAD == canonical branch HEAD == live PR head",
        )
    expected = str(packet.get("expected_remote_head") or "").strip().lower()
    if not _SHA40.fullmatch(expected):
        raise BrokerError(
            ADS_TERMINAL_DELIVERY_REFUSED,
            "waiting-review requires an exact Assignment expected_remote_head",
        )
    if live_sha == expected:
        raise BrokerError(
            ADS_TERMINAL_DELIVERY_REFUSED,
            "waiting-review requires a real source delta beyond Assignment expected_remote_head",
        )
    return pr_number, live_sha


def _result_transport(store: Any, *, issue: int, repository: str) -> Callable[[list[str], str], Any]:
    """Narrow Result-v2 transport over the ONE root-bound Store.

    Read commands use the Store transport. The only mutating argv accepted is
    the exact Result comment append generated by ``native_v2_result``; arbitrary
    writable Store access is never exposed to the managed Executor.
    """
    endpoint = f"repos/{repository}/issues/{issue}/comments"

    def gh_json(command: list[str], label: str) -> Any:
        cmd = [str(item) for item in command]
        args = github_store._command_args(cmd)
        if github_store._is_write_argv(args):
            exact = (
                len(cmd) == 5
                and cmd[:3] == ["gh", "api", endpoint]
                and cmd[3] == "-f"
                and cmd[4].startswith("body=")
            )
            if not exact:
                raise BrokerError(
                    ADS_TERMINAL_WRITE_REFUSED,
                    f"Result transport refused non-canonical write argv: {cmd[:4]!r}",
                )
            body = cmd[4][5:]
            try:
                readback = store.create_comment(
                    issue, body,
                    verifier=lambda item: str(item.get("body") or "") == body,
                )
            except github_store.GitHubStoreError as exc:
                raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, str(exc)) from exc
            return readback.payload
        try:
            return store.json(cmd, label)
        except github_store.GitHubStoreError as exc:
            raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, str(exc)) from exc

    return gh_json


def terminal_action(
    context: HostContext,
    payload: dict[str, Any],
    *,
    assignment_json: Callable[[list[str], str], Any] | None = None,
    store: Any | None = None,
) -> dict[str, Any]:
    """Publish one explicit semantic Result and retain session ownership.

    Result publication is append-only/idempotent under Result-v2 semantics. A
    failed/absent Result never changes ownership. Even after successful Result
    readback, the Broker deliberately retains the exact session owner: the Host
    launcher releases it only after the controlled OpenCode child has exited and
    the same runtime Result has been read back again.
    """
    status, summary, evidence = _terminal_payload(payload)
    _live, assignment = _core._fresh_assignment(context, gh_json=assignment_json)
    initial_signature = _core._assignment_signature(assignment)
    packet = dict(assignment.packet)
    canonical_store = store or _terminal_store(context)
    control = _fresh_control(canonical_store, assignment, context)
    local_head = _local_terminal_hygiene(context, packet)

    active_pr: int | None = None
    result_head: str | None = None
    if status == result_v2.STATUS_WAITING_REVIEW:
        active_pr, result_head = _waiting_review_binding(
            canonical_store, packet, local_head=local_head, context=context)

    # Fresh-read Assignment again after local/GitHub terminal preflight. A
    # withdrawal/rotation while those reads were in flight invalidates terminal.
    _live, current = _core._fresh_assignment(context, gh_json=assignment_json)
    if _core._assignment_signature(current) != initial_signature:
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            "CURRENT Assignment changed during terminal preflight",
        )
    # Work Control can change without changing Assignment packet text; bind the
    # exact revision a second time immediately before immutable publication.
    current_control = _fresh_control(canonical_store, current, context)
    if current_control != control:
        raise BrokerError(
            ADS_TERMINAL_CONTROL_REFUSED,
            "CURRENT Work Control changed during terminal preflight",
        )
    _core._require_live_ownership(context)

    routing_action = {
        result_v2.STATUS_WAITING_REVIEW: "Owner review",
        result_v2.STATUS_BLOCKED: "Owner technical action per Result routing",
        result_v2.STATUS_NEEDS_DECISION: "Owner decision per Result routing",
        result_v2.STATUS_FAILED_MECHANICAL: "Owner mechanical recovery per Result routing",
    }[status]
    try:
        result = result_v2.build_result(
            issue=control.issue,
            work_goal_id=control.work_goal_id,
            package_id=control.package_id,
            dispatch_id=control.dispatch_id,
            status=status,
            round=control.round,
            agent_id=context.runtime_instance_id,
            evidence=evidence,
            active_pr=active_pr,
            head_sha=result_head,
            question_or_action=summary,
            recommended_next_action=routing_action,
            required_evidence=wc.required_evidence_projection(control),
        )
        bridge = _result_transport(
            canonical_store, issue=control.issue, repository=context.repository)
        published = result_v2.publish_result(
            control.issue,
            result,
            repo=context.repository,
            gh_json=bridge,
            read_comments=canonical_store.fetch_comments,
            read_issue=canonical_store.read_issue,
            expected_revision=int(control.revision),
            prepared_control=control,
        )
    except BrokerError:
        raise
    except (result_v2.ResultV2Error, github_store.GitHubStoreError) as exc:
        raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, str(exc)) from exc

    selected = published.get("result") if isinstance(published, dict) else None
    if not isinstance(selected, dict) or not published.get("ok"):
        raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, "Result publication lacks exact canonical readback")
    if result_v2._semantics(selected) != result_v2._semantics(result):
        raise BrokerError(ADS_TERMINAL_RESULT_REFUSED, "Result exact semantic readback mismatch")
    if bool(published.get("idempotent", False)):
        raise BrokerError(
            ADS_TERMINAL_RESULT_REFUSED,
            "semantic terminal already exists for this dispatch/runtime; duplicate terminal refused",
        )
    # Keep the session owner live through the remainder of the OpenCode process.
    # This is a deliberate A1 boundary: the Broker may prove terminal semantics,
    # but only the supervising Host owns session-lifetime release authority.
    _core._require_live_ownership(context)

    return {
        "ok": True,
        "code": _RESULT0,
        "result_v2": selected,
        "idempotent": False,
        "packet_id": packet.get("packet_id"),
        "assignment_generation": assignment.assignment_generation,
        "runtime_instance_id": context.runtime_instance_id,
        "ownership_released": False,
        "ownership_retained": True,
    }


def dispatch(operation: str, payload: dict[str, Any], *, context: HostContext) -> dict[str, Any]:
    if operation == "terminal":
        return terminal_action(context, payload)
    return _core.dispatch(operation, payload, context=context)


def _read_payload(json_stdin: bool) -> dict[str, Any]:
    return _core._read_payload(json_stdin)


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
