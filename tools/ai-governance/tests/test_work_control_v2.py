from __future__ import annotations

import unittest
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone

from agent_governance import work_control_v2 as wc

BRANCH = "chore/task-2552"


@dataclass
class Facts:
    item_count: int = 1
    work_type: str = "AtomicTask"
    product_stage: str = "V0.0"
    product_version: str = "V0.0.0.0"
    parent_issue: int = 1449
    parent_item_count: int = 1
    github_parent_number: int = 1449


def control(**overrides):
    data = dict(
        issue=2552,
        work_goal_id="V3-NATIVE-V2-HARD-CUTOVER-01",
        package_id="V3-NATIVE-V2-HARD-CUTOVER",
        dispatch_id="dispatch-1",
        state=wc.STATE_READY,
        mode=wc.MODE_FRESH,
        revision=1,
        round=1,
        owner_gate="approved",
        priority="P0",
        queue_order=10,
        route="governance.agent-assets",
        executor_profile="local-senior-dev",
        ready_epoch="epoch-1",
        ordered_children=[2552],
        dependencies={"issues": [2549], "prs": []},
        base_policy="remote-main-at-claim",
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def admission(ok=True):
    return wc.StructuralAdmissionResult(ok, wc.GATE_ST_OK if ok else wc.GATE_ST_PARENT,
                                        "ok" if ok else "bad parent")


def claim(agent="agent-A", **overrides):
    now = datetime.now(timezone.utc)
    value = {
        "claim_id": "c1",
        "issue": 2552,
        "package_id": "V3-NATIVE-V2-HARD-CUTOVER",
        "dispatch_id": "dispatch-1",
        "agent_id": agent,
        "claimed_at": now.isoformat(),
        "lease_until": (now + timedelta(hours=1)).isoformat(),
        "round": 1,
        "start_sha": "a" * 40,
    }
    value.update(overrides)
    return value


def result(head="b" * 40, **overrides):
    value = {
        "result_id": "r1",
        "issue": 2552,
        "work_goal_id": "V3-NATIVE-V2-HARD-CUTOVER-01",
        "package_id": "V3-NATIVE-V2-HARD-CUTOVER",
        "dispatch_id": "dispatch-1",
        "status": "waiting-review",
        "active_pr": 3000,
        "head_sha": head,
        "round": 1,
    }
    value.update(overrides)
    return value


def resolver_input(**overrides):
    data = dict(
        control=control(),
        control_code=wc.WC2_OK,
        control_diagnosis="",
        admission=admission(),
        dependency_facts_readable=True,
        dependencies_met=True,
        claim_facts_readable=True,
        claims=[],
        result_facts_readable=True,
        results=[],
        pr_facts_readable=True,
        open_prs=[],
        branch_facts_readable=True,
        canonical_branch_exists=False,
        ancestry_facts_readable=True,
        ancestry_proven=True,
        canonical_branch=BRANCH,
        agent_id="agent-A",
        profile="local-senior-dev",
    )
    data.update(overrides)
    return wc.ResolverInput(**data)


class WorkControlV2Tests(unittest.TestCase):
    def test_round_trip_exact_one_control(self):
        src = control()
        parsed, code, diag = wc.parse_work_control(wc.render_work_control(src))
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(src, parsed)

    def test_duplicate_control_blocks(self):
        block = wc.render_work_control(control())
        parsed, code, _ = wc.parse_work_control(block + "\n" + block)
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_DUPLICATE, code)

    def test_malformed_control_blocks(self):
        parsed, code, _ = wc.parse_work_control(wc.V2_MARKER + "\n```json\n{}\n```")
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_MALFORMED, code)

    def test_structural_admission_pass(self):
        expected = dict(work_type="AtomicTask", product_stage="V0.0",
                        product_version="V0.0.0.0", parent_wbs_number=1449,
                        owner_gate="approved")
        self.assertTrue(wc.structural_admission(expected, Facts()).ok)

    def test_structural_admission_requires_native_parent(self):
        expected = dict(work_type="AtomicTask", product_stage="V0.0",
                        product_version="V0.0.0.0", parent_wbs_number=1449,
                        owner_gate="approved")
        value = wc.structural_admission(expected, Facts(github_parent_number=999))
        self.assertFalse(value.ok)
        self.assertEqual(wc.GATE_ST_PARENT, value.code)

    def test_queue_is_priority_then_order_then_issue(self):
        ordered = wc.native_queue([
            {"issue": 3, "priority": "P1", "queue_order": 1},
            {"issue": 2, "priority": "P0", "queue_order": 2},
            {"issue": 1, "priority": "P0", "queue_order": 1},
        ])
        self.assertEqual([1, 2, 3], [x["issue"] for x in ordered])

    def test_fresh_execute(self):
        value = wc.resolve(resolver_input())
        self.assertEqual((wc.EXECUTE, wc.MODE_FRESH), (value.kind, value.mode))

    def test_unreadable_dependency_blocks_not_false(self):
        value = wc.resolve(resolver_input(dependency_facts_readable=False,
                                          dependencies_met=None))
        self.assertEqual((wc.BLOCK, wc.B_FACTS_UNREADABLE), (value.kind, value.code))

    def test_unmet_dependency_skips_candidate(self):
        value = wc.resolve(resolver_input(dependencies_met=False))
        self.assertEqual((wc.SKIP, wc.S_DEPENDENCIES), (value.kind, value.code))

    def test_unreadable_pr_inventory_blocks_not_empty(self):
        value = wc.resolve(resolver_input(pr_facts_readable=False))
        self.assertEqual((wc.BLOCK, wc.B_FACTS_UNREADABLE), (value.kind, value.code))

    def test_foreign_active_claim_blocks_task(self):
        value = wc.resolve(resolver_input(claims=[claim("agent-B")]))
        self.assertEqual(wc.B_CLAIM_FOREIGN, value.code)

    def test_claim_identity_mismatch_blocks(self):
        value = wc.resolve(resolver_input(claims=[claim(issue=999)]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_claim_start_sha_must_be_exact(self):
        value = wc.resolve(resolver_input(claims=[claim(start_sha="pending")]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_conflicting_duplicate_claim_id_blocks(self):
        base = claim()
        other = dict(base, start_sha="b" * 40)
        value = wc.resolve(resolver_input(claims=[base, other]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_waiting_review_requires_exact_live_pr_head(self):
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(open_prs=prs, results=[result()],
                                          canonical_branch_exists=True))
        self.assertEqual((wc.WAIT, wc.W_REVIEW), (value.kind, value.wait_kind))

    def test_result_identity_mismatch_blocks(self):
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(open_prs=prs, results=[result(work_goal_id="wrong")],
                                          canonical_branch_exists=True))
        self.assertEqual(wc.B_RESULT_CONFLICT, value.code)

    def test_stale_result_head_blocks(self):
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(open_prs=prs, results=[result("c" * 40)],
                                          canonical_branch_exists=True))
        self.assertEqual(wc.B_STALE_RESULT, value.code)

    def test_resume_requires_readable_positive_ancestry(self):
        value = wc.resolve(resolver_input(canonical_branch_exists=True,
                                          ancestry_facts_readable=False,
                                          ancestry_proven=None))
        self.assertEqual(wc.B_FACTS_UNREADABLE, value.code)
        value = wc.resolve(resolver_input(canonical_branch_exists=True,
                                          ancestry_proven=False))
        self.assertEqual(wc.B_NON_ANCESTOR_RESUME, value.code)

    def test_correction_requires_same_pr_and_reviewed_head(self):
        ctl = control(mode=wc.MODE_CORRECTION,
                      correction={"pr": 3000, "reviewed_head": "d" * 40,
                                  "instruction_ref": "review-1"})
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "d" * 40}]
        value = wc.resolve(resolver_input(control=ctl, open_prs=prs,
                                          canonical_branch_exists=True))
        self.assertEqual((wc.EXECUTE, wc.MODE_CORRECTION), (value.kind, value.mode))
        prs[0]["head_sha"] = "e" * 40
        value = wc.resolve(resolver_input(control=ctl, open_prs=prs,
                                          canonical_branch_exists=True))
        self.assertEqual(wc.B_STALE_CORRECTION, value.code)

    def test_noncanonical_or_wrong_base_pr_blocks(self):
        other = [{"number": 1, "branch": "other", "base": "main", "head_sha": "a" * 40}]
        self.assertEqual(wc.B_DUPLICATE_PR, wc.resolve(resolver_input(open_prs=other)).code)
        wrong = [{"number": 1, "branch": BRANCH, "base": "release", "head_sha": "a" * 40}]
        self.assertEqual(wc.B_WRONG_BASE_PR, wc.resolve(resolver_input(open_prs=wrong)).code)


if __name__ == "__main__":
    unittest.main()
