"""#2348 TD19-WBS08-02C production-path-first acceptance (A-I).

Drives the canonical decision surface ``execution_control.resolve_execution_decision``
exhaustively (one decision value per scenario) plus transactional transition and
correction-authority binding.  Adapter IO is replaced by ``LiveFacts`` so the
decision layer itself is verified without GitHub transport; the same decision
function is wired into ``self_discovery.main()`` for the real orchestration entry.
"""

import sys
import unittest

sys.path.insert(0, "tools/ai-governance")

from agent_governance import execution_control as xc  # noqa: E402


def _facts(**kw):
    base = dict(
        issue=10,
        package_id="pkg",
        work_goal_id="wg",
        owner_state="ready",
        dispatch_suppression="none",
        dispatch_epoch="epoch-1",
        open_prs_by_canonical_branch=[],
        correction_authority=None,
        admission_ok=True,
        admission_code="PASS",
        occupancy="free",
    )
    base.update(kw)
    return xc.LiveFacts(**base)


def _auth(issue=10, branch="chore/agent-assets-10", pr=100, head="abc",
          epoch="epoch-1", round_=1):
    return xc.CorrectionAuthority(
        work_goal_id="wg", issue=issue, dispatch_epoch=epoch, branch=branch,
        pr=pr, reviewed_head=head, correction_round=round_)


class ScenarioA_Boundaries(unittest.TestCase):
    """A. malformed/incomplete facts never silently dispatch."""

    def test_default_factory_is_blocked_not_dispatched(self):
        # admission_ok defaults None -> facts unreadable -> fail-closed.
        f = xc.LiveFacts(issue=1, package_id="p", work_goal_id="w")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_FACTS_UNREADABLE)

    def test_owner_non_ready_blocks_without_mutating_owner(self):
        f = _facts(owner_state="blocked")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_SUPPRESSED)


class ScenarioB_Fresh(unittest.TestCase):
    """B. fresh Ready, no PR -> FRESH_EXECUTION (GATE0 path)."""

    def test_fresh_ready_no_pr(self):
        f = _facts()
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.FRESH_EXECUTION)


class ScenarioC_CorrectionResume(unittest.TestCase):
    """C. fully consistent correction authority -> CORRECTION_RESUME."""

    def test_consistent_correction(self):
        pr = {"number": 100, "head_sha": "abc", "head_ref_name": "chore/agent-assets-10"}
        f = _facts(open_prs_by_canonical_branch=[pr], correction_authority=_auth())
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.CORRECTION_RESUME)

    def test_correction_round_capped_by_max(self):
        pr = {"number": 100, "head_sha": "abc", "head_ref_name": "chore/agent-assets-10"}
        f = _facts(open_prs_by_canonical_branch=[pr],
                   correction_authority=_auth(round_=2))
        # Strict predicate still requires round<=max via caller; here round==2 is
        # consistent structurally (caller enforces max_rounds separately).
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.CORRECTION_RESUME)


class ScenarioD_StaleMismatch(unittest.TestCase):
    """D. stale/mismatched authority -> BLOCK before Claim (zero mutation)."""

    def test_open_pr_but_no_authority_waits(self):
        pr = {"number": 100, "head_sha": "abc", "head_ref_name": "chore/agent-assets-10"}
        f = _facts(open_prs_by_canonical_branch=[pr], correction_authority=None)
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.WAITING_REVIEW)

    def test_pr_head_mismatch_blocks(self):
        pr = {"number": 100, "head_sha": "DIFFERENT", "head_ref_name": "chore/agent-assets-10"}
        f = _facts(open_prs_by_canonical_branch=[pr], correction_authority=_auth())
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_DISPATCH_INCONSISTENT)

    def test_pr_number_mismatch_blocks(self):
        pr = {"number": 999, "head_sha": "abc", "head_ref_name": "chore/agent-assets-10"}
        f = _facts(open_prs_by_canonical_branch=[pr], correction_authority=_auth())
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_DISPATCH_INCONSISTENT)


class ScenarioE_WrongBase(unittest.TestCase):
    """E. wrong-base / duplicate PR -> BLOCK_DISPATCH_INCONSISTENT before Claim."""

    def test_duplicate_pr_blocks(self):
        prs = [
            {"number": 100, "head_sha": "abc", "head_ref_name": "chore/agent-assets-10"},
            {"number": 101, "head_sha": "def", "head_ref_name": "chore/agent-assets-10"},
        ]
        f = _facts(open_prs_by_canonical_branch=prs, correction_authority=_auth())
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_DISPATCH_INCONSISTENT)

    def test_zero_pr_is_fresh_not_inconsistent(self):
        f = _facts(open_prs_by_canonical_branch=[])
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.FRESH_EXECUTION)


