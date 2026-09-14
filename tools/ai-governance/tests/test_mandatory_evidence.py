"""#2686 Required end-state #3 / #2674 R1-R5: required evidence is a CANONICAL
TASK FACT consumed by Result publication AND Acceptance.

Hermetic (zero network).  Frozen facts pinned here:

* the requirement manifest lives in the Work Control contract (canonical task
  facts) and is consumed read-only: a Developer publication can submit
  PASS/BLOCKED evidence for a required id but can never define, widen or
  downgrade the requirement (`EVIDENCE-SOURCE-MISMATCH`);
* the recorded runtime proof is the ACTUALLY EXECUTED validation check
  (real argv + check identity + exit code), never a reconstructed string;
  incident shapes fail closed:
    #2661 required focused assertion missing/swapped -> ASSERTION-MISMATCH,
    #2663 another/easier evidence id -> SUBSTITUTED,
    #2665 prose or non-executed proof -> NOT-RUNTIME-PROOF,
    self-declared N/A -> NA-UNAUTHORIZED (canonical authority fact required).
"""
import re
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import acceptance_decision as acc  # noqa: E402
import native_v2_execute as engine  # noqa: E402
import native_v2_result as nvr  # noqa: E402
import native_v2_roles as roles  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

DISPATCH = "a" * 32
HEAD = "b" * 40
PR = 9
REQUIRED = "focused:tests/test_x.py"
ASSERTION = REQUIRED
MANIFEST = ({"evidence_id": REQUIRED, "assertion_id": ASSERTION},)
EXECUTED = (sys.executable, "-m", "unittest", "tests.test_x")


def control(*, manifest=MANIFEST, **over) -> wc.WorkControlV2:
    fields = dict(
        revision=1, work_goal_id="V3REF-R1-CANONICAL-DOMAIN-CONTRACT",
        issue=2686, package_id="V3REF-R1-CANONICAL-DOMAIN-CONTRACT",
        state=wc.STATE_READY, dispatch_id=DISPATCH, round=1, max_rounds=2,
        mode=wc.MODE_CORRECTION, priority="P1", queue_order=20,
        executor_profile="HR-DEV-01", route="governance.agent-assets",
        dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim", owner_gate="approved",
        planned_exit="waiting-review",
        correction={"pr": PR, "reviewed_head": HEAD, "instruction_ref": "1 2"},
        required_evidence=tuple(manifest))
    fields.update(over)
    return wc.WorkControlV2(**fields)


def proof(*, command=" ".join(EXECUTED), rc=0, evidence_id=REQUIRED,
          assertion=ASSERTION) -> dict:
    """The executed-check evidence shape produced by the closure."""
    return {"kind": wc.RUNTIME_PROOF, "evidence_id": evidence_id,
            "assertion": assertion, "command": command, "exit_code": rc}


def _build(evidence=None, *, manifest=MANIFEST, status=None):
    return nvr.build_result(
        issue=2686, work_goal_id="V3REF-R1", package_id="V3REF-R1",
        dispatch_id=DISPATCH, round=1, agent_id="agent-A",
        status=status or nvr.STATUS_WAITING_REVIEW,
        evidence=evidence if evidence is not None else {REQUIRED: proof()},
        required_evidence=manifest,
        active_pr=PR, head_sha=HEAD)


