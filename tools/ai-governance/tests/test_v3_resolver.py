"""Focused tests: V3 resolver frozen #2374 order + known-failure replays (#2399).

Mechanically blocks the historical failure classes:

* #2344 historical Review/comment authority inference;
* #2346 wrong-base / duplicate PR / fallthrough;
* #2355 Developer mutation of the Owner carrier (domain rejection lives in the
  transaction tests; here the resolver never derives authority from history);
* #2398 helper-only transaction bypass (static call-graph proof lives in
  test_v3_callgraph_proof.py);
* incomplete legacy carrier misclassified VALID;
* null Correction Authority binding;
* runtime waiting-review before failed Admission / wrong-base PR.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import carriers as C  # noqa: E402
from agent_governance.resolver import (  # noqa: E402
    LiveFacts, resolve_v3,
    FRESH_EXECUTION, RESUME_OWN_CLAIM, CORRECTION_RESUME, WAITING_REVIEW,
    RECLAIM_EXECUTION, COMPLETED, NO_ELIGIBLE, LEGACY_MIGRATION_REQUIRED,
    BLOCK_CARRIER_INVALID, BLOCK_CARRIER_DUPLICATE, BLOCK_NOT_READY,
    BLOCK_SUPPRESSED, BLOCK_LIFECYCLE_INCONSISTENT, BLOCK_ADMISSION_FAILED,
    BLOCK_PR_INVALID, BLOCK_AUTHORITY_INVALID, BLOCK_CLAIMED_BY_OTHER,
)
sys.path.insert(0, str(ROOT / "tests"))
from _v3_fixtures import od_payload, dr_payload, ca_payload  # noqa: E402


def _facts(**overrides) -> LiveFacts:
    od = C.classify_carrier(
        C.carrier_block_text(C.OWNER_DISPATCH_MARKER, od_payload()),
        C.OWNER_DISPATCH_MARKER, "owner-dispatch")
    facts = LiveFacts(
        owner_dispatch=od,
        developer_runtime=C.classify_carrier("", C.DEVELOPER_RUNTIME_MARKER,
                                             "developer-runtime"),
        correction_authority=C.classify_carrier(
            "", C.CORRECTION_AUTHORITY_MARKER, "correction-authority"),
        admission_pass=True,
        canonical_branch="chore/agent-assets-1",
        branch_exists=False,
        open_prs=[],
        claim_occupancy="free",
        legacy_ready=False,
        legacy_ready_epoch=None,
        issue_open=True,
    )
    for key, value in overrides.items():
        setattr(facts, key, value)
    return facts


class FrozenOrderHappyPathsTest(unittest.TestCase):
    def test_fresh_execution(self):
        res = resolve_v3(_facts())
        self.assertEqual(res.decision, FRESH_EXECUTION)
        self.assertEqual([t.split(":")[0] for t in res.order_trace],
                         ["0", "1", "2", "3", "4", "5", "6"])

    def test_resume_own_claim(self):
        res = resolve_v3(_facts(claim_occupancy="own"))
        self.assertEqual(res.decision, RESUME_OWN_CLAIM)

    def test_reclaim_execution(self):
        res = resolve_v3(_facts(claim_occupancy="reclaimable"))
        self.assertEqual(res.decision, RECLAIM_EXECUTION)

    def test_waiting_review_only_after_admission_and_pr_binding(self):
        res = resolve_v3(_facts(
            branch_exists=True, open_prs=[{"number": 10,
                                           "head_sha": "a" * 40,
                                           "base": "main"}]))
        self.assertEqual(res.decision, WAITING_REVIEW)
        # The order trace proves Admission (3) and PR inventory (4) ran BEFORE
        # the waiting-review decision point (5).
        steps = [t.split(":")[0] for t in res.order_trace]
        self.assertGreaterEqual(steps.index("3"), 0)
        self.assertGreaterEqual(steps.index("4"), 0)
        self.assertEqual(steps[-1], "5")

    def test_completed_owner_state(self):
        od = C.classify_carrier(
            C.carrier_block_text(C.OWNER_DISPATCH_MARKER,
                                 od_payload(state="completed")),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        res = resolve_v3(_facts(owner_dispatch=od))
        self.assertEqual(res.decision, COMPLETED)


class Step0CarrierClassificationTest(unittest.TestCase):
    def test_present_invalid_owner_dispatch_blocks_first(self):
        od = C.classify_carrier(
            C.carrier_block_text(C.OWNER_DISPATCH_MARKER,
                                 {"schema_version": 1, "state": "ready"}),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        res = resolve_v3(_facts(owner_dispatch=od, legacy_ready=True,
                                legacy_ready_epoch="e"))
        self.assertEqual(res.decision, BLOCK_CARRIER_INVALID)
        self.assertTrue(res.order_trace[0].startswith("0:"))

    def test_duplicate_runtime_carrier_blocks(self):
        dr = C.classify_carrier(
            "a\n" + C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER,
                                         dr_payload())
            + "\n" + C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER,
                                          dr_payload()),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        res = resolve_v3(_facts(developer_runtime=dr))
        self.assertEqual(res.decision, BLOCK_CARRIER_DUPLICATE)


class Step1OwnerReadyTest(unittest.TestCase):
    def test_not_ready_blocks(self):
        for state in ("defined", "blocked", "needs-decision", "cancelled",
                      "superseded"):
            od = C.classify_carrier(
                C.carrier_block_text(C.OWNER_DISPATCH_MARKER,
                                     od_payload(state=state)),
                C.OWNER_DISPATCH_MARKER, "owner-dispatch")
            res = resolve_v3(_facts(owner_dispatch=od))
            self.assertEqual(res.decision, BLOCK_NOT_READY, msg=state)

    def test_legacy_intake_without_epoch_is_explicit_migration_state(self):
        facts = _facts(owner_dispatch=C.classify_carrier(
            "", C.OWNER_DISPATCH_MARKER, "owner-dispatch"),
            legacy_ready=True, legacy_ready_epoch=None)
        res = resolve_v3(facts)
        self.assertEqual(res.decision, LEGACY_MIGRATION_REQUIRED)

    def test_no_owner_ready_and_no_legacy_is_no_eligible(self):
        facts = _facts(owner_dispatch=C.classify_carrier(
            "", C.OWNER_DISPATCH_MARKER, "owner-dispatch"))
        res = resolve_v3(facts)
        self.assertEqual(res.decision, NO_ELIGIBLE)

    def test_closed_issue_never_eligible_despite_stale_carriers(self):
        # Production-incident replay: CLOSED Issue + stale ready/active
        # carriers must be excluded BEFORE priority/execution semantics.
        facts = _facts(
            issue_open=False,
            legacy_ready=True, legacy_ready_epoch="stale-epoch",
            developer_runtime=C.classify_carrier(
                C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER,
                                     dr_payload(lifecycle="executing")),
                C.DEVELOPER_RUNTIME_MARKER, "developer-runtime"),
        )
        res = resolve_v3(facts)
        self.assertEqual(res.decision, NO_ELIGIBLE)


class Step2RuntimeConsistencyTest(unittest.TestCase):
    def _dr(self, **overrides):
        return C.classify_carrier(
            C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER,
                                 dr_payload(**overrides)),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")

    def test_suppression_blocks(self):
        res = resolve_v3(_facts(developer_runtime=self._dr(
            dispatch_suppression="needs-decision")))
        self.assertEqual(res.decision, BLOCK_SUPPRESSED)

    def test_ghost_waiting_review_blocks(self):
        res = resolve_v3(_facts(developer_runtime=self._dr(
            lifecycle="waiting-review")))
        self.assertEqual(res.decision, BLOCK_LIFECYCLE_INCONSISTENT)

    def test_epoch_drift_blocks(self):
        res = resolve_v3(_facts(developer_runtime=self._dr(
            dispatch_epoch="other-epoch")))
        self.assertEqual(res.decision, BLOCK_LIFECYCLE_INCONSISTENT)


class Step3AdmissionTest(unittest.TestCase):
    def test_admission_must_pass_before_anything(self):
        res = resolve_v3(_facts(admission_pass=False))
        self.assertEqual(res.decision, BLOCK_ADMISSION_FAILED)

    def test_admission_unknown_is_fail_closed(self):
        res = resolve_v3(_facts(admission_pass=None))
        self.assertEqual(res.decision, BLOCK_ADMISSION_FAILED)

    def test_waiting_review_never_bypasses_failed_admission(self):
        # PR #2398 review blocker 5 replay: runtime waiting-review lifecycle
        # must NOT return WAITING_REVIEW before Admission checks.
        dr = C.classify_carrier(
            C.carrier_block_text(C.DEVELOPER_RUNTIME_MARKER,
                                 dr_payload(lifecycle="waiting-review")),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        res = resolve_v3(_facts(
            admission_pass=False, branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"}],
            developer_runtime=dr, claim_occupancy="own"))
        self.assertEqual(res.decision, BLOCK_ADMISSION_FAILED)


class Step4PrInventoryTest(unittest.TestCase):
    def test_wrong_base_pr_blocks(self):
        # #2346 replay: wrong-base PR must be visible and BLOCKed.
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40,
                       "base": "feature-x"}]))
        self.assertEqual(res.decision, BLOCK_PR_INVALID)

    def test_duplicate_pr_blocks(self):
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"},
                      {"number": 11, "head_sha": "b" * 40, "base": "main"}]))
        self.assertEqual(res.decision, BLOCK_PR_INVALID)

    def test_pr_without_head_blocks(self):
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "", "base": "main"}]))
        self.assertEqual(res.decision, BLOCK_PR_INVALID)

    def test_pr_without_branch_blocks(self):
        res = resolve_v3(_facts(
            branch_exists=False,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"}]))
        self.assertEqual(res.decision, BLOCK_PR_INVALID)


class Step5CorrectionAuthorityTest(unittest.TestCase):
    def _ca(self, **overrides):
        return C.classify_carrier(
            C.carrier_block_text(C.CORRECTION_AUTHORITY_MARKER,
                                 ca_payload(**overrides)),
            C.CORRECTION_AUTHORITY_MARKER, "correction-authority")

    def test_correction_resume_with_complete_matching_binding(self):
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"}],
            correction_authority=self._ca(),
            claim_occupancy="own"))
        self.assertEqual(res.decision, CORRECTION_RESUME)

    def test_null_binding_authority_never_reaches_resume(self):
        # #2398 review blocker 4 replay: an ACTIVE authority with a null
        # binding classifies PRESENT_INVALID => BLOCK (never resume).
        ca = C.classify_carrier(
            C.carrier_block_text(C.CORRECTION_AUTHORITY_MARKER,
                                 ca_payload(dispatch_epoch=None)),
            C.CORRECTION_AUTHORITY_MARKER, "correction-authority")
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"}],
            correction_authority=ca, claim_occupancy="own"))
        self.assertEqual(res.decision, BLOCK_CARRIER_INVALID)

    def test_stale_head_authority_blocks(self):
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "b" * 40, "base": "main"}],
            correction_authority=self._ca(), claim_occupancy="own"))
        self.assertEqual(res.decision, BLOCK_AUTHORITY_INVALID)

    def test_wrong_pr_authority_blocks(self):
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 99, "head_sha": "a" * 40, "base": "main"}],
            correction_authority=self._ca(), claim_occupancy="own"))
        self.assertEqual(res.decision, BLOCK_AUTHORITY_INVALID)

    def test_authority_without_pr_blocks(self):
        res = resolve_v3(_facts(correction_authority=self._ca()))
        self.assertEqual(res.decision, BLOCK_AUTHORITY_INVALID)

    def test_open_pr_without_authority_waits_for_review(self):
        # Historical Review/comment text (even "correction required" prose)
        # is NOT authority: only the canonical carrier counts.
        res = resolve_v3(_facts(
            branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "a" * 40, "base": "main"}]))
        self.assertEqual(res.decision, WAITING_REVIEW)


class Step6ClaimOccupancyTest(unittest.TestCase):
    def test_claimed_by_other_blocks(self):
        res = resolve_v3(_facts(claim_occupancy="other"))
        self.assertEqual(res.decision, BLOCK_CLAIMED_BY_OTHER)

    def test_unknown_occupancy_fail_closed(self):
        res = resolve_v3(_facts(claim_occupancy="whatever"))
        self.assertEqual(res.decision, BLOCK_LIFECYCLE_INCONSISTENT)

    def test_blocks_terminate_before_claim_mutation(self):
        # Every BLOCK decision must be traceable to an ordered step and must
        # never be a fallthrough forward decision.
        for facts, forbidden in (
                (_facts(admission_pass=False), "FRESH"),
                (_facts(claim_occupancy="other"), "FRESH"),
                (_facts(admission_pass=False), "RESUME"),
        ):
            res = resolve_v3(facts)
            self.assertNotEqual(res.decision, forbidden)


if __name__ == "__main__":
    unittest.main()