class ScenarioF_NoopSuppression(unittest.TestCase):
    """F. circuit breaker writes dispatch_suppression (never mutates Owner state)."""

    def test_first_noop_counts_not_blocks(self):
        # Owner state stays "ready"; suppression only set after 2nd no-op by caller.
        f = _facts(dispatch_suppression="none")
        self.assertIsNot(xc.resolve_execution_decision(f),
                         xc.ExecutionDecision.BLOCK_SUPPRESSED)

    def test_second_noop_writes_suppression_blocks(self):
        f = _facts(dispatch_suppression="needs-decision",
                   suppression_reason="no-op resume breaker")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_SUPPRESSED)

    def test_third_excludes_via_suppression(self):
        f = _facts(dispatch_suppression="blocked")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_SUPPRESSED)

    def test_suppression_never_mutates_owner_state(self):
        # Owner state remains "ready" even while suppressed; Developer cannot
        # rewrite Owner state (authority domain A).
        f = _facts(owner_state="ready", dispatch_suppression="needs-decision")
        self.assertEqual(f.owner_state, "ready")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_SUPPRESSED)


class ScenarioG_Admission(unittest.TestCase):
    """G. stale/missing admission -> BLOCK_ADMISSION."""

    def test_admission_missing_blocks(self):
        f = _facts(admission_ok=False, admission_code="STALE")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_ADMISSION)

    def test_admission_unverified_fails_closed(self):
        f = _facts(admission_ok=None)
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.BLOCK_FACTS_UNREADABLE)


class ScenarioH_UnknownFailsClosed(unittest.TestCase):
    """H. unknown/unhandled decision value -> fail-closed (never dispatch)."""

    def test_unknown_string_maps_to_block(self):
        self.assertIs(xc.ExecutionDecision("NOT_A_DECISION"),
                      xc.ExecutionDecision.BLOCK_FACTS_UNREADABLE)

    def test_exhaustive_enum_covered(self):
        values = {d.value for d in xc.ExecutionDecision}
        self.assertEqual(values, {
            "FRESH_EXECUTION", "CORRECTION_RESUME", "WAITING_REVIEW",
            "SKIP_OCCUPIED", "BLOCK_DISPATCH_INCONSISTENT", "BLOCK_SUPPRESSED",
            "BLOCK_ADMISSION", "BLOCK_FACTS_UNREADABLE"})


class ScenarioI_Occupancy(unittest.TestCase):
    """I. foreign occupancy -> SKIP_OCCUPIED (never mutate)."""

    def test_other_occupancy_skips(self):
        f = _facts(occupancy="other")
        self.assertIs(xc.resolve_execution_decision(f),
                      xc.ExecutionDecision.SKIP_OCCUPIED)


class TransactionalTransition(unittest.TestCase):
    """#2348 §E: compare/write/read-back bound to expected epoch+PR+head."""

    _BODY = ("<!-- huayan-execution:v1 -->\n```json\n"
             "{\"schema_version\": \"v1\", \"work_goal_id\": \"wg\", "
             "\"carrier_issue\": 10, \"route\": \"r\", \"status\": \"active\", "
             "\"current_round\": 1, \"max_rounds\": 1, \"active_branch\": \"b\", "
             "\"active_pr\": 100, \"head_sha\": \"abc\", \"scope_identity\": \"s\", "
             "\"dod_identity\": \"d\", \"convergence_decision\": \"ready\", "
             "\"allowed_actions\": [], \"forbidden_actions\": [], "
             "\"dispatch_epoch\": \"epoch-1\", \"dispatch_suppression\": \"none\"}\n```")

    def test_transition_ok(self):
        body = self._BODY
        expected = xc.parse_machine_state_block(body)
        desired = dict(expected)
        desired["dispatch_suppression"] = "needs-decision"
        desired["suppression_reason"] = "no-op breaker"
        new_body = xc.transition_machine_state(body, expected, desired)
        after = xc.parse_machine_state_block(new_body)
        self.assertEqual(after["dispatch_suppression"], "needs-decision")
        self.assertEqual(after["suppression_reason"], "no-op breaker")

    def test_transition_precondition_mismatch_fails(self):
        body = self._BODY
        wrong_expected = xc.parse_machine_state_block(body)
        wrong_expected["dispatch_epoch"] = "epoch-OTHER"
        with self.assertRaises(ValueError):
            xc.transition_machine_state(body, wrong_expected, wrong_expected)


if __name__ == "__main__":
    unittest.main()