class CanonicalManifestTest(unittest.TestCase):
    def test_01_manifest_is_a_canonical_work_control_fact(self):
        ctl = control()
        parsed, code, diag = wc.parse_work_control(wc.render_work_control(ctl))
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(
            ({"evidence_id": REQUIRED, "kind": wc.RUNTIME_PROOF,
              "assertion_id": ASSERTION, "waiver": {}},),
            wc.required_evidence_projection(parsed))

    def test_02_body_without_manifest_is_explicit_compatibility(self):
        body = wc.render_work_control(control(manifest=()))
        body = re.sub(r'\s*"required_evidence": \[\],\n', "\n", body)
        self.assertNotIn("required_evidence", body)
        parsed, code, diag = wc.parse_work_control(body)
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual((), wc.required_evidence_projection(parsed))

    def test_03_malformed_manifest_fails_the_control_closed(self):
        for broken in (({"assertion_id": ASSERTION},),
                       ({"evidence_id": REQUIRED, "kind": "vibes"},),
                       ({"evidence_id": REQUIRED, "waiver": "yes"},)):
            body = wc.render_work_control(control(manifest=broken))
            parsed, code, _ = wc.parse_work_control(body)
            self.assertIsNone(parsed, broken)
            self.assertEqual(wc.WC2_MALFORMED, code, broken)

    def test_04_publication_without_manifest_stays_explicit(self):
        record = nvr.build_result(
            issue=1, work_goal_id="W", package_id="P", dispatch_id=DISPATCH,
            status=nvr.STATUS_WAITING_REVIEW, round=1, agent_id="a",
            evidence={"k": "v"}, active_pr=PR, head_sha=HEAD)
        self.assertNotIn(wc.MANDATORY_EVIDENCE_KEY, record["evidence"])
        verdict = wc.verify_mandatory_evidence(record["evidence"])
        self.assertTrue(verdict["ok"])
        self.assertEqual(wc.EVIDENCE_NO_REQUIREMENTS, verdict["verdict"])


class PublicationFailClosedTest(unittest.TestCase):
    def _why(self, **kwargs) -> str:
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(**kwargs)
        return str(ctx.exception)

    def test_01_2661_required_assertion_must_be_exact(self):
        # same evidence slot, required focused assertion swapped for an easier
        # one, plus the fully absent slot
        self.assertIn(wc.EVIDENCE_ASSERTION_MISMATCH, self._why(
            evidence={REQUIRED: proof(assertion="test_something_easier")}))
        self.assertIn(wc.EVIDENCE_MISSING, self._why(evidence={"other": "x"}))
        self.assertIn(wc.EVIDENCE_MISSING, self._why(
            evidence={"other-evidence": proof(evidence_id="other-evidence")}))

    def test_02_2663_substituted_evidence_id_fails_closed(self):
        self.assertIn(wc.EVIDENCE_SUBSTITUTED, self._why(
            evidence={REQUIRED: proof(evidence_id="focused:tests/test_easier.py")}))

    def test_03_2665_prose_or_non_executed_proof(self):
        for bad in ("we verified this structurally", {"kind": "prose"},
                    proof(command=""), proof(rc=1)):
            self.assertIn(wc.EVIDENCE_NOT_RUNTIME_PROOF,
                          self._why(evidence={REQUIRED: bad}), bad)

    def test_04_exact_executed_proof_publishes_and_round_trips(self):
        record = _build()
        block = record["evidence"][wc.MANDATORY_EVIDENCE_KEY]
        self.assertEqual(wc.EVIDENCE_OK, block["verdict"])
        self.assertEqual([REQUIRED], block["satisfied"])
        self.assertEqual(list(MANIFEST), block["requirements"])
        nvr.validate_result(record)          # re-evaluated by the same evaluator
        tampered = dict(record)
        tampered["evidence"] = {k: v for k, v in record["evidence"].items()
                                if k != REQUIRED}
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            nvr.validate_result(tampered)
        self.assertIn(wc.EVIDENCE_MISSING, str(ctx.exception))

    def test_05_historical_record_without_block_is_compatible(self):
        record = _build()
        record["evidence"].pop(wc.MANDATORY_EVIDENCE_KEY)
        nvr.validate_result(record)


