"""#2686 Required end-state #3: ONE mandatory-evidence evaluator consumed by
Result publication AND Acceptance, carrying only the frozen incident semantics.

Hermetic (zero network).  Incident shapes pinned here:
  * #2661 — the required focused assertion id must be present and exact;
  * #2663 — an easier/other fixture must never substitute the required id;
  * #2665 — a required machine runtime proof must never be replaced by prose;
  * Owner-authorized N/A must be traceable (owner role + authority ref).
"""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import acceptance_decision as acc  # noqa: E402
import native_v2_result as nvr  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

DISPATCH = "a" * 32
HEAD = "b" * 40
PR = 9
REQUIRED = "focused-refs-boundary"
ASSERTION = "test_refs_boundary_fail_closed"


def _build(requirement=None, evidence=None, *, na=None, status=None):
    return nvr.build_result(
        issue=2686, work_goal_id="V3REF-R1", package_id="V3REF-R1",
        dispatch_id=DISPATCH, round=1, agent_id="agent-A",
        status=status or nvr.STATUS_WAITING_REVIEW,
        evidence=evidence if evidence is not None else {
            REQUIRED: wc.runtime_proof(ASSERTION, command="pytest -k refs",
                                       exit_code=0, evidence_id=REQUIRED)},
        mandatory_evidence=requirement if requirement is not None else (),
        owner_authorized_na=na,
        active_pr=PR, head_sha=HEAD)


