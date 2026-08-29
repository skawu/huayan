#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""V3 Control Plane v2 -- Owner Control update store (#2443 §6, #2446 §5).

The Owner Control is the ONLY mutable task-body canonical record and has a
single Owner writer domain.  Update protocol (frozen, no generic cross-domain
transaction framework):

    read live -> validate exactly-one v2 Control -> verify expected
    dispatch_id/revision/state -> build desired -> pre-write reread ->
    PATCH once -> exact read-back -> verify desired

``revision`` is the optimistic-lock token: the Owner bumps it on every
state/dispatch change, and an update MUST supply the expected revision.  A
mismatch (concurrent Owner edit or stale read) yields zero write.

This module is a pure, transport-injectable control-plane store.  The real
GitHub transport is wired in ``prepare_ready_v3`` / self-discovery production
entrypoints; the transaction itself performs no I/O and holds no state.
"""
from __future__ import annotations

import uuid
from dataclasses import dataclass, field
from typing import Any, Callable, Dict, Optional, Tuple

from agent_governance import work_control_v2 as WC

# Decision codes.
OK = "OK"
ALREADY_APPLIED = "ALREADY_APPLIED"
PRECONDITION_INCOMPLETE = "PRECONDITION_INCOMPLETE"
CONTROL_INVALID = "CONTROL_INVALID"
REVISION_MISMATCH = "REVISION_MISMATCH"
STATE_MISMATCH = "STATE_MISMATCH"
DISPATCH_MISMATCH = "DISPATCH_MISMATCH"
LIVE_DRIFT = "LIVE_DRIFT"
TRANSPORT = "TRANSPORT"
READBACK_MISMATCH = "READBACK_MISMATCH"
NO_CONTROL = "NO_CONTROL"


@dataclass
class OwnerTransport:
    """GitHub-shaped transport (read_issue / write_issue), injectable."""
    read_issue: Callable[[int], str]
    write_issue: Callable[[int, str], Any]


@dataclass
class OwnerUpdateRequest:
    issue: int
    expected_revision: int   # #2446 Round-2 blocker 8: MANDATORY optimistic-lock
    expected_state: Optional[str] = None
    expected_dispatch_id: Optional[str] = None
    desired_payload: Optional[Dict[str, Any]] = None      # full new Control
    desired_delta: Optional[Callable[[Dict[str, Any]], Dict[str, Any]]] = None


@dataclass
class OwnerUpdateReceipt:
    ok: bool
    code: str
    reason: str
    update_id: str
    pre_fingerprint: Optional[str] = None
    post_fingerprint: Optional[str] = None
    pre_revision: Optional[int] = None
    post_revision: Optional[int] = None
    post_state: Optional[str] = None
    post_dispatch_id: Optional[str] = None
    rewritten: bool = False
    detail: Dict[str, Any] = field(default_factory=dict)


def _fail(req: OwnerUpdateRequest, receipt: OwnerUpdateReceipt, code: str,
          reason: str) -> OwnerUpdateReceipt:
    return OwnerUpdateReceipt(ok=False, code=code, reason=reason,
                              update_id=receipt.update_id,
                              pre_fingerprint=receipt.pre_fingerprint,
                              pre_revision=receipt.pre_revision)


def _idempotent(receipt: OwnerUpdateReceipt, live_revision, desired,
                req: OwnerUpdateRequest) -> OwnerUpdateReceipt:
    """ALREADY_APPLIED receipt: exact-desired live state, no rewrite."""
    return OwnerUpdateReceipt(
        ok=True, code=ALREADY_APPLIED, reason="desired Control already live",
        update_id=receipt.update_id, pre_fingerprint=receipt.pre_fingerprint,
        post_fingerprint=receipt.pre_fingerprint,
        pre_revision=live_revision, post_revision=live_revision,
        post_state=desired.get("state"),
        post_dispatch_id=desired.get("dispatch_id"), rewritten=False,
        detail={"live": True})


def apply_owner_control_update(transport: OwnerTransport,
                               req: OwnerUpdateRequest) -> OwnerUpdateReceipt:
    """Run ONE Owner Control update (frozen protocol).  Fail-closed."""
    update_id = uuid.uuid4().hex
    pre = OwnerUpdateReceipt(ok=False, code="", reason="", update_id=update_id)

    # 0. request completeness.  #2446 Round-2 blocker 8: a mutating Owner CAS
    # REQUIRES the expected revision optimistic-lock token.  None is rejected
    # even if a caller smuggles it (defense in depth beyond the dataclass).
    if req.expected_revision is None:
        return _fail(req, pre, PRECONDITION_INCOMPLETE,
                     "expected_revision is MANDATORY for a mutating Owner CAS")
    if req.desired_payload is None and req.desired_delta is None:
        return _fail(req, pre, PRECONDITION_INCOMPLETE,
                     "no desired payload or delta supplied")

    # 1. read live.
    try:
        body = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(req, pre, TRANSPORT, "live issue read failed: %s" % exc)
    if body is None:
        return _fail(req, pre, TRANSPORT, "live issue read returned None")

    # 2. validate exactly-one v2 Control.
    ctrl = WC.classify_control(body)
    if ctrl.state == "ABSENT":
        return _fail(req, pre, NO_CONTROL, "no v2 Owner Control present")
    if ctrl.hard_block:
        return _fail(req, pre, CONTROL_INVALID,
                     "Owner Control %s: %s" % (ctrl.state, ctrl.error))
    live = ctrl.payload
    live_revision = live.get("revision")
    live_state = live.get("state")
    live_dispatch = live.get("dispatch_id")
    pre.pre_fingerprint = ctrl.fingerprint
    pre.pre_revision = live_revision

    # 3. verify expected revision / state / dispatch.
    if req.expected_revision is not None and live_revision != req.expected_revision:
        return _fail(req, pre, REVISION_MISMATCH,
                     "expected revision %r != live %r"
                     % (req.expected_revision, live_revision))
    if req.expected_state is not None and live_state != req.expected_state:
        return _fail(req, pre, STATE_MISMATCH,
                     "expected state %r != live %r"
                     % (req.expected_state, live_state))
    if req.expected_dispatch_id is not None \
            and live_dispatch != req.expected_dispatch_id:
        return _fail(req, pre, DISPATCH_MISMATCH,
                     "expected dispatch_id %r != live %r"
                     % (req.expected_dispatch_id, live_dispatch))

    # 4. build desired payload (full replacement or delta).
    if req.desired_payload is not None:
        desired = dict(req.desired_payload)
    else:
        desired = dict(live)
        desired = req.desired_delta(desired)
    ok, err = WC._validate(desired)
    if not ok:
        return _fail(req, pre, CONTROL_INVALID,
                     "desired Control invalid: %s" % err)
    if desired.get("issue") != req.issue:
        return _fail(req, pre, CONTROL_INVALID,
                     "desired Control issue != request issue")
    desired_revision = desired.get("revision")
    if not isinstance(desired_revision, int):
        return _fail(req, pre, PRECONDITION_INCOMPLETE,
                     "desired revision must be an integer")
    # Idempotent exact-desired: when the desired payload is ALREADY live
    # (including revision), skip the +1 requirement and fall through to the
    # idempotent no-rewrite path below.
    if desired == live:
        return _idempotent(pre, live_revision, desired, req)
    if desired_revision != (live_revision + 1):
        return _fail(req, pre, PRECONDITION_INCOMPLETE,
                     "desired revision must be live+1 (expected %d, got %r)"
                     % (live_revision + 1, desired_revision))

    # 5. pre-write reread (concurrent body drift guard).
    try:
        reread = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(req, pre, TRANSPORT, "pre-write reread failed: %s" % exc)
    if reread != body:
        return _fail(req, pre, LIVE_DRIFT,
                     "live body changed between read and write (concurrent "
                     "Owner edit); zero write")
    body = reread

    # 6. build desired body; idempotent if already exact.
    desired_body = WC.upsert_for_update(body, desired)
    if desired_body == body:
        return OwnerUpdateReceipt(
            ok=True, code=ALREADY_APPLIED, reason="desired state already live",
            update_id=update_id, pre_fingerprint=pre.pre_fingerprint,
            post_fingerprint=pre.pre_fingerprint,
            pre_revision=live_revision, post_revision=live_revision,
            post_state=desired.get("state"),
            post_dispatch_id=desired.get("dispatch_id"), rewritten=False,
            detail={"live": True})

    # 7. PATCH once.
    try:
        transport.write_issue(req.issue, desired_body)
    except Exception as exc:  # noqa: BLE001
        return _fail(req, pre, TRANSPORT, "Control PATCH failed: %s" % exc)

    # 8. exact read-back -> verify desired.
    try:
        readback = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(req, pre, TRANSPORT, "post-write read-back failed: %s"
                     % exc)
    if readback != desired_body:
        return _fail(req, pre, READBACK_MISMATCH,
                     "exact GitHub read-back != desired body")
    post = WC.classify_control(readback)
    if not post.is_valid or post.payload != desired:
        return _fail(req, pre, READBACK_MISMATCH,
                     "read-back Control != desired payload")
    return OwnerUpdateReceipt(
        ok=True, code=OK, reason="Owner Control updated and exact read-back "
        "verified", update_id=update_id, pre_fingerprint=pre.pre_fingerprint,
        post_fingerprint=post.fingerprint, pre_revision=live_revision,
        post_revision=post.payload.get("revision"),
        post_state=post.payload.get("state"),
        post_dispatch_id=post.payload.get("dispatch_id"), rewritten=True,
        detail={"read_back_exact": True})