class DeveloperCannotDefineRequirementsTest(unittest.TestCase):
    def test_01_requirements_drift_detected_against_canonical_facts(self):
        """A publication that narrowed its own requirement fails closed."""
        narrowed = ({"evidence_id": "easier-check", "assertion_id": "easier-check"},)
        record = _build(
            evidence={"easier-check": proof(evidence_id="easier-check",
                                            assertion="easier-check")},
            manifest=narrowed)
        self.assertTrue(wc.verify_mandatory_evidence(record["evidence"])["ok"])
        verdict = wc.verify_mandatory_evidence(record["evidence"], control())
        self.assertFalse(verdict["ok"])
        self.assertEqual(wc.EVIDENCE_SOURCE_MISMATCH, verdict["verdict"])

    def test_02_acceptance_refuses_a_redefined_manifest(self):
        record = _build(manifest=())
        with self.assertRaises(acc.AcceptanceError) as ctx:
            acc.build_decision(issue=2686, result_id=record["result_id"],
                               dispatch_id=DISPATCH, active_pr=PR, head_sha=HEAD,
                               acceptance_role="HR-05", verdict="PASS",
                               result=record, control=control())
        self.assertIn(wc.EVIDENCE_SOURCE_MISMATCH, str(ctx.exception))

    def test_03_closure_reads_requirements_only_from_canonical_facts(self):
        """The plan's own assertion id can never become the requirement."""
        source = (ROOT / "native_v2_execute.py").read_text(encoding="utf-8")
        self.assertNotIn('plan.get("assertion_id")', source)
        self.assertIn("wc.required_evidence_projection(control)", source)


class OwnerAuthorizedNATest(unittest.TestCase):
    """NOT_APPLICABLE requires an EXISTING canonical authority fact."""

    WAIVED = ({"evidence_id": REQUIRED, "assertion_id": ASSERTION,
               "waiver": {"authority_ref": "disp-1"}},)
    OWNERSHIP = {"primary_responsible_role": "HR-04",
                 "acceptance_role": "HR-05"}
    FACTS = roles.authority_index(dispositions=[
        {"disposition_id": "disp-1", "owner_role": "HR-04", "issue": 2686}])

    def test_01_self_asserted_na_is_rejected(self):
        with self.assertRaises(nvr.ResultV2Error) as ctx:
            _build(evidence={"x": "y"}, manifest=self.WAIVED)
        self.assertIn(wc.EVIDENCE_NA_UNAUTHORIZED, str(ctx.exception))

    def test_02_canonical_authority_fact_allows_and_traces_it(self):
        resolved = roles.resolve_na_authority(
            wc.required_evidence_projection(control(manifest=self.WAIVED)),
            self.FACTS, ownership=self.OWNERSHIP, issue=2686)
        record = nvr.build_result(
            issue=2686, work_goal_id="V3REF-R1", package_id="V3REF-R1",
            dispatch_id=DISPATCH, round=1, agent_id="agent-A",
            status=nvr.STATUS_WAITING_REVIEW, evidence={"x": "y"},
            required_evidence=wc.required_evidence_projection(
                control(manifest=self.WAIVED)),
            authorized_na=resolved, active_pr=PR, head_sha=HEAD)
        block = record["evidence"][wc.MANDATORY_EVIDENCE_KEY]
        self.assertEqual(wc.EVIDENCE_OK, block["verdict"])
        self.assertEqual([REQUIRED], block["waived"])
        self.assertEqual("HR-04", block["authorized_na"][REQUIRED]["authority_role"])
        nvr.validate_result(record)
        ok, why = roles.verify_na_authority(
            block["requirements"], block["authorized_na"], self.FACTS,
            ownership=self.OWNERSHIP, issue=2686)
        self.assertTrue(ok, why)

    def test_03_unrelated_or_wrong_role_authority_does_not_count(self):
        cases = (
            roles.authority_index(dispositions=[
                {"disposition_id": "disp-1", "owner_role": "HR-04", "issue": 1}]),
            roles.authority_index(decisions=[
                {"decision_id": "disp-1", "acceptance_role": "HR-03", "issue": 2686}]),
            roles.authority_index(),
        )
        for facts in cases:
            resolved = roles.resolve_na_authority(
                wc.required_evidence_projection(control(manifest=self.WAIVED)),
                facts, ownership=self.OWNERSHIP, issue=2686)
            self.assertEqual({}, resolved, facts)

    def test_04_acceptance_refuses_an_unbacked_recorded_waiver(self):
        block = {"requirements": list(wc.required_evidence_projection(
                     control(manifest=self.WAIVED))),
                 "verdict": wc.EVIDENCE_OK,
                 "ok": True, "satisfied": [], "waived": [REQUIRED],
                 "authorized_na": {REQUIRED: {"authority_id": "disp-1",
                                              "authority_role": "HR-04",
                                              "authority_kind": "owner-disposition",
                                              "issue": 2686}}}
        record = {"result_id": "r1", "dispatch_id": DISPATCH, "active_pr": PR,
                  "head_sha": HEAD, "evidence": {wc.MANDATORY_EVIDENCE_KEY: block}}
        with self.assertRaises(acc.AcceptanceError) as ctx:
            acc.build_decision(issue=2686, result_id="r1", dispatch_id=DISPATCH,
                               active_pr=PR, head_sha=HEAD, acceptance_role="HR-05",
                               verdict="PASS", result=record,
                               control=control(manifest=self.WAIVED),
                               authority_facts={}, ownership=self.OWNERSHIP)
        self.assertIn("canonical authority", str(ctx.exception))


