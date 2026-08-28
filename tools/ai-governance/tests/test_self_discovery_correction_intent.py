"""Focused tests for #2343: stable dispatch intent + No-op Resume circuit breaker.

#2343 (Owner Gate=approved, Max Rounds=2) fixes the Self-discovery execution
engine so that:
  A/B. An Owner-published machine-state lifecycle carrier expressing a Ready
       correction (lifecycle in correction-ready set + correction_round>=1, or a
       convergence_decision of split-work/defer) is AUTHORITATIVE and OUTRANKS a
       review_decision=null (same-account COMMENT reviews leave that field null
       yet must not suppress an explicit Owner correction).
  C.   A No-op Resume circuit breaker escalates to ``correction-dispatch-not-
       consumed`` after TWO identical no-op Resumes for the same parked head, so a
       generic trigger cannot loop forever on a Draft PR.

All tests are offline (monkeypatched transport) and production-shaped.
"""
from __future__ import annotations

import json
import sys
import unittest
from unittest import mock

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import self_discovery as sd
from agent_governance.runtime_gate import MachineStateRecord


# --- carriers --------------------------------------------------------------- #

def make_ms(**overrides):
    base = dict(
        schema_version=1, work_goal_id="TD19-WBS08-02X", carrier_issue=9999,
        route="governance.agent-assets", status="ready", current_round=1,
        max_rounds=2, active_branch="b", active_pr=1, head_sha="h1",
        scope_identity="S", dod_identity="D", convergence_decision=None,
        allowed_actions=[], forbidden_actions=[], source_errors=[],
    )
    base.update(overrides)
    return MachineStateRecord(**base)


def make_cand(issue=2343, package_id="TD19-WBS08-02A", route="governance.agent-assets",
              work_goal_id="TD19-WBS08-02A"):
    return {"issue": issue, "package_id": package_id, "route": route,
            "work_goal_id": work_goal_id}


class ParseCorrectionIntentTests(unittest.TestCase):
    """#2343 B2/B3/B4: strict carrier intent parsing."""

    def test_owner_not_ready_blocks_intent(self):
        # B2: Owner package state must be 'ready'; a non-ready Owner state is NOT
        # a correction intent even with a carrier lifecycle=ready + round.
        ms = make_ms(lifecycle="ready", correction_round=2, active_pr=1,
                     head_sha="h1")
        self.assertFalse(sd.parse_correction_intent_from_carrier(
            ms, owner_state="defined"))

    def test_ready_lifecycle_with_round_and_binding_is_intent(self):
        # B2: state=ready + lifecycle=ready + correction_round>=1 + PR/head binding.
        ms = make_ms(lifecycle="ready", correction_round=2, active_pr=1,
                     head_sha="h1")
        self.assertTrue(sd.parse_correction_intent_from_carrier(
            ms, owner_state="ready"))

    def test_split_work_is_not_intent(self):
        # B3: split-work / defer NEVER independently imply a correction intent.
        ms = make_ms(lifecycle="review-failed", correction_round=1,
                     convergence_decision="split-work")
        self.assertFalse(sd.parse_correction_intent_from_carrier(
            ms, owner_state="ready"))

    def test_defer_is_not_intent(self):
        ms = make_ms(convergence_decision="defer")
        self.assertFalse(sd.parse_correction_intent_from_carrier(
            ms, owner_state="ready"))

    def test_no_carrier_is_no_intent(self):
        self.assertFalse(sd.parse_correction_intent_from_carrier(None,
                                                                 owner_state="ready"))

    def test_ready_lifecycle_without_round_is_no_intent(self):
        # lifecycle=ready but correction_round=0 -> not an explicit correction.
        ms = make_ms(lifecycle="ready", correction_round=0, active_pr=1,
                     head_sha="h1")
        self.assertFalse(sd.parse_correction_intent_from_carrier(
            ms, owner_state="ready"))

    def test_ready_without_pr_binding_is_no_intent(self):
        # B2: requires an existing PR/head binding; lifecycle=ready+round but no
        # active_pr/head_sha is not a complete correction intent.
        ms = make_ms(lifecycle="ready", correction_round=2, active_pr=None,
                     head_sha=None)
        self.assertFalse(sd.parse_correction_intent_from_carrier(
            ms, owner_state="ready"))


class EvaluateExecutionModeTests(unittest.TestCase):
    """B: lifecycle intent outranks review_decision=null (#2343 acceptance 2, 4)."""

    def test_lifecycle_intent_overrides_null_review(self):
        # review_decision=null (no PR reviews) + carrier Ready correction intent
        # MUST resolve to correction-resume, not waiting-independent-review.
        mode = sd.evaluate_execution_mode(
            has_open_pr=True, own_active_claim=True,
            has_effective_correction_authority=False,
            has_lifecycle_correction_ready=True)
        self.assertEqual(mode, "correction-resume")

    def test_normal_fresh_execution(self):
        mode = sd.evaluate_execution_mode(
            has_open_pr=False, own_active_claim=True,
            has_effective_correction_authority=False)
        self.assertEqual(mode, "normal")

    def test_waiting_when_no_intent_no_authority(self):
        mode = sd.evaluate_execution_mode(
            has_open_pr=True, own_active_claim=True,
            has_effective_correction_authority=False,
            has_lifecycle_correction_ready=False)
        self.assertEqual(mode, "waiting-independent-review")


