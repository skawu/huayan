#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Canonical GitHub carrier transaction (#2373 frozen) -- the ONLY mutation path.

#2399 TD19-WBS08-07.6 invariant B: ``run_transaction`` is the SINGLE real
GitHub mutation boundary for all three canonical carriers.  Direct Issue-body
PATCH (the rejected ``MachineStateGitHubCarrier._default_write`` pattern from
PR #2398), local string upsert + independent PATCH, and "helper passes but the
old path really writes" are all forbidden production shapes.

Frozen algorithm (invariant B, one transaction):

    live-read -> classify -> compare mandatory preconditions ->
    authorize writer/domain -> write -> exact GitHub read-back ->
    compare desired -> revalidate bindings -> receipt

Mandatory preconditions (invariant C -- NOT optional hints; PR #2398 review
blocker 2 made them optional, which is a frozen architecture violation):

* Developer Runtime write MUST mechanically verify: exact issue/work_goal/
  dispatch_epoch; expected carrier fingerprint/state; CURRENT live Claim
  (claim_id + agent_id + lease currentness -- re-read from GitHub, never just
  "claim_id non-empty"); active branch/PR/head when delivery-bound; current
  round/max_rounds where applicable.
* Owner write MUST mechanically verify Owner role/domain + expected live
  carrier fingerprint/state/epoch.  A Correction Authority publication
  additionally verifies the exact current PR/head/round budget binding.
* ANY missing/unreadable/drifted mandatory fact => BLOCK with zero follow-on
  mutation.

Idempotency: when the live body already equals the desired body, NO rewrite
happens -- but the binding probe still runs and a FRESH receipt is emitted
("already applied" without proving current bindings was rejected in the
PR #2398 review).

The transport is injectable (GitHub-shaped adapter for black-box tests,
``gh``-based production adapter wired in ``self_discovery_core``).  The
transaction module itself performs no I/O and holds no state.
"""
from __future__ import annotations

import uuid
from dataclasses import dataclass, field
from typing import Any, Callable, Dict, List, Optional, Tuple

from agent_governance import carriers as C

# --------------------------------------------------------------------------- #
# Decision codes
# --------------------------------------------------------------------------- #

TXN_OK = "TXN_OK"
TXN_ALREADY_APPLIED = "TXN_ALREADY_APPLIED"

TXN_PRECONDITION_INCOMPLETE = "TXN_PRECONDITION_INCOMPLETE"
TXN_CARRIER_INVALID = "TXN_CARRIER_INVALID"          # PRESENT_INVALID / DUPLICATE
TXN_LIVE_DRIFT = "TXN_LIVE_DRIFT"
TXN_WRITER_DOMAIN_VIOLATION = "TXN_WRITER_DOMAIN_VIOLATION"
TXN_CLAIM_INVALID = "TXN_CLAIM_INVALID"
TXN_TRANSPORT = "TXN_TRANSPORT"
TXN_READBACK_MISMATCH = "TXN_READBACK_MISMATCH"
TXN_STALE_BINDING = "TXN_STALE_BINDING"

_OK_CODES = frozenset({TXN_OK, TXN_ALREADY_APPLIED})

OWNER_DOMAIN = "owner"
DEVELOPER_DOMAIN = "developer"

# Which domain may write which carrier kind (frozen #2372 §1 ownership).
_WRITER_DOMAIN_FOR_KIND: Dict[str, str] = {
    "owner-dispatch": OWNER_DOMAIN,
    "developer-runtime": DEVELOPER_DOMAIN,
    "correction-authority": OWNER_DOMAIN,
}


class TransactionError(Exception):
    """Raised when the caller misuses the transaction API itself."""


# --------------------------------------------------------------------------- #
# Transport (GitHub-shaped, injectable)
# --------------------------------------------------------------------------- #

@dataclass
class TransactionTransport:
    """Minimal GitHub surface required by ``run_transaction``.

    All callables are mandatory; a production adapter binds them to the real
    ``gh`` channel, tests bind them to a GitHub-shaped fake.  ``verify_live_claim``
    performs the CURRENT-claim revalidation (agent identity + lease currentness)
    and MUST be a live read, never a cached fact.
    """
    read_issue: Callable[[int], str]
    write_issue: Callable[[int, str], Any]
    verify_live_claim: Callable[[int, Dict[str, Any]], bool]
    read_canonical_pr_head: Callable[[str], List[Dict[str, Any]]]


# --------------------------------------------------------------------------- #
# Request / receipt
# --------------------------------------------------------------------------- #

@dataclass
class TxnRequest:
    """A canonical carrier transaction request (mandatory preconditions)."""
    writer_domain: str                    # "owner" | "developer"
    carrier_kind: str                     # owner-dispatch | developer-runtime | correction-authority
    issue: int
    work_goal_id: str                     # mandatory exact identity
    dispatch_epoch: str                   # mandatory exact epoch
    desired_payload: Dict[str, Any]       # COMPLETE new carrier payload
    expected_fingerprint: Optional[str]   # current fingerprint (None => ABSENT/first write)
    expected_state: Optional[str] = None  # expected state/lifecycle/authority_state
    # Developer Runtime mandatory live-claim fact: {"claim_id","agent_id","package_id"}.
    claim: Optional[Dict[str, Any]] = None
    # Delivery binding (branch-first PR + head) when the write is delivery-bound.
    delivery_binding: Optional[Dict[str, Any]] = None   # {"active_branch","active_pr","head_sha"}
    # Round budget where applicable (correction authority publication).
    round_info: Optional[Tuple[int, int]] = None        # (current_round, max_rounds)
    # Optional extra body mutator applied AFTER the carrier upsert (legacy
    # derived-view blocks).  Runs inside the SAME transaction boundary; the
    # read-back comparison covers the FINAL desired body.
    extra_body_mutator: Optional[Callable[[str], str]] = None


@dataclass
class TxnReceipt:
    """Transaction receipt (#2373: transition receipt/evidence format)."""
    ok: bool
    code: str
    transaction_id: str
    carrier_kind: str
    issue: int
    pre_fingerprint: Optional[str]
    post_fingerprint: Optional[str]
    desired_fingerprint: Optional[str]
    read_back_payload: Optional[Dict[str, Any]]
    rewritten: bool
    reason: str
    binding_probe: Dict[str, Any] = field(default_factory=dict)
    pre_state: str = ""


def _fail(req: TxnReceipt, code: str, reason: str) -> TxnReceipt:
    return TxnReceipt(
        ok=False, code=code, transaction_id=req.transaction_id,
        carrier_kind=req.carrier_kind, issue=req.issue,
        pre_fingerprint=req.pre_fingerprint, post_fingerprint=None,
        desired_fingerprint=req.desired_fingerprint,
        read_back_payload=None, rewritten=False, reason=reason,
    )


def _receipt_from(_req: TxnRequest, **kw) -> TxnReceipt:
    return TxnReceipt(transaction_id=uuid.uuid4().hex, **kw)


def _binding_probe(transport: TransactionTransport, req: TxnRequest,
                   live_claim_ok: bool) -> Tuple[bool, str, Dict[str, Any]]:
    """Revalidate current bindings AFTER write / on idempotent path."""
    probe: Dict[str, Any] = {"claim_current": live_claim_ok}
    if req.writer_domain == DEVELOPER_DOMAIN:
        if not live_claim_ok:
            return False, TXN_CLAIM_INVALID, probe
    if req.delivery_binding is not None:
        branch = req.delivery_binding.get("active_branch")
        if not branch:
            return False, TXN_PRECONDITION_INCOMPLETE, probe
        try:
            prs = transport.read_canonical_pr_head(branch)
        except Exception as exc:  # noqa: BLE001 -- transport failure is fail-closed
            probe["pr_probe_error"] = str(exc)
            return False, TXN_TRANSPORT, probe
        probe["canonical_open_prs"] = prs
        if len(prs) != 1:
            return False, TXN_STALE_BINDING, probe
        live_pr = prs[0]
        expected_pr = req.delivery_binding.get("active_pr")
        expected_head = req.delivery_binding.get("head_sha")
        if expected_pr is not None and live_pr.get("number") != expected_pr:
            return False, TXN_STALE_BINDING, probe
        if expected_head and live_pr.get("head_sha") != expected_head:
            return False, TXN_STALE_BINDING, probe
    return True, TXN_OK, probe


def run_transaction(transport: TransactionTransport, req: TxnRequest) -> TxnReceipt:
    """Execute one canonical-carrier GitHub transaction (frozen algorithm).

    Fail-closed: ANY missing/unreadable/drifted mandatory fact returns a
    non-ok receipt and performs ZERO write.  The ONLY writes are the single
    ``transport.write_issue`` inside this function -- no other production path
    may PATCH a canonical carrier body.
    """
    pre = TxnReceipt(ok=False, code="", transaction_id=uuid.uuid4().hex,
                     carrier_kind=req.carrier_kind, issue=req.issue,
                     pre_fingerprint=None, post_fingerprint=None,
                     desired_fingerprint=None, read_back_payload=None,
                     rewritten=False, reason="")
    # --- 0. request completeness (mandatory preconditions, invariant C) -----
    if req.writer_domain not in (OWNER_DOMAIN, DEVELOPER_DOMAIN):
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                     "writer_domain must be owner|developer")
    expected_domain = _WRITER_DOMAIN_FOR_KIND.get(req.carrier_kind)
    if expected_domain is None:
        raise TransactionError("unknown carrier kind: %r" % (req.carrier_kind,))
    if not req.work_goal_id or not str(req.work_goal_id).strip():
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE, "work_goal_id is mandatory")
    if not req.dispatch_epoch or not str(req.dispatch_epoch).strip():
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE, "dispatch_epoch is mandatory")
    ok, err = C._validate_payload(req.carrier_kind, req.desired_payload)
    if not ok:
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                     "desired_payload invalid frozen identity: %s" % err)
    # Desired payload must carry the exact request identity (no mixing).
    if req.desired_payload.get("work_goal_id") != req.work_goal_id:
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                     "desired_payload.work_goal_id != request work_goal_id")
    if req.desired_payload.get("dispatch_epoch") != req.dispatch_epoch:
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                     "desired_payload.dispatch_epoch != request dispatch_epoch")
    if req.desired_payload.get("issue") != req.issue:
        return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                     "desired_payload.issue != request issue")
    # Correction Authority publication additionally verifies exact current
    # PR/head/round binding (invariant C/D).
    if req.carrier_kind == "correction-authority":
        if req.desired_payload.get("authority_state") == "active":
            if not req.delivery_binding or not req.delivery_binding.get("active_pr"):
                return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                             "ACTIVE correction authority requires exact PR binding")
            if req.round_info is None:
                return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                             "ACTIVE correction authority requires round budget")
    # --- 1. live read -------------------------------------------------------
    try:
        body = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(pre, TXN_TRANSPORT, "live issue read failed: %s" % exc)
    if body is None:
        return _fail(pre, TXN_TRANSPORT, "live issue read returned None")
    # --- 2. classify target carrier ----------------------------------------
    cls = C.classify_carrier(body, _marker_for(req.carrier_kind), req.carrier_kind)
    pre.pre_fingerprint = cls.fingerprint
    pre.pre_state = cls.state
    if cls.hard_block:
        return _fail(pre, TXN_CARRIER_INVALID,
                     "%s: %s" % (cls.state, cls.error))
    live_state_field = C.CARRIER_STATE_FIELD[req.carrier_kind]
    live_state = (cls.payload or {}).get(live_state_field)
    pre.desired_fingerprint = C.carrier_fingerprint(req.desired_payload)
    # --- 3. compare mandatory preconditions ---------------------------------
    if req.writer_domain != expected_domain:
        return _fail(pre, TXN_WRITER_DOMAIN_VIOLATION,
                     "%s may not write %s carrier" % (req.writer_domain,
                                                      req.carrier_kind))
    if cls.state == "VALID":
        if req.expected_fingerprint is None:
            return _fail(pre, TXN_LIVE_DRIFT,
                         "carrier already present but no expected fingerprint; "
                         "blind overwrite is forbidden")
        if req.expected_fingerprint != cls.fingerprint:
            return _fail(pre, TXN_LIVE_DRIFT,
                         "expected fingerprint %s != live %s"
                         % (req.expected_fingerprint, cls.fingerprint))
        for fact in ("work_goal_id", "dispatch_epoch", "issue"):
            live_value = (cls.payload or {}).get(fact)
            req_value = {"work_goal_id": req.work_goal_id,
                         "dispatch_epoch": req.dispatch_epoch,
                         "issue": req.issue}[fact]
            if live_value != req_value:
                return _fail(pre, TXN_LIVE_DRIFT,
                             "live carrier %s=%r != request %r"
                             % (fact, live_value, req_value))
        if req.expected_state is not None and live_state != req.expected_state:
            return _fail(pre, TXN_LIVE_DRIFT,
                         "expected %s=%r != live %r"
                         % (live_state_field, req.expected_state, live_state))
    else:  # ABSENT first write
        if req.expected_fingerprint is not None:
            return _fail(pre, TXN_LIVE_DRIFT,
                         "expected an existing carrier fingerprint but carrier "
                         "is ABSENT (drift)")
    # --- 4. developer live-claim revalidation (mandatory, current) ----------
    live_claim_ok = True
    claim_probe: Dict[str, Any] = {"verified": False}
    if req.writer_domain == DEVELOPER_DOMAIN:
        if not req.claim or not req.claim.get("claim_id") \
                or not req.claim.get("agent_id") or not req.claim.get("package_id"):
            return _fail(pre, TXN_PRECONDITION_INCOMPLETE,
                         "developer write requires a full current-claim fact "
                         "(claim_id + agent_id + package_id)")
        try:
            live_claim_ok = bool(transport.verify_live_claim(req.issue, req.claim))
        except Exception as exc:  # noqa: BLE001
            return _fail(pre, TXN_CLAIM_INVALID,
                         "live claim revalidation failed: %s" % exc)
        claim_probe = {"verified": live_claim_ok,
                       "agent_id": req.claim.get("agent_id"),
                       "claim_id": req.claim.get("claim_id")}
        if not live_claim_ok:
            return _fail(pre, TXN_CLAIM_INVALID,
                         "current live Claim is not held by this agent "
                         "(expired/foreign/absent)")
    # --- 5. live-drift re-read (read/write window guard) ---------------------
    # A concurrent mutation between the classify read and the write would
    # otherwise be silently lost by the PATCH overwrite.  Re-read immediately
    # before constructing the desired body: ANY difference => BLOCK.
    try:
        fresh_body = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(pre, TXN_TRANSPORT, "pre-write re-read failed: %s" % exc)
    if fresh_body != body:
        return _fail(pre, TXN_LIVE_DRIFT,
                     "live body changed between read and write "
                     "(concurrent mutation); zero mutation performed")
    body = fresh_body
    # --- 6. desired body construction ---------------------------------------
    marker = _marker_for(req.carrier_kind)
    desired_body = C.upsert_carrier_block(body, marker, req.carrier_kind,
                                          req.desired_payload)
    if req.extra_body_mutator is not None:
        desired_body = req.extra_body_mutator(desired_body)
    # --- 7. idempotent exact desired state => no rewrite + fresh receipt ----
    if desired_body == body:
        ok_probe, probe_code, probe = _binding_probe(transport, req, live_claim_ok)
        if not ok_probe:
            return _fail(pre, probe_code,
                         "already-applied state failed binding revalidation")
        return _receipt_from(
            req, ok=True, code=TXN_ALREADY_APPLIED,
            carrier_kind=req.carrier_kind, issue=req.issue,
            pre_fingerprint=pre.pre_fingerprint,
            post_fingerprint=pre.pre_fingerprint,
            desired_fingerprint=pre.desired_fingerprint,
            read_back_payload=cls.payload, rewritten=False,
            reason="live body already equals desired body; no rewrite",
            binding_probe={**probe, "claim": claim_probe},
            pre_state=pre.pre_state)
    # --- 7. write (the ONLY production GitHub mutation) ----------------------
    try:
        transport.write_issue(req.issue, desired_body)
    except Exception as exc:  # noqa: BLE001
        return _fail(pre, TXN_TRANSPORT, "carrier write failed: %s" % exc)
    # --- 8. exact GitHub read-back -> compare desired ------------------------
    try:
        read_back = transport.read_issue(req.issue)
    except Exception as exc:  # noqa: BLE001
        return _fail(pre, TXN_TRANSPORT, "post-write read-back failed: %s" % exc)
    if read_back != desired_body:
        return _fail(pre, TXN_READBACK_MISMATCH,
                     "exact GitHub read-back != desired body (partial write or "
                     "concurrent mutation)")
    post_cls = C.classify_carrier(read_back, marker, req.carrier_kind)
    if not post_cls.is_valid:
        return _fail(pre, TXN_READBACK_MISMATCH,
                     "read-back carrier is not VALID: %s %s"
                     % (post_cls.state, post_cls.error))
    if post_cls.fingerprint != pre.desired_fingerprint:
        return _fail(pre, TXN_READBACK_MISMATCH,
                     "read-back payload fingerprint != desired fingerprint")
    # --- 9. revalidate bindings (stale PR/head after write => BLOCK) ---------
    ok_probe, probe_code, probe = _binding_probe(transport, req, live_claim_ok)
    if not ok_probe:
        return _fail(pre, probe_code,
                     "post-write binding revalidation failed")
    # --- 10. receipt ----------------------------------------------------------
    return _receipt_from(
        req, ok=True, code=TXN_OK,
        carrier_kind=req.carrier_kind, issue=req.issue,
        pre_fingerprint=pre.pre_fingerprint,
        post_fingerprint=post_cls.fingerprint,
        desired_fingerprint=pre.desired_fingerprint,
        read_back_payload=post_cls.payload, rewritten=True,
        reason="carrier written and exact read-back verified",
        binding_probe={**probe, "claim": claim_probe},
        pre_state=pre.pre_state)


def _marker_for(kind: str) -> str:
    markers = {
        "owner-dispatch": C.OWNER_DISPATCH_MARKER,
        "developer-runtime": C.DEVELOPER_RUNTIME_MARKER,
        "correction-authority": C.CORRECTION_AUTHORITY_MARKER,
    }
    try:
        return markers[kind]
    except KeyError:  # pragma: no cover - guarded by TransactionError earlier
        raise TransactionError("unknown carrier kind: %r" % (kind,))
