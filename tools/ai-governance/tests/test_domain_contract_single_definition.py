"""#2686: the canonical V3 domain contract is defined EXACTLY ONCE.

Hermetic (zero network).  Pins the four facts the Issue freezes:

1. single definition — every canonical record marker/parser/validator and every
   state/gate/status enum has exactly one defining module; every other module
   is a projection (and a projection is mechanically distinguishable from a
   definition);
2. projection equivalence — the projected Result reader returns exactly what the
   canonical parser returns on the same frozen records (valid + every
   present-but-broken shape stays fail-closed);
3. mandatory evidence — Result publication fails closed when required evidence
   is missing or substituted (the #2661/#2663/#2665 incident shapes), and the
   frozen status surface cannot be widened by a caller;
4. ordinary product task contract — a legal ordinary Ready/approved packet stays
   executable through the PACKET_EXECUTABLE_PRECHECK.
"""
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_result as result_v2  # noqa: E402
import self_discovery_core as sdc  # noqa: E402
from agent_governance import packet_precheck as pp  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as owner  # noqa: E402

DISPATCH = "d" * 32
HEAD = "b" * 40


def _sources() -> dict:
    """Every governance source module: name -> text (no network, no import)."""
    out = {}
    for path in sorted(ROOT.glob("*.py")) + sorted((ROOT / "agent_governance").glob("*.py")):
        out[str(path.relative_to(ROOT)).replace("\\", "/")] = path.read_text(encoding="utf-8")
    return out


SOURCES = _sources()

#: Separate legacy record FAMILY (``agent-result/v1``), referenced only by its
#: own publish/discover CLIs and its own test.  No V2 module imports it, so it is
#: not a duplicate of any of the five canonical V3 records.
LEGACY_FAMILY_MODULES = frozenset({"agent_governance/agent_result.py"})


def _definers(fragment: str, *, include_legacy: bool = False) -> list:
    return sorted(name for name, text in SOURCES.items()
                  if fragment in text
                  and (include_legacy or name not in LEGACY_FAMILY_MODULES))


def _definition_count(symbol: str) -> int:
    needle = f"def {symbol}("
    return sum(text.count(needle) for name, text in SOURCES.items()
               if name not in LEGACY_FAMILY_MODULES)