class ClosureExecutedProvenanceTest(unittest.TestCase):
    """The closure consumes canonical requirements and REAL executed argv."""

    def _workspace(self) -> str:
        root = Path(tempfile.mkdtemp(prefix="reqev-ws-"))
        subprocess.run(["git", "init", "-q", "-b", "main", str(root)], check=True)
        (root / "README.md").write_text("seed\n", encoding="utf-8")
        subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
        subprocess.run(["git", "-C", str(root), "-c", "user.email=a@b",
                        "-c", "user.name=A", "commit", "-m", "seed"], check=True)
        return str(root)

    def _run(self, *, check_id=ASSERTION, with_command=True, manifest=MANIFEST):
        published = []
        checks = [{"id": check_id, "ok": True, "rc": 0, "output_tail": ""}]
        if with_command:
            checks[0]["command"] = list(EXECUTED)

        def commit_stub(ws, *, message, branch, files, runner, push_fn):
            return {"branch": branch, "head": HEAD, "files": files}

        with mock.patch.object(engine, "commit_and_push", commit_stub):
            report = engine.run_execution_closure(
                control=control(manifest=manifest), agent_id="agent-A",
                workspace=self._workspace(), files=["impl.txt"],
                plan={"checks": [{"id": check_id, "cmd": list(EXECUTED)}]},
                commit_message="impl",
                git_runner=lambda *a, **k: (0, "", ""),
                push_fn=lambda b, h: (0, "ok"),
                pr_creator=lambda branch, head, title, body: PR,
                pr_lister=lambda issue: [],
                result_publisher=lambda issue, result: (
                    published.append(result), {"result": result})[1],
                validation_runner_fn=lambda plan, ws: {
                    "ok": True, "checks": checks, "summary": "1/1 passed"})
        return report, published

    def test_01_waiting_review_carries_the_executed_command(self):
        report, published = self._run()
        self.assertEqual("WAITING-REVIEW-PUBLISHED", report["code"])
        result = published[0]
        evidence = result["evidence"]
        self.assertEqual(" ".join(EXECUTED), evidence[REQUIRED]["command"])
        self.assertEqual(ASSERTION, evidence[REQUIRED]["assertion"])
        self.assertEqual(0, evidence[REQUIRED]["exit_code"])
        self.assertEqual(wc.EVIDENCE_OK,
                         evidence[wc.MANDATORY_EVIDENCE_KEY]["verdict"])
        nvr.validate_result(result)

    def test_02_unsatisfied_requirement_never_reaches_waiting_review(self):
        for kwargs in ({"check_id": "focused:tests/test_other.py"},
                       {"with_command": False}):
            report, published = self._run(**kwargs)
            self.assertTrue(report["blocked"], kwargs)
            self.assertEqual("B-MANDATORY-EVIDENCE-INCOMPLETE", report["code"])
            self.assertEqual(nvr.STATUS_BLOCKED, published[0]["status"])
            self.assertNotEqual(nvr.STATUS_WAITING_REVIEW,
                                published[0]["status"])

    def test_03_no_manifest_keeps_the_ordinary_contract(self):
        report, published = self._run(manifest=())
        self.assertEqual("WAITING-REVIEW-PUBLISHED", report["code"])
        self.assertEqual(wc.EVIDENCE_NO_REQUIREMENTS,
                         published[0]["evidence"][wc.MANDATORY_EVIDENCE_KEY]["verdict"])


if __name__ == "__main__":
    unittest.main()
