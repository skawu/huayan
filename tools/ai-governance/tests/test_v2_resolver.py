"""V3 Control Plane v2 -- resolver v2 frozen evaluation + acceptance B replays (#2446).

Mechanically replays the 15 acceptance-B cases against the v2 resolver with
black-box LiveFacts.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as WC  # noqa: E402
from agent_governance import claim_v2 as CLAIM  # noqa: E402
from agent_governance import result_v2 as RV2  # noqa: E402
from agent_governance.resolver_v2 import (  # noqa: E402
    LiveFacts, resolve_v2, EXECUTE, WAIT, SKIP, BLOCK,
    MIGRATION_REQUIRED, DUAL_AUTHORITY, CONTROL_INVALID, ADMISSION,
    PR_BINDING, RESULT as RESULT_CODE, RESULT_CONFLICT, CORRECTION_BINDING,
    HEAD_PROVENANCE, OWNER_COMPLETED_PENDING_CLOSURE, UNKNOWN,
)


def _ctrl(**overrides):
    p = {
        "schema_version": 2, "work_goal_id": "WG-1", "issue": 1,
        "package_id": "PKG-1", "state": "ready", "dispatch_id": "D-1",
        "round": 1, "max_rounds": 2, "mode": "fresh", "priority": "P0",
        "queue_order": 1, "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim", "owner_gate": "approved",
        "planned_exit": "completed", "correction": None, "revision": 1,
    }
    p.update(overrides)
    return WC.ControlClassification(state="VALID", payload=p,
                                    fingerprint=WC.fingerprint(p))


def _claim(dispatch="D-1", agent="agent-a", lease="2099-01-01",
           start="a" * 40, **over):
    d = {"schema_version": 2, "claim_id": "c", "issue": 1, "package_id": "PKG-1",
         "dispatch_id": dispatch, "agent_id": agent,
         "claimed_at": "2026-08-29T00:00:00+00:00", "lease_until": lease,
         "round": 1, "start_sha": start}
    d.update(over)
    return CLAIM.ClaimRecord(**d, body_fingerprint="x")


def _result(status="waiting-review", dispatch="D-1", pr=10, head="a" * 40,
            **over):
    d = {"schema_version": 2, "result_id": "r", "issue": 1, "work_goal_id": "WG-1",
         "package_id": "PKG-1", "dispatch_id": dispatch, "status": status,
         "active_pr": pr, "head_sha": head, "summary": "s", "evidence": "e"}
    d.update(over)
    fp = d.pop("body_fingerprint", "x")
    return RV2.ResultRecord(**d, body_fingerprint=fp)


def _facts(**overrides):
    f = LiveFacts(
        issue_open=True, control=_ctrl(), dual_authority=False,
        legacy_present=False, admission_pass=True,
        canonical_branch="chore/agent-assets-1", branch_exists=False,
        open_prs=[], claims=[], results=[], agent_id="agent-a",
        live_head=None, now_iso="2026-08-29T12:00:00+00:00")
    for k, v in overrides.items():
        setattr(f, k, v)
    return f


class AcceptanceBResolverTest(unittest.TestCase):
    # 1. CLOSED Issue + stale v1 ready/local branch => SKIP.
    def test_closed_issue_skips(self):
        res = resolve_v2(_facts(issue_open=False, legacy_present=True))
        self.assertEqual(res.decision, SKIP)

    # 2. legacy-only => migration-required/BLOCK, never EXECUTE.
    def test_legacy_only_migration_required(self):
        res = resolve_v2(_facts(control=WC.ControlClassification(state="ABSENT"),
                                legacy_present=True))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, MIGRATION_REQUIRED)

    # 3. executable v1 + valid v2 dual authority => BLOCK.
    def test_dual_authority_blocks(self):
        res = resolve_v2(_facts(dual_authority=True))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, DUAL_AUTHORITY)

    # 4. malformed/duplicate v2 Control => BLOCK.
    def test_malformed_control_blocks(self):
        for bad in ("PRESENT_INVALID", "DUPLICATE"):
            ctrl = WC.ControlClassification(state=bad, error="x")
            res = resolve_v2(_facts(control=ctrl))
            self.assertEqual(res.decision, BLOCK)
            self.assertEqual(res.code, CONTROL_INVALID)

    # 5. Admission false/drift => BLOCK.
    def test_admission_false_blocks(self):
        res = resolve_v2(_facts(admission_pass=False))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, ADMISSION)
        res2 = resolve_v2(_facts(admission_pass=None))
        self.assertEqual(res2.decision, BLOCK)

    # 6. duplicate/wrong-base PR => BLOCK.
    def test_duplicate_pr_blocks(self):
        res = resolve_v2(_facts(open_prs=[
            {"number": 1, "head_sha": "a" * 40, "base": "main"},
            {"number": 2, "head_sha": "b" * 40, "base": "main"}]))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, PR_BINDING)

    def test_wrong_base_pr_blocks(self):
        res = resolve_v2(_facts(open_prs=[
            {"number": 1, "head_sha": "a" * 40, "base": "feature-x"}]))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, PR_BINDING)

    # 7. foreign live Claim => SKIP.
    def test_foreign_claim_skips(self):
        res = resolve_v2(_facts(claims=[_claim(agent="agent-other")]))
        self.assertEqual(res.decision, SKIP)

    # 8. stale previous-dispatch Result ignored.
    def test_stale_dispatch_result_ignored(self):
        res = resolve_v2(_facts(results=[_result(dispatch="D-OLD")]))
        self.assertEqual(res.decision, EXECUTE)

    # 9. conflicting current-dispatch Results => BLOCK.
    def test_conflicting_results_block(self):
        r1 = _result(status="waiting-review")
        r2 = _result(status="blocked", result_id="r2",
                     body_fingerprint="f2")
        res = resolve_v2(_facts(results=[r1, r2]))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, RESULT_CONFLICT)

    # 10. fresh crash + reclaim with valid ancestry => EXECUTE(resume).
    def test_reclaim_valid_ancestry_execute(self):
        res = resolve_v2(_facts(claims=[_claim(lease="2026-08-29T01:00:00+00:00")],
                                live_head="b" * 40,
                                head_ancestors={("b" * 40): ["a" * 40]}))
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "resume")

    # 11. force-rewritten / non-ancestor head => BLOCK.
    def test_non_ancestor_head_blocks(self):
        res = resolve_v2(_facts(claims=[_claim()], live_head="c" * 40,
                                head_ancestors={("c" * 40): ["b" * 40]}))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, HEAD_PROVENANCE)

    # 12. correction first claim exact reviewed head => EXECUTE(correction).
    def test_correction_exact_binding_execute(self):
        ctrl = _ctrl(mode="correction", correction={
            "pr": 10, "reviewed_head": "a" * 40, "instruction_ref": "rev-1"})
        res = resolve_v2(_facts(control=ctrl, branch_exists=True,
                                open_prs=[{"number": 10, "head_sha": "a" * 40,
                                           "base": "main"}]))
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "correction")

    # 13. stale correction head => BLOCK.
    def test_stale_correction_head_blocks(self):
        ctrl = _ctrl(mode="correction", correction={
            "pr": 10, "reviewed_head": "a" * 40, "instruction_ref": "rev-1"})
        res = resolve_v2(_facts(control=ctrl, branch_exists=True,
                                open_prs=[{"number": 10, "head_sha": "b" * 40,
                                           "base": "main"}]))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, CORRECTION_BINDING)

    # 14. waiting-review Result exact live PR/head => WAIT(review).
    def test_waiting_review_exact_wait(self):
        res = resolve_v2(_facts(branch_exists=True, open_prs=[
            {"number": 10, "head_sha": "a" * 40, "base": "main"}],
            results=[_result(status="waiting-review", pr=10, head="a" * 40)]))
        self.assertEqual(res.decision, WAIT)
        self.assertTrue(res.reason.startswith("review"))

    def test_waiting_review_mismatched_pr_head_blocks(self):
        res = resolve_v2(_facts(branch_exists=True, open_prs=[
            {"number": 10, "head_sha": "b" * 40, "base": "main"}],
            results=[_result(status="waiting-review", pr=10, head="a" * 40)]))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, PR_BINDING)

    # 15. Control completed while Issue open pending closure => SKIP.
    def test_completed_pending_closure_skips(self):
        ctrl = _ctrl(state="completed")
        res = resolve_v2(_facts(control=ctrl))
        self.assertEqual(res.decision, SKIP)
        self.assertEqual(res.code, OWNER_COMPLETED_PENDING_CLOSURE)


class FrozenOrderTests(unittest.TestCase):
    def test_fresh_execute(self):
        res = resolve_v2(_facts())
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "fresh")

    def test_own_claim_resume(self):
        res = resolve_v2(_facts(claims=[_claim()]))
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "resume")

    def test_one_pr_no_terminal_result_resume(self):
        res = resolve_v2(_facts(branch_exists=True, open_prs=[
            {"number": 10, "head_sha": "a" * 40, "base": "main"}],
            claims=[_claim()]))
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "resume")

    def test_control_not_ready_skips(self):
        for state in ("defined", "blocked", "needs-decision", "cancelled",
                      "superseded"):
            res = resolve_v2(_facts(control=_ctrl(state=state)))
            self.assertEqual(res.decision, SKIP, msg=state)

    def test_unknown_mode_blocks(self):
        ctrl = WC.ControlClassification(state="VALID", payload=_ctrl(
            mode="mystery").payload, fingerprint="x")
        res = resolve_v2(_facts(control=ctrl))
        self.assertEqual(res.decision, BLOCK)
        self.assertEqual(res.code, UNKNOWN)

    def test_no_fallthrough(self):
        # Every decision is exactly one of the four top-level classes.
        cases = [
            _facts(issue_open=False),
            _facts(control=WC.ControlClassification(state="ABSENT"),
                   legacy_present=True),
            _facts(admission_pass=False),
            _facts(),
        ]
        for f in cases:
            res = resolve_v2(f)
            self.assertIn(res.decision, (EXECUTE, WAIT, SKIP, BLOCK))


if __name__ == "__main__":
    unittest.main()
