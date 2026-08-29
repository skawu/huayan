#!/usr/bin/env python3
"""Owner-side Ready Preparation / Publication Gate.

Ready is the sole ordinary Owner -> Developer dispatch event, therefore a Ready
package MUST already be admitted to the canonical GitHub Project and native WBS
hierarchy.  This command performs the Owner-owned sequence:

    defined/admission-pending
      -> Project/native-parent projection
      -> #2338 exact read-back
      -> publish Ready + ready-publication receipt

Developer execution must never use this command to repair admission after it has
received a Ready event.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import uuid
from dataclasses import replace
from pathlib import Path
from typing import Any, Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.ready_admission import (  # noqa: E402
    ReadyAdmissionError,
    collect_project_admission,
    evaluate_ready_admission,
    parse_expected_from_issue,
)
from agent_governance import carriers as carriers_v3  # noqa: E402 (#2372 frozen)
from agent_governance.transaction import (  # noqa: E402 (#2373 frozen)
    TransactionTransport, TxnRequest, run_transaction, OWNER_DOMAIN,
)

EXEC_MARKER = "<!-- huayan-execution:v1 -->"
READY_MARKER = "<!-- ready-publication:v1 -->"
_EXEC_RE = re.compile(
    r"(<!--\s*huayan-execution:v1\s*-->\s*```(?:json)?\s*)(\{.*?\})(\s*```)",
    re.DOTALL,
)
_READY_RE = re.compile(
    r"<!--\s*ready-publication:v1\s*-->\s*```(?:json)?\s*.*?\s*```",
    re.DOTALL,
)


class PrepareReadyError(Exception):
    """Fail-closed Owner Ready preparation error."""


def _gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(
        list(cmd), capture_output=True, text=True, encoding="utf-8",
        errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def _run(cmd: Sequence[str], context: str) -> str:
    rc, out, err = _gh(cmd)
    if rc != 0:
        raise PrepareReadyError(
            f"{context} failed: {(err or out or 'gh failed').strip()}")
    return out


def _read_issue(repo: str, issue: int) -> dict[str, Any]:
    raw = _run(["gh", "api", f"repos/{repo}/issues/{issue}"], "Issue read")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"Issue payload invalid JSON: {exc}") from exc
    if not isinstance(payload, dict):
        raise PrepareReadyError("Issue payload unreadable")
    return payload


def _issue_url(repo: str, issue: int) -> str:
    return f"https://github.com/{repo}/issues/{issue}"


def _ensure_project_item(project: int, owner: str, url: str,
                         existing_count: int, context: str) -> None:
    if existing_count > 1:
        raise PrepareReadyError(f"{context}: duplicate Project items")
    if existing_count == 1:
        return
    _run([
        "gh", "project", "item-add", str(project),
        "--owner", owner, "--url", url, "--format", "json",
    ], f"{context} Project admission")


def _set_project_field(project: int, owner: str, url: str,
                       field: str, value: str) -> None:
    _run([
        "gh", "project", "item-edit", str(project),
        "--owner", owner, "--url", url,
        "--field", field, "--value", value,
        "--format", "json",
    ], f"set Project field {field}")


def _ensure_native_parent(repo: str, child: int, parent: int,
                          live_parent: int | None) -> None:
    if live_parent == parent:
        return
    if live_parent is not None:
        raise PrepareReadyError(
            f"native parent conflict: live={live_parent} expected={parent}")
    _run([
        "gh", "issue", "edit", str(parent), "-R", repo,
        "--add-sub-issue", str(child),
    ], "native parent projection")


def _publish_ready_body(body: str, issue: int, expected,
                        project_number: int, ready_epoch: str) -> str:
    matches = list(_EXEC_RE.finditer(body))
    if len(matches) != 1:
        raise PrepareReadyError(
            f"expected exactly one huayan-execution carrier, found {len(matches)}")
    match = matches[0]
    try:
        wrapper = json.loads(match.group(2))
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"huayan-execution JSON invalid: {exc}") from exc
    execution = wrapper.get("huayan_execution")
    if not isinstance(execution, dict):
        raise PrepareReadyError("huayan_execution object missing")
    if execution.get("state") not in ("defined", "admission-pending"):
        raise PrepareReadyError(
            "Ready publication requires defined/admission-pending, got "
            f"{execution.get('state')!r}")
    work_goal = execution.get("work_goal_id")
    if not work_goal:
        raise PrepareReadyError("work_goal_id missing")

    execution["state"] = "ready"
    new_exec = (
        match.group(1)
        + json.dumps(wrapper, ensure_ascii=False, indent=2)
        + match.group(3)
    )
    updated = body[:match.start()] + new_exec + body[match.end():]

    receipt = {
        "schema_version": 1,
        "kind": "ready-publication",
        "issue": issue,
        "work_goal_id": work_goal,
        "project_number": project_number,
        "work_type": expected.work_type,
        "product_stage": expected.product_stage,
        "product_version": expected.product_version,
        "parent_wbs_number": expected.parent_wbs_number,
        "ready_epoch": ready_epoch,
    }
    receipt_block = (
        READY_MARKER + "\n```json\n"
        + json.dumps(receipt, ensure_ascii=False, indent=2)
        + "\n```"
    )
    if _READY_RE.search(updated):
        return _READY_RE.sub(receipt_block, updated, count=1)
    pos = updated.find(EXEC_MARKER)
    if pos < 0:
        raise PrepareReadyError("huayan-execution marker disappeared")
    return updated[:pos] + receipt_block + "\n\n" + updated[pos:]


def _publish_issue_body(repo: str, issue: int, body: str) -> dict[str, Any]:
    raw = _run([
        "gh", "api", f"repos/{repo}/issues/{issue}",
        "-X", "PATCH", "-f", f"body={body}",
    ], "Ready publication write")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(
            f"Ready publication response invalid JSON: {exc}") from exc
    if not isinstance(payload, dict):
        raise PrepareReadyError("Ready publication response unreadable")
    return payload


# --------------------------------------------------------------------------- #
# V3 (#2399 invariant F): canonical Owner Dispatch publication
# --------------------------------------------------------------------------- #

_OWNER_DISPATCH_COPY_KEYS = (
    "package_id", "work_goal_id", "priority", "queue_order",
    "executor_profile", "route", "dependencies", "base_policy",
    "owner_gate", "max_rounds", "planned_exit",
)


def _extract_execution(body: str) -> dict[str, Any]:
    """Extract the legacy ``huayan_execution`` wrapper dict (fail-closed)."""
    matches = list(_EXEC_RE.finditer(body or ""))
    if len(matches) != 1:
        raise PrepareReadyError(
            f"expected exactly one huayan-execution carrier, found {len(matches)}")
    try:
        wrapper = json.loads(matches[0].group(2))
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"huayan-execution JSON invalid: {exc}")
    execution = wrapper.get("huayan_execution") if isinstance(wrapper, dict) else None
    if not isinstance(execution, dict):
        raise PrepareReadyError("huayan_execution object missing")
    return execution


def _build_owner_dispatch_payload(execution: dict[str, Any], issue: int,
                                  dispatch_epoch: str) -> dict[str, Any]:
    """Derive the COMPLETE frozen ``huayan-owner-dispatch:v1`` identity.

    Fail-closed: any missing required source key is a hard error -- the
    canonical authority is never published incomplete (PR #2398 review
    blocker 3).
    """
    if not isinstance(execution, dict):
        raise PrepareReadyError("huayan_execution object missing")
    payload: dict[str, Any] = {
        "schema_version": 1,
        "issue": int(issue),
        "state": "ready",
        "current_round": 1,
        "dispatch_epoch": dispatch_epoch,
    }
    for key in _OWNER_DISPATCH_COPY_KEYS:
        if key not in execution or execution.get(key) in (None, ""):
            raise PrepareReadyError(
                "canonical owner-dispatch requires huayan_execution.%s "
                "(fail-closed; incomplete legacy payload is never promoted)"
                % key)
        payload[key] = execution[key]
    return payload


def _publish_ready_body_idempotent(body: str, issue: int, expected,
                                   project_number: int, ready_epoch: str) -> str:
    """Idempotent legacy Ready publication (used as the transaction mutator).

    defined/admission-pending -> publish; already-published with the SAME
    ready_epoch -> unchanged (retry-safe); already-published with a DIFFERENT
    epoch -> hard error (never re-epoch a published Ready).
    """
    match = list(_EXEC_RE.finditer(body))
    if match:
        try:
            wrapper = json.loads(match[0].group(2))
        except json.JSONDecodeError as exc:
            raise PrepareReadyError(f"huayan-execution JSON invalid: {exc}")
        state = ((wrapper.get("huayan_execution") or {}).get("state")
                 if isinstance(wrapper, dict) else None)
        if state == "ready":
            receipt = carriers_v3.read_legacy_ready_publication(body)
            if receipt and receipt.get("ready_epoch") == ready_epoch:
                return body
            raise PrepareReadyError(
                "Ready already published with a different epoch "
                f"(receipt={receipt.get('ready_epoch')!r}, run={ready_epoch!r})")
    return _publish_ready_body(body, issue, expected, project_number,
                               ready_epoch)


def _owner_transaction_transport(repo: str) -> TransactionTransport:
    def _read_issue(issue: int) -> str:
        out = _run(["gh", "api", f"repos/{repo}/issues/{int(issue)}"],
                   "Owner transaction live read")
        data = json.loads(out)
        return str(data.get("body") or "")

    def _write_issue(issue: int, body: str) -> dict[str, Any]:
        return _publish_issue_body(repo, issue, body)

    def _verify_live_claim(issue: int, claim: dict[str, Any]) -> bool:
        raise PrepareReadyError(
            "Owner-domain transaction never requires a developer claim")

    def _read_pr_head(branch: str) -> list[dict[str, Any]]:
        raise PrepareReadyError(
            "Owner Ready publication is not delivery-bound")

    return TransactionTransport(
        read_issue=_read_issue, write_issue=_write_issue,
        verify_live_claim=_verify_live_claim,
        read_canonical_pr_head=_read_pr_head)


def _publish_owner_dispatch(repo: str, issue: int, execution: dict[str, Any],
                            expected, project_number: int) -> str:
    """Publish Ready through the frozen transaction boundary (invariant F).

    ONE transaction writes the canonical ``huayan-owner-dispatch:v1`` carrier
    (complete identity, current dispatch_epoch) plus the legacy
    state=ready/receipt mutation.  A direct PATCH outside the boundary is
    forbidden.  Returns the dispatch_epoch (existing epoch is reused on
    retry; exactly-once).
    """
    tr = _owner_transaction_transport(repo)
    live_body = tr.read_issue(issue)
    od_cls = carriers_v3.classify_carrier(
        live_body, carriers_v3.OWNER_DISPATCH_MARKER, "owner-dispatch")
    if od_cls.hard_block:
        raise PrepareReadyError(
            "owner-dispatch carrier %s: %s" % (od_cls.state, od_cls.error))
    if od_cls.is_valid:
        dispatch_epoch = od_cls.payload.get("dispatch_epoch")
        if not dispatch_epoch:
            raise PrepareReadyError(
                "existing owner-dispatch carrier lacks dispatch_epoch")
        expected_fingerprint: str | None = od_cls.fingerprint
    else:
        dispatch_epoch = uuid.uuid4().hex
        expected_fingerprint = None
    receipt = carriers_v3.read_legacy_ready_publication(live_body)
    if receipt and receipt.get("ready_epoch"):
        ready_epoch = str(receipt["ready_epoch"])
    else:
        ready_epoch = uuid.uuid4().hex
    payload = _build_owner_dispatch_payload(execution, issue, dispatch_epoch)

    def _mutator(body: str) -> str:
        return _publish_ready_body_idempotent(
            body, issue, expected, project_number, ready_epoch)

    req = TxnRequest(
        writer_domain=OWNER_DOMAIN, carrier_kind="owner-dispatch",
        issue=int(issue), work_goal_id=str(payload["work_goal_id"]),
        dispatch_epoch=dispatch_epoch, desired_payload=payload,
        expected_fingerprint=expected_fingerprint,
        expected_state=(od_cls.payload.get("state")
                        if od_cls.is_valid else None),
        extra_body_mutator=_mutator)
    txn = run_transaction(tr, req)
    if not txn.ok:
        raise PrepareReadyError(
            "owner-dispatch publication BLOCK [%s]: %s"
            % (txn.code, txn.reason))
    return dispatch_epoch


def prepare_ready(repo: str, issue: int, project_number: int,
                  project_owner: str) -> dict[str, Any]:
    issue_data = _read_issue(repo, issue)
    try:
        expected = parse_expected_from_issue(issue_data)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc

    if expected.owner_gate.strip().lower() != "approved":
        raise PrepareReadyError(
            f"Owner Gate must be approved, got {expected.owner_gate!r}")
    if expected.package_state not in ("defined", "admission-pending"):
        raise PrepareReadyError(
            "package must be defined/admission-pending before Ready publication, "
            f"got {expected.package_state!r}")

    # Read current admission facts first.  GATE162/GATE166 are expected during
    # preparation; duplicate/transport ambiguity remains fail-closed.
    try:
        before = collect_project_admission(
            issue, project_number,
            parent_issue=expected.parent_wbs_number,
            repo=repo, gh_cmd=_gh)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc
    if before.item_count > 1 or before.parent_item_count > 1:
        raise PrepareReadyError("duplicate Project item detected before projection")

    child_url = _issue_url(repo, issue)
    parent_url = _issue_url(repo, expected.parent_wbs_number)
    _ensure_project_item(
        project_number, project_owner, parent_url,
        before.parent_item_count, f"Parent WBS #{expected.parent_wbs_number}")
    _ensure_project_item(
        project_number, project_owner, child_url,
        before.item_count, f"Issue #{issue}")

    _set_project_field(
        project_number, project_owner, child_url,
        "WorkType", expected.work_type)
    _set_project_field(
        project_number, project_owner, child_url,
        "ProductStage", expected.product_stage)
    _set_project_field(
        project_number, project_owner, child_url,
        "产品版本", expected.product_version)
    _ensure_native_parent(
        repo, issue, expected.parent_wbs_number, before.github_parent_number)

    # #2338 remains the canonical admission verifier.  We compare against the
    # target Ready state but do not publish Ready until this exact read-back PASS.
    try:
        after = collect_project_admission(
            issue, project_number,
            parent_issue=expected.parent_wbs_number,
            repo=repo, gh_cmd=_gh)
    except ReadyAdmissionError as exc:
        raise PrepareReadyError(str(exc)) from exc
    admission = evaluate_ready_admission(
        after, replace(expected, package_state="ready"))
    if not admission.get("ok"):
        raise PrepareReadyError(
            f"projection read-back failed [{admission.get('code')}]: "
            f"{admission.get('reason')}")

    ready_epoch = uuid.uuid4().hex
    # V3 (#2399 invariant F): the publication write goes through the frozen
    # transaction boundary and emits the canonical owner-dispatch carrier with
    # a current dispatch_epoch, alongside the legacy ready state + receipt.
    try:
        issue_data_ready = _read_issue(repo, issue)
        execution = _extract_execution(str(issue_data_ready.get("body") or ""))
        dispatch_epoch = _publish_owner_dispatch(
            repo, issue, execution, expected, project_number)
    except PrepareReadyError:
        raise
    except Exception as exc:  # noqa: BLE001 -- fail-closed publication
        raise PrepareReadyError(f"canonical Ready publication failed: {exc}")

    # Exact post-publication read-back.  Ready is not considered emitted until
    # both the Owner state and publication receipt are visible from GitHub --
    # AND the canonical owner-dispatch carrier round-trips its full identity.
    readback = _read_issue(repo, issue)
    body = str(readback.get("body") or "")
    if READY_MARKER not in body or ready_epoch not in body:
        raise PrepareReadyError("Ready publication receipt read-back mismatch")
    if '"state": "ready"' not in body:
        raise PrepareReadyError("Ready state read-back mismatch")
    od_readback = carriers_v3.classify_carrier(
        body, carriers_v3.OWNER_DISPATCH_MARKER, "owner-dispatch")
    if not od_readback.is_valid:
        raise PrepareReadyError(
            "canonical owner-dispatch read-back is not VALID (%s: %s)"
            % (od_readback.state, od_readback.error))
    if od_readback.payload.get("dispatch_epoch") != dispatch_epoch:
        raise PrepareReadyError("dispatch_epoch read-back mismatch")

    return {
        "ok": True,
        "code": "READY0",
        "issue": issue,
        "project_number": project_number,
        "ready_epoch": ready_epoch,
        "dispatch_epoch": dispatch_epoch,
        "admission": admission,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="prepare_ready",
        description="Owner Ready Preparation / Publication Gate")
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--project-number", type=int, default=2)
    parser.add_argument("--project-owner", default="skawu")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    try:
        result = prepare_ready(
            args.repo, args.issue, args.project_number, args.project_owner)
    except PrepareReadyError as exc:
        result = {
            "ok": False,
            "code": "READY-PREP-BLOCK",
            "issue": args.issue,
            "reason": str(exc),
        }
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [READY-PREP] {exc}")
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
          else f"PASS [READY0] Issue #{args.issue} is executable Ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