class SingleDefinitionTest(unittest.TestCase):
    """Acceptance: duplicate canonical state/schema definitions = 0."""

    def test_01_work_control_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-work-control:v2 -->"),
                         ["agent_governance/work_control_v2.py"])
        self.assertEqual(_definition_count("parse_work_control"), 1)

    def test_02_claim_v2_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-claim:v2 -->"),
                         ["check_claim_arbitration.py"])
        for symbol in ("parse_claim_v2_comment", "normalize_claim_v2",
                       "validate_claim_v2", "arbitrate_v2"):
            self.assertEqual(_definition_count(symbol), 1, symbol)

    def test_03_result_v2_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-result:v2 -->"),
                         ["native_v2_result.py"])
        for symbol in ("parse_results", "validate_result", "build_result",
                       "current_dispatch_result"):
            self.assertEqual(_definition_count(symbol), 1, symbol)
        # the deleted second parser must not come back, in any spelling
        self.assertEqual(_definers("_extract_marker_json"), [])
        self.assertEqual(_definition_count("_extract_marker_json"), 0)
        # the projection must be a projection, not a re-definition
        self.assertNotIn("RESULT_V2_MARKER", vars(sdc))
        self.assertNotIn("RESULT_V2_PAYLOAD_KEY", vars(sdc))
        self.assertIn("native_v2_result", SOURCES["self_discovery_core.py"])

    def test_04_disposition_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-owner-disposition"),
                         ["owner_disposition.py"])
        for symbol in ("parse_dispositions", "validate_disposition", "build_disposition"):
            self.assertEqual(_definition_count(symbol), 1, symbol)

    def test_05_acceptance_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-acceptance"),
                         ["acceptance_decision.py"])
        for symbol in ("parse_decisions", "validate_decision", "build_decision"):
            self.assertEqual(_definition_count(symbol), 1, symbol)

    def test_06_task_evaluation_defined_once(self):
        self.assertEqual(_definers("<!-- huayan-task-evaluation"),
                         ["task_evaluation.py"])
        for symbol in ("parse_evaluations", "validate_evaluation", "build_evaluation"):
            self.assertEqual(_definition_count(symbol), 1, symbol)

    def test_07_state_and_gate_surface_defined_once(self):
        """State/mode/status/gate VALUES are defined in the WC domain owner only.

        Adapters may project the names (``DECISION_SOURCES = frozenset(...)``),
        but restating a *value* is the duplication this Issue forbids.
        """
        owner_module = "agent_governance/work_control_v2.py"
        literals = (
            'STATE_READY = "ready"',
            'STATE_BLOCKED = "blocked"',
            'STATE_NEEDS_DECISION = "needs-decision"',
            'STATE_COMPLETED = "completed"',
            'MODE_FRESH = "fresh"',
            'MODE_CORRECTION = "correction"',
            'RESULT_FAILED_MECHANICAL = "failed-mechanical"',
            'RESULT_STATUSES = (RESULT_WAITING_REVIEW',
            'DECISION_SOURCES = (STATE_BLOCKED',
            'EXECUTABLE_GATES = ("not-required", "approved")',
        )
        for literal in literals:
            definers = _definers(literal)
            self.assertEqual(definers, [owner_module], f"{literal}: {definers}")

    def test_08_no_restated_literal_sets_remain(self):
        """The old restated frozensets must not reappear in any adapter."""
        for literal in ('frozenset({"ready"})',
                        'frozenset({"blocked", "needs-decision"})',
                        'frozenset({"not-required", "approved"})'):
            self.assertEqual(_definers(literal), [], literal)

    def test_09_adapters_consume_the_canonical_surface(self):
        self.assertEqual(pp.EXECUTABLE_STATES, frozenset({wc.STATE_READY}))
        self.assertEqual(pp.DECISION_SOURCES, frozenset(wc.DECISION_SOURCES))
        self.assertEqual(pp.EXECUTABLE_OWNER_GATES, frozenset(wc.EXECUTABLE_GATES))
        self.assertEqual(owner._OWNER_GATE_EXECUTABLE, frozenset(wc.EXECUTABLE_GATES))
        self.assertIs(wc._EXECUTABLE_GATES, wc.EXECUTABLE_GATES)

    def test_10_structural_admission_consumes_the_same_gate_surface(self):
        """#2686 R1 correction blocker 2: no driftable literal gate copy."""
        source = SOURCES["agent_governance/work_control_v2.py"]
        self.assertNotIn('not in ("not-required", "approved")', source)
        self.assertIn("if owner_gate not in EXECUTABLE_GATES:", source)

    def test_11_required_evidence_evaluator_defined_once_and_shared(self):
        """#2686 R1c: ONE evaluator, consumed by publication AND acceptance."""
        self.assertEqual(_definition_count("evaluate_required_evidence"), 1)
        self.assertEqual(_definition_count("verify_mandatory_evidence"), 1)
        self.assertEqual(_definers("def evaluate_required_evidence("),
                         ["agent_governance/work_control_v2.py"])
        self.assertIn("evaluate_required_evidence",
                      SOURCES["native_v2_result.py"])
        for consumer in ("acceptance_decision.py", "native_v2_result.py"):
            self.assertIn("verify_mandatory_evidence", SOURCES[consumer])

    def test_12_requirements_are_canonical_task_facts_not_caller_input(self):
        """The manifest is a Work Control fact; the Developer only submits
        evidence for it (R1c blocker 1)."""
        canonical = SOURCES["agent_governance/work_control_v2.py"]
        self.assertIn("required_evidence: tuple = ()", canonical)
        self.assertIn("def required_evidence_projection(", canonical)

    def test_13_no_project_role_allow_list_in_the_domain(self):
        """R1c blocker 2: Authority resolution lives in the authority layer."""
        canonical = SOURCES["agent_governance/work_control_v2.py"]
        self.assertNotIn("HR-", canonical)
        self.assertNotIn("owner_role", canonical)
        for stale in ("EvidenceRequirement", "MANDATORY_EVIDENCE_OWNER_ROLES",
                      "evaluate_mandatory_evidence",
                      "evaluate_recorded_mandatory_evidence", "runtime_proof("):
            for name, source in SOURCES.items():
                self.assertNotIn(stale, source, f"{stale} still in {name}")
        self.assertIn("def resolve_na_authority(", SOURCES["native_v2_roles.py"])

    def test_14_runtime_proof_provenance_is_owned_by_the_canonical_adapter(self):
        """R4: the executed-argv provenance owner is now the canonical adapter
        feeding the one observable process primitive (the retired
        validation_runner / native_v2_execute writers no longer exist)."""
        self.assertIn("from agent_governance import observable_process as obs",
                      SOURCES["local_execution_adapter.py"])
        self.assertIn("command_summary",
                      SOURCES["agent_governance/observable_process.py"])
        for retired in ("validation_runner.py", "native_v2_execute.py"):
            self.assertNotIn(retired, SOURCES)