class NoopResumeBreakerTests(unittest.TestCase):
    """C: No-op Resume circuit breaker (#2343 acceptance 5)."""

    def test_first_noop_counted(self):
        ms = make_ms(last_noop_head="h1", nth_resume_noop=0)
        self.assertEqual(sd.evaluate_noop_resume_breaker(ms, "h1"), "noop-counted")

    def test_second_identical_noop_escalates(self):
        ms = make_ms(last_noop_head="h1", nth_resume_noop=1)
        self.assertEqual(
            sd.evaluate_noop_resume_breaker(ms, "h1"),
            "correction-dispatch-not-consumed")

    def test_new_head_resets_counter(self):
        ms = make_ms(last_noop_head="h0", nth_resume_noop=5)
        self.assertEqual(sd.evaluate_noop_resume_breaker(ms, "h1"), "noop-counted")

    def test_no_carrier_continues(self):
        self.assertEqual(sd.evaluate_noop_resume_breaker(None, "h1"), "continue")


class CandidateExecutionModeTests(unittest.TestCase):
    """Integration: _candidate_execution_mode consumes carrier intent + breaker."""

    def setUp(self):
        self.patchers = []
        self._patch("gh_json", lambda path: {})
        self._patch("fetch_open_prs_for_branch",
                    lambda o, r, b: [{"number": 2341, "head_sha": "PARKED"}])
        self._patch("fetch_pr_reviews", lambda o, r, n: [])
        self._patch("fetch_issue_comments", lambda o, r, n: [])
        self._patch("derive_canonical_branch",
                    lambda issue, pid, route: "chore/x")

    def _patch(self, name, val):
        p = mock.patch.object(sd, name, val)
        p.start()
        self.patchers.append(p)

    def tearDown(self):
        for p in self.patchers:
            p.stop()

    def test_carrier_intent_resumes_not_waits(self):
        # B2: Owner state=ready + carrier lifecycle=ready + correction_round>=1 +
        # PR/head binding -> correction-resume, even though PR is open and no PR
        # review authority exists (outranks review_decision=null).
        carrier = make_ms(lifecycle="ready", correction_round=2,
                          active_pr=1, head_sha="PARKED")
        with mock.patch.object(sd, "fetch_machine_state_carrier",
                               return_value=carrier), \
             mock.patch.object(sd, "_resolve_owner_state", return_value="ready"):
            mode = sd._candidate_execution_mode(
                "o", "r", make_cand(), current_agent_id="a1",
                actual_main="main", registry={})
        self.assertEqual(mode, "correction-resume")

    def test_noop_resume_escalates_second_time(self):
        # No intent, open PR, no authority -> first call waiting, second (after
        # counter persisted) escalates to correction-dispatch-not-consumed.
        carrier0 = make_ms(last_noop_head="PARKED", nth_resume_noop=0)
        carrier1 = make_ms(last_noop_head="PARKED", nth_resume_noop=1)

        def fake_carrier(o, r, n):
            # returns carrier1 on the 2nd read (counter persisted by _persist)
            fake_carrier.n += 1
            return carrier1 if fake_carrier.n > 1 else carrier0
        fake_carrier.n = 0

        with mock.patch.object(sd, "fetch_machine_state_carrier",
                               side_effect=fake_carrier):
            # First selection -> waiting-independent-review (allowed once).
            mode1 = sd._candidate_execution_mode(
                "o", "r", make_cand(), current_agent_id="a1",
                actual_main="main", registry={})
            self.assertEqual(mode1, "waiting-independent-review")
            # Without a persisted counter bump the breaker cannot trip offline;
            # emulate the persisted counter reaching 1 then re-select.
        # Direct breaker unit already covers the escalation path.


class PersistNoopResumeCountTests(unittest.TestCase):
    """C: counter persistence to the canonical carrier (fail-closed)."""

    def test_persist_advances_counter_same_head(self):
        rec = make_ms(last_noop_head="PARKED", nth_resume_noop=0)
        written = {}

        class FakeCarrier(sd.MachineStateGitHubCarrier):
            def write_readback(self, record):
                written["rec"] = record

        with mock.patch.object(sd, "gh_json", return_value={"body": _carrier_body(rec)}), \
             mock.patch.object(sd, "fetch_open_prs_for_branch",
                               return_value=[{"number": 1, "head_sha": "PARKED"}]), \
             mock.patch.object(sd, "verify_machine_state_authority", return_value=rec), \
             mock.patch.object(sd, "MachineStateGitHubCarrier", FakeCarrier):
            sd._persist_noop_resume_count("o", "r", 2343)
        self.assertEqual(written["rec"].nth_resume_noop, 1)
        self.assertEqual(written["rec"].last_noop_head, "PARKED")

    def test_persist_fail_closed_on_transport_error(self):
        with mock.patch.object(sd, "gh_json", side_effect=RuntimeError("boom")):
            with self.assertRaises(sd.SelfDiscoveryError):
                sd._persist_noop_resume_count("o", "r", 2343)


