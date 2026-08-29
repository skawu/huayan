"""Focused black-box transaction proof for the #2373 frozen boundary (#2399).

Uses a GitHub-shaped adapter (in-memory issue store + write log) to verify the
required failure replays:

* live drift between read/write            => BLOCK;
* read-back mismatch                        => BLOCK;
* unrelated carrier/content delta           => BLOCK;
* stale PR/head after write                 => BLOCK;
* expired/wrong Claim                       => BLOCK;
* Developer -> Owner domain write           => TXN_WRITER_DOMAIN_VIOLATION;
* idempotent exact desired state            => no rewrite + fresh receipt.
"""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import carriers as C  # noqa: E402
from agent_governance.transaction import (  # noqa: E402
    TransactionTransport, TxnRequest, run_transaction,
    TXN_OK, TXN_ALREADY_APPLIED, TXN_CARRIER_INVALID, TXN_CLAIM_INVALID,
    TXN_LIVE_DRIFT, TXN_PRECONDITION_INCOMPLETE, TXN_READBACK_MISMATCH,
    TXN_STALE_BINDING, TXN_TRANSPORT, TXN_WRITER_DOMAIN_VIOLATION,
    OWNER_DOMAIN, DEVELOPER_DOMAIN,
)
sys.path.insert(0, str(ROOT / "tests"))
from _v3_fixtures import FakeGitHub, od_payload, dr_payload, ca_payload  # noqa: E402


def _developer_req(**overrides):
    req = TxnRequest(
        writer_domain=DEVELOPER_DOMAIN, carrier_kind="developer-runtime",
        issue=1, work_goal_id="WG-1", dispatch_epoch="epoch-1",
        desired_payload=dr_payload(),
        expected_fingerprint=None,
        claim={"claim_id": "claim-1", "agent_id": "agent-a",
               "package_id": "PKG-1"},
    )
    for k, v in overrides.items():
        setattr(req, k, v)
    return req


