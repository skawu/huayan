#!/usr/bin/env python3
"""V3 Control Plane canonical GitHub transaction boundary (Issue #2373).

Every canonical carrier mutation MUST pass through :func:`run_transaction`:

    read_live -> parse/classify -> compare(expected) -> authorize(writer,target)
    -> write -> read_back -> compare(desired) -> revalidate bindings -> receipt

A local string transform is NOT a transaction and cannot authorize subsequent
side effects.  Cross-domain writes are rejected before any GitHub mutation
(``TXN_WRITER_DOMAIN_VIOLATION``), which is what makes the #2355
"owner-carrier rewritten by developer helper" failure class impossible.
"""
from __future__ import annotations

import json
import subprocess
import uuid
from dataclasses import dataclass
from datetime import datetime, timezone
from enum import Enum
from typing import Any, Callable, Sequence

from .carriers import (
    ENVELOPE_KEYS,
    CarrierKind,
    CarrierPresence,
    CarrierState,
    classify,
    classify_all,
    fingerprint_of,
    _BLOCK_RES,
    MARKERS,
    SCHEMA_VERSION,
)

WRITER_OWNER = "owner"
WRITER_DEVELOPER = "developer"

#: Ownership matrix: no field has two ordinary writers (#2372 §2).
WRITABLE_DOMAINS: dict[str, frozenset[CarrierKind]] = {
    WRITER_OWNER: frozenset((
        CarrierKind.OWNER_DISPATCH,
        CarrierKind.CORRECTION_AUTHORITY,
    )),
    WRITER_DEVELOPER: frozenset((CarrierKind.DEVELOPER_RUNTIME,)),
}


class TxnCode(str, Enum):
    APPLIED = "TXN_APPLIED"
    ALREADY_APPLIED = "TXN_ALREADY_APPLIED"
    BLOCK_WRITER_DOMAIN = "TXN_WRITER_DOMAIN_VIOLATION"
    BLOCK_CARRIER_INVALID = "TXN_CARRIER_INVALID"
    BLOCK_PRECONDITION = "TXN_PRECONDITION_MISMATCH"
    BLOCK_TRANSPORT = "TXN_TRANSPORT_FAILURE"
    BLOCK_READBACK = "TXN_READBACK_MISMATCH"
    BLOCK_BINDING_DRIFT = "TXN_BINDING_DRIFT"
    BLOCK_CLAIM = "TXN_CLAIM_INVALID"


BLOCK_CODES = frozenset(code for code in TxnCode
                        if code not in (TxnCode.APPLIED, TxnCode.ALREADY_APPLIED))


class TransactionError(Exception):
    """Fail-closed transaction error."""


@dataclass(frozen=True)
class TxnRequest:
    repo: str
    issue: int
    kind: CarrierKind
    writer_role: str
    desired: dict[str, Any]
    #: Carrier states the caller believes are live.  Mismatch => BLOCK.
    expected_presence: frozenset[CarrierPresence] | None = None
    expected_fingerprint: str | None = None
    #: Delivery bindings revalidated after the write.
    binding_pr: int | None = None
    binding_head: str | None = None
    dispatch_epoch: str | None = None
    work_goal_id: str | None = None
    #: Developer Runtime writes require a current claim.
    claim_id: str | None = None
    agent_id: str | None = None


@dataclass(frozen=True)
class TxnReceipt:
    txn_id: str
    carrier_kind: str
    issue: int
    work_goal_id: str | None
    dispatch_epoch: str | None
    before_fingerprint: str | None
    after_fingerprint: str | None
    writer_role: str
    binding_pr: int | None
    binding_head: str | None
    read_at: str
    wrote_at: str | None
    readback_at: str | None
    result: str

    def as_dict(self) -> dict[str, Any]:
        return {
            "txn_id": self.txn_id,
            "carrier_kind": self.carrier_kind,
            "issue": self.issue,
            "work_goal_id": self.work_goal_id,
            "dispatch_epoch": self.dispatch_epoch,
            "before_fingerprint": self.before_fingerprint,
            "after_fingerprint": self.after_fingerprint,
            "writer_role": self.writer_role,
            "binding_pr": self.binding_pr,
            "binding_head": self.binding_head,
            "read_at": self.read_at,
            "wrote_at": self.wrote_at,
            "readback_at": self.readback_at,
            "result": self.result,
        }


@dataclass(frozen=True)
class TxnResult:
    ok: bool
    code: TxnCode
    receipt: TxnReceipt | None = None
    error: str | None = None


def _now() -> str:
    return datetime.now(timezone.utc).isoformat()