class ResultProjectionEquivalenceTest(unittest.TestCase):
    """Projection == canonical parser, on the frozen record shapes."""

    @staticmethod
    def _valid_record() -> dict:
        return result_v2.build_result(
            issue=2686, work_goal_id="V3REF-R1-CANONICAL-DOMAIN-CONTRACT",
            package_id="V3REF-R1-CANONICAL-DOMAIN-CONTRACT",
            dispatch_id=DISPATCH, status=result_v2.STATUS_FAILED_MECHANICAL,
            round=1, agent_id="agent-x", evidence={"machine_code": "B-TEST"})

    def _fixtures(self) -> dict:
        valid = result_v2.render_result(self._valid_record())
        return {
            "valid": [{"body": valid, "id": 1}],
            "no_record": [{"body": "ordinary prose comment", "id": 2}],
            "duplicate_blocks": [{"body": valid + "\n" + valid, "id": 3}],
            "missing_fence": [{"body": result_v2.RESULT_V2_MARKER, "id": 4}],
            "missing_payload_key": [{
                "body": result_v2.RESULT_V2_MARKER + "\n```json\n"
                        + '{"other": 1}' + "\n```", "id": 5}],
            "invalid_status": [{
                "body": result_v2.RESULT_V2_MARKER + "\n```json\n"
                        + '{"huayan_result_v2": {"status": "shipped"}}' + "\n```",
                "id": 6}],
        }

    def test_01_projection_matches_canonical_parser(self):
        for name, comments in self._fixtures().items():
            canonical = result_v2.parse_results(comments)
            projected = sdc.extract_result_v2_facts(comments)
            self.assertEqual(canonical, projected, name)

    def test_02_readability_is_fail_closed(self):
        observed = {name: sdc.extract_result_v2_facts(comments)[0]
                    for name, comments in self._fixtures().items()}
        self.assertTrue(observed["valid"])
        self.assertTrue(observed["no_record"])
        for broken in ("duplicate_blocks", "missing_fence",
                       "missing_payload_key", "invalid_status"):
            self.assertFalse(observed[broken], broken)

    def test_03_marker_projection_equals_owner(self):
        self.assertEqual(sdc.RESULT_V2_MARKER, result_v2.RESULT_V2_MARKER)
        self.assertEqual(sdc.RESULT_V2_PAYLOAD_KEY, result_v2.RESULT_V2_PAYLOAD_KEY)

    def test_04_valid_record_round_trips_through_projection(self):
        readable, results = sdc.extract_result_v2_facts(self._fixtures()["valid"])
        self.assertTrue(readable)
        self.assertEqual(len(results), 1)
        self.assertEqual(results[0]["dispatch_id"], DISPATCH)
        self.assertEqual(results[0]["status"], wc.RESULT_FAILED_MECHANICAL)