class MandatoryEvidenceContractTest(unittest.TestCase):
    def test_01_undeclared_publication_is_recorded_never_silent(self):
        """A publication without a declaration is EXPLICITLY NO_REQUIREMENTS.

        Historical/other flows stay compatible, but the absence of a declared
        mandatory-evidence contract is a recorded fact, never a silent pass.
        """
        record = nvr.build_result(
            issue=1, work_goal_id="W", package_id="P", dispatch_id=DISPATCH,
            status=nvr.STATUS_WAITING_REVIEW, round=1, agent_id="a",
            evidence={"k": "v"}, active_pr=PR, head_sha=HEAD)
        self.assertNotIn(wc.MANDATORY_EVIDENCE_KEY, record["evidence"])
        verdict = wc.evaluate_recorded_mandatory_evidence(record["evidence"])
        self.assertTrue(verdict.ok)
        self.assertEqual(wc.EVIDENCE_NO_REQUIREMENTS, verdict.code)

    def test_01b_declared_empty_set_is_recorded_as_such(self):
        record = _build(())
        block = record["evidence"][wc.MANDATORY_EVIDENCE_KEY]
        self.assertEqual(wc.EVIDENCE_NO_REQUIREMENTS, block["verdict"])
        nvr.validate_result(record)

    def test_02_2661_required_focused_assertion_must_be_exact(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        # same evidence slot, but the required focused assertion was swapped for
        # an easier one (#2661)
        easier_assertion = dict(
            wc.runtime_proof("test_something_easier", command="pytest -k easy"),
            evidence_id=REQUIRED)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(req, {REQUIRED: easier_assertion})
        self.assertIn(wc.EVIDENCE_ASSERTION_MISMATCH, str(ctx.exception))
        # the exact assertion passes
        record = _build(req)
        verdict = wc.evaluate_recorded_mandatory_evidence(record["evidence"])
        self.assertEqual(wc.EVIDENCE_OK, verdict.code)

    def test_03_2663_easier_fixture_may_not_substitute_required_id(self):
        req = wc.EvidenceRequirement(
            REQUIRED, assertion_id=ASSERTION,
            forbidden_substitutes=("fixture-easier",))
        easier = wc.runtime_proof(ASSERTION, command="pytest -k easy",
                                  fixture="fixture-easier")
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(req, {REQUIRED: easier})
        self.assertIn(wc.EVIDENCE_SUBSTITUTED, str(ctx.exception))
        # a different evidence id can never stand in for the required one
        with self.assertRaises(nvr.ResultV2Error) as ctx2:
            _build(req, {REQUIRED: dict(wc.runtime_proof(ASSERTION, command="x"),
                                        evidence_id="something-else")})
        self.assertIn(wc.EVIDENCE_SUBSTITUTED, str(ctx2.exception))
        # the cited focused fixture passes
        ok = wc.runtime_proof(ASSERTION, command="pytest -k refs",
                              fixture="fixture-refs-boundary",
                              evidence_id=REQUIRED)
        self.assertEqual(
            wc.EVIDENCE_OK,
            wc.evaluate_recorded_mandatory_evidence(
                _build(req, {REQUIRED: ok})["evidence"]).code)

    def test_04_2665_runtime_proof_may_not_be_replaced_by_prose(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(req, {REQUIRED: "全部 focused 测试已通过（口述）"})
        self.assertIn(wc.EVIDENCE_NOT_RUNTIME_PROOF, str(ctx.exception))
        with self.assertRaises(nvr.ResultV2Error) as ctx2:
            _build(req, {REQUIRED: {"kind": wc.EVIDENCE_RUNTIME_PROOF,
                                    "evidence_id": REQUIRED,
                                    "assertion": ASSERTION,
                                    "command": "pytest -k refs",
                                    "exit_code": 1}})
        self.assertIn(wc.EVIDENCE_NOT_RUNTIME_PROOF, str(ctx2.exception))

    def test_05_required_slot_missing_fails_closed(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(req, {"other-evidence": wc.runtime_proof("x", command="y")})
        self.assertIn(wc.EVIDENCE_MISSING, str(ctx.exception))

    def test_06_owner_authorized_na_must_be_traceable(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        other = {"other-evidence": wc.runtime_proof("x", command="y")}
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(req, dict(other), na={REQUIRED: {"owner_role": "HR-04"}})
        self.assertIn(wc.EVIDENCE_NA_UNAUTHORIZED, str(ctx.exception))
        with self.assertRaises(nvr.ResultV2Error):
            _build(req, dict(other), na={REQUIRED: {"owner_role": "HR-DEV-01",
                                                    "authority_ref": "5661299864"}})
        record = _build(req, dict(other), na={REQUIRED: {"owner_role": "HR-04",
                                                         "authority_ref": "5661299864"}})
        verdict = wc.evaluate_recorded_mandatory_evidence(record["evidence"])
        self.assertTrue(verdict.ok)
        self.assertEqual((REQUIRED,), verdict.waived)

    def test_07_declaration_is_recorded_and_tamper_detected(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        record = _build(req)
        block = record["evidence"][wc.MANDATORY_EVIDENCE_KEY]
        self.assertEqual(wc.EVIDENCE_OK, block["verdict"])
        self.assertEqual([REQUIRED], block["satisfied"])
        nvr.validate_result(record)  # recorded block re-evaluates
        tampered = dict(record)
        evidence = dict(record["evidence"])
        del evidence[REQUIRED]
        tampered["evidence"] = evidence
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            nvr.validate_result(tampered)
        self.assertIn(wc.EVIDENCE_MISSING, str(ctx.exception))

    def test_08_historical_records_without_block_stay_compatible(self):
        record = _build()
        evidence = dict(record["evidence"])
        del evidence[wc.MANDATORY_EVIDENCE_KEY]
        record["evidence"] = evidence
        nvr.validate_result(record)
        verdict = wc.evaluate_recorded_mandatory_evidence(record["evidence"])
        self.assertTrue(verdict.ok)
        self.assertEqual(wc.EVIDENCE_NO_REQUIREMENTS, verdict.code)


class AcceptanceConsumesSameEvaluatorTest(unittest.TestCase):
    def _result(self):
        req = wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)
        return _build(req)

    def test_01_acceptance_records_the_verdict_ref(self):
        result = self._result()
        decision = acc.build_decision(
            issue=2686, result_id=result["result_id"],
            dispatch_id=DISPATCH, active_pr=PR, head_sha=HEAD,
            acceptance_role="HR-05", verdict="PASS", result=result)
        self.assertIn("mandatory-evidence=" + wc.EVIDENCE_OK,
                      decision["evidence_refs"])

    def test_02_acceptance_refuses_failed_mandatory_evidence(self):
        result = dict(self._result())
        evidence = dict(result["evidence"])
        del evidence[REQUIRED]          # proof removed, block still claims OK
        result["evidence"] = evidence
        with self.assertRaises(acc.AcceptanceError) as ctx:
            acc.build_decision(issue=2686, result_id=result["result_id"],
                               dispatch_id=DISPATCH, active_pr=PR, head_sha=HEAD,
                               acceptance_role="HR-05", verdict="PASS",
                               result=result)
        self.assertIn(wc.EVIDENCE_MISSING, str(ctx.exception))

    def test_03_publish_decision_rechecks_before_signing(self):
        result = dict(self._result())
        evidence = dict(result["evidence"])
        del evidence[REQUIRED]
        result["evidence"] = evidence
        decision = {
            "schema_version": 2, "decision_id": "d1", "issue": 2686,
            "result_id": result["result_id"], "dispatch_id": DISPATCH,
            "active_pr": PR, "head_sha": HEAD, "acceptance_role": "HR-05",
            "verdict": "PASS", "evidence_refs": [], "note": "",
        }

        def _no_transport(*_args, **_kwargs):
            raise AssertionError("transport must not be reached")

        with self.assertRaises(acc.AcceptanceError) as ctx:
            acc.publish_decision(2686, decision, repo="skawu/huayan",
                                 configured_acceptance_role="HR-05",
                                 current_result=result, gh_json=_no_transport,
                                 read_comments=_no_transport)
        self.assertIn(wc.EVIDENCE_MISSING, str(ctx.exception))

    def test_04_same_evaluator_both_sides(self):
        result = self._result()
        self.assertEqual(
            wc.evaluate_recorded_mandatory_evidence(result["evidence"]).code,
            wc.mandatory_evidence_block(
                [wc.EvidenceRequirement(REQUIRED, assertion_id=ASSERTION)],
                result["evidence"])["verdict"])


if __name__ == "__main__":
    unittest.main()