class TransactionBlackBoxTest(unittest.TestCase):
    def setUp(self):
        self.gh = FakeGitHub(issue=1, body="prose body\n")

    def _transport(self):
        return TransactionTransport(
            read_issue=self.gh.read_issue,
            write_issue=self.gh.write_issue,
            verify_live_claim=self.gh.verify_live_claim,
            read_canonical_pr_head=self.gh.read_canonical_pr_head)

    # --- happy path -------------------------------------------------------
    def test_first_write_ok_exact_readback(self):
        receipt = run_transaction(self._transport(), _developer_req())
        self.assertTrue(receipt.ok)
        self.assertEqual(receipt.code, TXN_OK)
        self.assertTrue(receipt.rewritten)
        body = self.gh.read_issue(1)
        cls = C.classify_carrier(body, C.DEVELOPER_RUNTIME_MARKER,
                                 "developer-runtime")
        self.assertEqual(cls.state, "VALID")
        self.assertEqual(cls.fingerprint, receipt.post_fingerprint)

    # --- live drift ---------------------------------------------------------
    def test_live_drift_expected_fingerprint_mismatch_blocks(self):
        # Pre-existing carrier that the caller did not expect -> BLOCK.
        self.gh.write_issue(1, C.carrier_block_text(
            C.DEVELOPER_RUNTIME_MARKER, dr_payload(lifecycle="executing")))
        receipt = run_transaction(self._transport(), _developer_req())
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_LIVE_DRIFT)
        self.assertFalse(receipt.rewritten)

    def test_live_drift_concurrent_mutation_between_read_and_write(self):
        # A concurrent actor edits the body inside the read/write window: the
        # pre-write re-read detects it and the transaction performs ZERO write.
        self.gh.concurrent_edit_after_read = True
        receipt = run_transaction(self._transport(), _developer_req())
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_LIVE_DRIFT)
        self.assertEqual(self.gh.write_count, 0)

    def test_present_invalid_carrier_blocks_zero_mutation(self):
        self.gh.write_issue(1, C.carrier_block_text(
            C.DEVELOPER_RUNTIME_MARKER, {"schema_version": 1}))
        before = self.gh.read_issue(1)
        receipt = run_transaction(self._transport(), _developer_req())
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_CARRIER_INVALID)
        self.assertEqual(self.gh.read_issue(1), before)

    def test_duplicate_carrier_blocks_zero_mutation(self):
        block = C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER, dr_payload())
        self.gh.write_issue(1, "x\n" + block + "\n" + block)
        before = self.gh.read_issue(1)
        req = _developer_req(expected_fingerprint=None)
        receipt = run_transaction(self._transport(), req)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_CARRIER_INVALID)
        self.assertEqual(self.gh.read_issue(1), before)

    # --- unrelated carrier/content delta ------------------------------------
    def test_unrelated_delta_blocks_on_expected_fingerprint(self):
        # An unrelated body edit inside the read/write window invalidates the
        # transaction: the PATCH would silently drop the concurrent edit.
        self.gh.concurrent_edit_after_read = True
        receipt = run_transaction(self._transport(), _developer_req())
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_LIVE_DRIFT)
        self.assertIn("concurrent unrelated edit", self.gh.read_issue(1))

    # --- read-back mismatch --------------------------------------------------
    def test_readback_mismatch_blocks(self):
        self.gh.corrupt_after_write = True
        receipt = run_transaction(self._transport(), _developer_req())
        self.gh.corrupt_after_write = False
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_READBACK_MISMATCH)

    # --- stale PR/head after write -------------------------------------------
    def test_stale_pr_head_after_write_blocks(self):
        self.gh.open_prs = [{"number": 10, "head_sha": "a" * 40, "base": "main"}]
        self.gh.pr_head_after_write = "b" * 40  # moves during the transaction
        req = _developer_req(delivery_binding={
            "active_branch": "chore/agent-assets-1", "active_pr": 10,
            "head_sha": "a" * 40})
        receipt = run_transaction(self._transport(), req)
        self.gh.pr_head_after_write = None
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_STALE_BINDING)

    # --- claim ---------------------------------------------------------------
    def test_expired_or_foreign_claim_blocks(self):
        self.gh.claim_is_current = False
        receipt = run_transaction(self._transport(), _developer_req())
        self.gh.claim_is_current = True
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_CLAIM_INVALID)

    def test_developer_write_requires_full_claim_fact(self):
        req = _developer_req(claim={"claim_id": "c"})
        receipt = run_transaction(self._transport(), req)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_PRECONDITION_INCOMPLETE)

    # --- domain violation ------------------------------------------------------
    def test_developer_cannot_write_owner_carrier(self):
        req = TxnRequest(
            writer_domain=DEVELOPER_DOMAIN, carrier_kind="owner-dispatch",
            issue=1, work_goal_id="WG-1", dispatch_epoch="epoch-1",
            desired_payload=od_payload(), expected_fingerprint=None,
            claim={"claim_id": "c", "agent_id": "a", "package_id": "P"})
        receipt = run_transaction(self._transport(), req)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_WRITER_DOMAIN_VIOLATION)

    def test_owner_cannot_write_developer_carrier(self):
        req = TxnRequest(
            writer_domain=OWNER_DOMAIN, carrier_kind="developer-runtime",
            issue=1, work_goal_id="WG-1", dispatch_epoch="epoch-1",
            desired_payload=dr_payload(), expected_fingerprint=None)
        receipt = run_transaction(self._transport(), req)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_WRITER_DOMAIN_VIOLATION)

    # --- idempotency -----------------------------------------------------------
    def test_idempotent_exact_desired_no_rewrite_fresh_receipt(self):
        # First write establishes the exact desired state.
        first = run_transaction(self._transport(), _developer_req())
        self.assertTrue(first.ok)
        self.assertTrue(first.rewritten)
        self.gh.write_count = 0
        # Retry with the CURRENT fingerprint and the identical desired payload
        # => no rewrite, but the receipt is FRESH and the binding probe ran.
        second = run_transaction(self._transport(), _developer_req(
            expected_fingerprint=first.post_fingerprint))
        self.assertTrue(second.ok)
        self.assertEqual(second.code, TXN_ALREADY_APPLIED)
        self.assertFalse(second.rewritten)
        self.assertEqual(self.gh.write_count, 0)
        self.assertNotEqual(second.transaction_id, first.transaction_id)
        self.assertTrue(second.binding_probe.get("claim", {}).get("verified"))

    def test_idempotent_with_stale_claim_still_blocks(self):
        first = run_transaction(self._transport(), _developer_req())
        self.assertTrue(first.ok)
        self.gh.claim_is_current = False
        second = run_transaction(self._transport(), _developer_req(
            expected_fingerprint=first.post_fingerprint))
        self.gh.claim_is_current = True
        self.assertFalse(second.ok)
        self.assertEqual(second.code, TXN_CLAIM_INVALID)

    # --- transport failure -------------------------------------------------------
    def test_transport_failure_blocks(self):
        def _boom(issue):
            raise RuntimeError("gh down")
        tr = TransactionTransport(
            read_issue=_boom, write_issue=self.gh.write_issue,
            verify_live_claim=self.gh.verify_live_claim,
            read_canonical_pr_head=self.gh.read_canonical_pr_head)
        receipt = run_transaction(tr, _developer_req())
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_TRANSPORT)

    def test_mandatory_fact_missing_blocks(self):
        receipt = run_transaction(self._transport(), _developer_req(
            dispatch_epoch=""))
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_PRECONDITION_INCOMPLETE)
        self.assertEqual(self.gh.write_count, 0)

    # --- correction authority publication binding -------------------------------
    def test_active_authority_without_pr_binding_blocked(self):
        req = TxnRequest(
            writer_domain=OWNER_DOMAIN, carrier_kind="correction-authority",
            issue=1, work_goal_id="WG-1", dispatch_epoch="epoch-1",
            desired_payload=ca_payload(), expected_fingerprint=None,
            round_info=(2, 2))
        receipt = run_transaction(self._transport(), req)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, TXN_PRECONDITION_INCOMPLETE)


if __name__ == "__main__":
    unittest.main()