def default_gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(list(cmd), capture_output=True, text=True,
                          encoding="utf-8", errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def authorize(writer_role: str, target: CarrierKind) -> str | None:
    """Return an error string when ``writer_role`` may not write ``target``."""
    allowed = WRITABLE_DOMAINS.get(writer_role)
    if allowed is None:
        return "unknown writer role %r" % writer_role
    if target not in allowed:
        return ("writer role %r may not write carrier %s "
                "(TXN_WRITER_DOMAIN_VIOLATION)" % (writer_role, target.value))
    return None


def render_carrier_block(kind: CarrierKind, payload: dict[str, Any],
                         marker: str | None = None) -> str:
    marker = marker or MARKERS[kind][0]
    envelope = ENVELOPE_KEYS[kind]
    body = json.dumps({envelope: payload}, ensure_ascii=False, indent=2)
    return "%s\n```json\n%s\n```" % (marker, body)


def upsert_carrier_block(text: str, kind: CarrierKind,
                         payload: dict[str, Any]) -> str:
    """Replace this domain's block in place, leaving everything else byte-identical.

    Only the target carrier domain is touched; other domains and all surrounding
    prose are preserved so the read-back can prove "zero unrelated delta".
    """
    for marker in MARKERS[kind]:
        matches = list(_BLOCK_RES[marker].finditer(text))
        if matches:
            match = matches[0]
            return (text[:match.start()]
                    + render_carrier_block(kind, payload, marker=marker)
                    + text[match.end():])
    block = render_carrier_block(kind, payload)
    if not text:
        return block
    return text.rstrip("\n") + "\n\n" + block + "\n"


def _read_issue(repo: str, issue: int, gh_cmd) -> dict[str, Any]:
    rc, out, err = gh_cmd(["gh", "api", "repos/%s/issues/%d" % (repo, issue)])
    if rc != 0:
        raise TransactionError("issue read failed: %s"
                               % (err or out or "gh failed").strip())
    try:
        payload = json.loads(out)
    except json.JSONDecodeError as exc:
        raise TransactionError("issue payload invalid JSON: %s" % exc) from exc
    if not isinstance(payload, dict):
        raise TransactionError("issue payload unreadable")
    return payload


def run_transaction(request: TxnRequest, gh_cmd: Callable = default_gh,
                    *, binding_probe: Callable[[], tuple[int | None, str | None]]
                    | None = None) -> TxnResult:
    """Execute one canonical carrier transaction, fail-closed on any anomaly."""
    txn_id = uuid.uuid4().hex
    read_at = _now()
    epoch = request.dispatch_epoch
    goal = request.work_goal_id

    def receipt(code: TxnCode, before, after, wrote_at, readback_at) -> TxnReceipt:
        return TxnReceipt(
            txn_id=txn_id,
            carrier_kind=request.kind.value,
            issue=request.issue,
            work_goal_id=goal,
            dispatch_epoch=epoch,
            before_fingerprint=before,
            after_fingerprint=after,
            writer_role=request.writer_role,
            binding_pr=request.binding_pr,
            binding_head=request.binding_head,
            read_at=read_at,
            wrote_at=wrote_at,
            readback_at=readback_at,
            result=code.value,
        )

    # --- 0. authorize BEFORE any live read can be acted upon -----------------
    denied = authorize(request.writer_role, request.kind)
    if denied is not None:
        return TxnResult(False, TxnCode.BLOCK_WRITER_DOMAIN,
                         receipt(TxnCode.BLOCK_WRITER_DOMAIN, None, None,
                                 None, None),
                         denied)

    if (request.kind is CarrierKind.DEVELOPER_RUNTIME
            and request.writer_role == WRITER_DEVELOPER
            and not request.claim_id):
        return TxnResult(False, TxnCode.BLOCK_CLAIM,
                         receipt(TxnCode.BLOCK_CLAIM, None, None, None, None),
                         "Developer Runtime write requires a current claim_id")

    # --- 1. read_live + parse/classify --------------------------------------
    try:
        live = _read_issue(request.repo, request.issue, gh_cmd)
    except TransactionError as exc:
        return TxnResult(False, TxnCode.BLOCK_TRANSPORT,
                         receipt(TxnCode.BLOCK_TRANSPORT, None, None, None, None),
                         str(exc))
    body = str(live.get("body") or "")
    binding = {
        "work_goal_id": goal,
        "dispatch_epoch": epoch,
        "pr": request.binding_pr,
        "reviewed_head": request.binding_head,
    }
    states = classify_all(body, binding=binding)
    before = states[request.kind]

    # --- 2. compare(expected) ------------------------------------------------
    if before.blocks:
        code = (TxnCode.BLOCK_CARRIER_INVALID
                if before.presence is CarrierPresence.PRESENT_INVALID
                else TxnCode.BLOCK_PRECONDITION)
        return TxnResult(False, code,
                         receipt(code, before.fingerprint, None, None, None),
                         "live carrier is %s: %s"
                         % (before.presence.value, before.error))
    if request.expected_presence is not None:
        if before.presence not in request.expected_presence:
            return TxnResult(False, TxnCode.BLOCK_PRECONDITION,
                             receipt(TxnCode.BLOCK_PRECONDITION,
                                     before.fingerprint, None, None, None),
                             "live carrier presence %s not in expected %s"
                             % (before.presence.value,
                                sorted(p.value for p in request.expected_presence)))
    if request.expected_fingerprint is not None:
        if before.fingerprint != request.expected_fingerprint:
            return TxnResult(False, TxnCode.BLOCK_PRECONDITION,
                             receipt(TxnCode.BLOCK_PRECONDITION,
                                     before.fingerprint, None, None, None),
                             "carrier fingerprint drift before write")

    # --- 3. idempotence ------------------------------------------------------
    desired = dict(request.desired)
    desired.setdefault("schema_version", SCHEMA_VERSION)
    desired_fingerprint = fingerprint_of(desired)
    if (before.presence is CarrierPresence.VALID
            and before.fingerprint == desired_fingerprint):
        return TxnResult(True, TxnCode.ALREADY_APPLIED,
                         receipt(TxnCode.ALREADY_APPLIED, before.fingerprint,
                                 desired_fingerprint, None, read_at),
                         None)

    # --- 4. write ------------------------------------------------------------
    other_before = {kind: state.fingerprint
                    for kind, state in states.items() if kind is not request.kind}
    new_body = upsert_carrier_block(body, request.kind, desired)
    wrote_at = _now()
    rc, out, err = gh_cmd([
        "gh", "api", "repos/%s/issues/%d" % (request.repo, request.issue),
        "-X", "PATCH", "-f", "body=%s" % new_body,
    ])
    if rc != 0:
        return TxnResult(False, TxnCode.BLOCK_TRANSPORT,
                         receipt(TxnCode.BLOCK_TRANSPORT, before.fingerprint,
                                 None, wrote_at, None),
                         "carrier write failed: %s"
                         % (err or out or "gh failed").strip())

    # --- 5. read_back + compare(desired) -------------------------------------
    try:
        after_live = _read_issue(request.repo, request.issue, gh_cmd)
    except TransactionError as exc:
        return TxnResult(False, TxnCode.BLOCK_TRANSPORT,
                         receipt(TxnCode.BLOCK_TRANSPORT, before.fingerprint,
                                 None, wrote_at, None),
                         "read-back failed: %s" % exc)
    readback_at = _now()
    after_body = str(after_live.get("body") or "")
    after_states = classify_all(after_body, binding=binding)
    after = after_states[request.kind]
    if (not after.is_valid) or after.fingerprint != desired_fingerprint:
        return TxnResult(False, TxnCode.BLOCK_READBACK,
                         receipt(TxnCode.BLOCK_READBACK, before.fingerprint,
                                 after.fingerprint, wrote_at, readback_at),
                         "read-back mismatch after write (presence=%s error=%s)"
                         % (after.presence.value, after.error))

    # zero unrelated delta
    for kind, fingerprint in other_before.items():
        if after_states[kind].fingerprint != fingerprint:
            return TxnResult(False, TxnCode.BLOCK_READBACK,
                             receipt(TxnCode.BLOCK_READBACK, before.fingerprint,
                                     after.fingerprint, wrote_at, readback_at),
                             "unrelated carrier %s changed during transaction"
                             % kind.value)

    # --- 6. revalidate bindings ---------------------------------------------
    if binding_probe is not None:
        try:
            live_pr, live_head = binding_probe()
        except Exception as exc:  # noqa: BLE001 - fail closed on any probe error
            return TxnResult(False, TxnCode.BLOCK_BINDING_DRIFT,
                             receipt(TxnCode.BLOCK_BINDING_DRIFT,
                                     before.fingerprint, after.fingerprint,
                                     wrote_at, readback_at),
                             "binding probe failed: %s" % exc)
        if request.binding_head is not None and live_head != request.binding_head:
            return TxnResult(False, TxnCode.BLOCK_BINDING_DRIFT,
                             receipt(TxnCode.BLOCK_BINDING_DRIFT,
                                     before.fingerprint, after.fingerprint,
                                     wrote_at, readback_at),
                             "PR head drifted during transaction: %r -> %r"
                             % (request.binding_head, live_head))
        if request.binding_pr is not None and live_pr != request.binding_pr:
            return TxnResult(False, TxnCode.BLOCK_BINDING_DRIFT,
                             receipt(TxnCode.BLOCK_BINDING_DRIFT,
                                     before.fingerprint, after.fingerprint,
                                     wrote_at, readback_at),
                             "PR binding drifted during transaction: %r -> %r"
                             % (request.binding_pr, live_pr))

    return TxnResult(True, TxnCode.APPLIED,
                     receipt(TxnCode.APPLIED, before.fingerprint,
                             after.fingerprint, wrote_at, readback_at),
                     None)