class MandatoryEvidenceFailClosedTest(unittest.TestCase):
    """Acceptance: missing/substituted mandatory evidence fails closed."""

    def _build(self, **over):
        kw = dict(issue=2686, work_goal_id="WG", package_id="PKG",
                  dispatch_id=DISPATCH, status=result_v2.STATUS_FAILED_MECHANICAL,
                  round=1, agent_id="agent-x", evidence={"machine_code": "B-TEST"})
        kw.update(over)
        if kw.get("status") == result_v2.STATUS_WAITING_REVIEW:
            kw.setdefault("required_evidence", ())
        return result_v2.build_result(**kw)

    def test_01_evidence_missing_fails_closed(self):
        for evidence in ({}, None, "not-an-object"):
            with self.assertRaises(result_v2.ResultV2Error):
                self._build(evidence=evidence)

    def test_02_evidence_substituted_or_null_fails_closed(self):
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(evidence={"machine_code": None})
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(evidence={"": "value"})

    def test_03_status_surface_cannot_be_widened(self):
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(status="shipped")

    def test_04_waiting_review_requires_exact_delivery_identity(self):
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(status=result_v2.STATUS_WAITING_REVIEW)
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(status=result_v2.STATUS_WAITING_REVIEW, active_pr=1,
                        head_sha="not-a-sha")
        self._build(status=result_v2.STATUS_WAITING_REVIEW, active_pr=1, head_sha=HEAD)

    def test_05_pre_pr_terminal_must_not_carry_delivery_identity(self):
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(active_pr=7)
        with self.assertRaises(result_v2.ResultV2Error):
            self._build(head_sha=HEAD)

    def test_06_rendered_record_validates(self):
        record = self._build()
        self.assertEqual(result_v2.validate_result(record)["status"],
                         wc.RESULT_FAILED_MECHANICAL)


class OrdinaryProductContractTest(unittest.TestCase):
    """Acceptance: the ordinary product task contract remains valid."""

    @staticmethod
    def _control(**over):
        base = dict(revision=1, work_goal_id="WG", issue=960, package_id="PKG",
                    state=wc.STATE_READY, dispatch_id=DISPATCH, round=1, max_rounds=2,
                    mode=wc.MODE_FRESH, priority="P0", queue_order=0,
                    executor_profile="HR-DEV-01", route="governance.python",
                    dependencies={"issues": [], "prs": []},
                    base_policy="remote-main-at-claim",
                    owner_gate="not-required", planned_exit="waiting-review")
        base.update(over)
        return wc.WorkControlV2(**base)

    def test_01_ordinary_ready_packet_is_executable(self):
        for gate in wc.EXECUTABLE_GATES:
            verdict = pp.evaluate_packet_executable(
                static_readable=True, static_ok=True, admission_ok=True,
                control=self._control(owner_gate=gate))
            self.assertTrue(verdict["packet_executable"], gate)
            self.assertEqual(verdict["machine_code"], pp.CODE_OK)

    def test_02_non_executable_states_block(self):
        for state in (wc.STATE_BLOCKED, wc.STATE_NEEDS_DECISION,
                      wc.STATE_COMPLETED, wc.STATE_CANCELLED, wc.STATE_SUPERSEDED):
            verdict = pp.evaluate_packet_executable(
                static_readable=True, static_ok=True, admission_ok=True,
                control=self._control(state=state))
            self.assertFalse(verdict["packet_executable"], state)
            self.assertEqual(verdict["machine_code"], pp.CODE_WC_STATE)

    def test_03_failed_mechanical_routes_owner_recovery(self):
        verdict = pp.evaluate_packet_executable(
            static_readable=True, static_ok=True, admission_ok=True,
            control=self._control(),
            results=[{"dispatch_id": DISPATCH, "status": wc.RESULT_FAILED_MECHANICAL}])
        self.assertFalse(verdict["packet_executable"])
        self.assertEqual(verdict["machine_code"], pp.CODE_FAILED_MECHANICAL)

    def test_04_canonical_status_surface_is_the_only_input(self):
        verdict = pp.evaluate_packet_executable(
            static_readable=True, static_ok=True, admission_ok=True,
            control=self._control(mode=wc.MODE_CORRECTION,
                                  correction={"reviewed_head": HEAD}),
            results=[{"dispatch_id": DISPATCH, "status": wc.RESULT_BLOCKED}])
        self.assertFalse(verdict["packet_executable"])
        self.assertEqual(verdict["machine_code"], pp.CODE_RESULT_IMMUTABLE)


if __name__ == "__main__":
    unittest.main()