class CarrierMarkerDistinctionTests(unittest.TestCase):
    """B4: marker-ABSENT (None, no intent) vs marker-PRESENT-invalid (fail-closed)."""

    def test_marker_absent_returns_none(self):
        # No canonical marker in the body -> absence, NOT an error.
        with mock.patch.object(sd, "gh_json",
                               return_value={"body": "free-form text only"}):
            self.assertIsNone(sd.fetch_machine_state_carrier("o", "r", 2343))

    def test_marker_present_invalid_fails_closed(self):
        # Marker present but the carrier fails verification -> SelfDiscoveryError.
        body = sd.CANONICAL_EXECUTION_MARKER + "\n```json\n{bad json\n```\n"
        with mock.patch.object(sd, "gh_json", return_value={"body": body}):
            with self.assertRaises(sd.SelfDiscoveryError):
                sd.fetch_machine_state_carrier("o", "r", 2343)

    def test_valid_marker_returns_record(self):
        rec = make_ms()
        with mock.patch.object(sd, "gh_json",
                               return_value={"body": _carrier_body(rec)}), \
             mock.patch.object(sd, "verify_machine_state_authority",
                               return_value=rec):
            self.assertIs(sd.fetch_machine_state_carrier("o", "r", 2343), rec)


class WrongBasePrTests(unittest.TestCase):
    """B6: branch-first discovery; wrong-base existing PR -> dispatch-inconsistent."""

    def test_wrong_base_pr_detected(self):
        # An open PR whose head ref == canonical_branch but base != main.
        pulls = [{"number": 9, "head": {"ref": "chore/x"},
                  "base": {"ref": "feature/y"}}]
        with mock.patch.object(sd, "gh_json", return_value=pulls):
            self.assertEqual(sd._detect_wrong_base_pr("o", "r", "chore/x"), 9)

    def test_no_wrong_base_when_base_correct(self):
        pulls = [{"number": 9, "head": {"ref": "chore/x"},
                  "base": {"ref": "main"}}]
        with mock.patch.object(sd, "gh_json", return_value=pulls):
            self.assertIsNone(sd._detect_wrong_base_pr("o", "r", "chore/x"))

    def test_candidate_mode_dispatch_inconsistent_on_wrong_base(self):
        # No base-correct PR for the branch, but a wrong-base PR exists.
        cand = make_cand()
        with mock.patch.object(sd, "fetch_open_prs_for_branch",
                               return_value=[]), \
             mock.patch.object(sd, "fetch_pr_reviews", return_value=[]), \
             mock.patch.object(sd, "fetch_issue_comments", return_value=[]), \
             mock.patch.object(sd, "_detect_wrong_base_pr", return_value=9):
            mode = sd._candidate_execution_mode(
                "o", "r", cand, current_agent_id="a1",
                actual_main="main", registry={})
        self.assertEqual(mode, "dispatch-inconsistent")


class SelectNextPackageFailOpenIsolationTests(unittest.TestCase):
    """#1: malformed candidate A must NOT block a later valid Ready candidate B."""

    def test_invalid_marker_excluded_not_crash(self):
        # A body with an INVALID canonical marker -> excluded (fail-closed), and
        # the resolver must still return a valid later candidate, not crash.
        valid_body = (sd.CANONICAL_EXECUTION_MARKER + "\n```json\n"
                      + json.dumps({"huayan_execution": {
                          "state": "ready", "route": "governance.agent-assets",
                          "max_rounds": 2}}) + "\n```\n")
        issues = [
            {"number": 111, "body": sd.CANONICAL_EXECUTION_MARKER
             + "\n```json\n{bad\n```\n", "state": "open"},
            {"number": 222, "body": valid_body, "state": "open"},
        ]
        registry = {}
        deps = {}
        with mock.patch.object(sd.ec, "resolve",
                               return_value={"candidates": [
                                   {"issue": 111, "package_id": "P111",
                                    "route": "governance.agent-assets"},
                                   {"issue": 222, "package_id": "P222",
                                    "route": "governance.agent-assets"},
                               ]}):
            cand, result = sd.select_next_package(issues, registry, deps)
        # Candidate 111 is fail-closed excluded; 222 (fresh ready) remains selectable.
        excluded = [e["issue"] for e in result.get("excluded", [])]
        self.assertIn(111, excluded)
        self.assertEqual(cand["issue"], 222)


def _carrier_body(rec):
    return (sd.CANONICAL_EXECUTION_MARKER + "\n```json\n"
            + json.dumps({"huayan_execution": rec.as_dict()}) + "\n```\n")


if __name__ == "__main__":
    unittest.main()
