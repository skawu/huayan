from __future__ import annotations

import json
import unittest
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone

from agent_governance import work_control_v2 as wc

BRANCH = "chore/2552-task"
NOW = datetime(2026, 8, 31, 0, 0, tzinfo=timezone.utc)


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
        revision=1,
        work_goal_id="V3-NATIVE-V2-HARD-CUTOVER-01",
        issue=2552,
        package_id="V3-NATIVE-V2-HARD-CUTOVER",
        state=wc.STATE_READY,
        dispatch_id="dispatch-1",
        round=1,
        max_rounds=2,
        mode=wc.MODE_FRESH,
        priority="P0",
        queue_order=10,
        executor_profile="local-senior-dev",
        route="governance.agent-assets",
        dependencies={"issues": [2549], "prs": []},
        base_policy="remote-main-at-claim",
        owner_gate="approved",
        planned_exit="completed",
        correction=None,
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def admission(ok=True):
    return wc.StructuralAdmissionResult(ok, wc.GATE_ST_OK if ok else wc.GATE_ST_PARENT,
                                        "ok" if ok else "bad parent")


def claim(agent="agent-A", claimed_at=None, dispatch="dispatch-1", **overrides):
    start = claimed_at or NOW
    value = {
        "schema_version": 2,
        "claim_id": f"c-{dispatch}-{start.timestamp()}",
        "issue": 2552,
        "package_id": "V3-NATIVE-V2-HARD-CUTOVER",
        "dispatch_id": dispatch,
        "agent_id": agent,
        "claimed_at": start.isoformat(),
        "lease_until": (start + timedelta(hours=2)).isoformat(),
        "round": 1,
        "start_sha": "a" * 40,
    }
    value.update(overrides)
    return value


def result(head="b" * 40, **overrides):
    value = {
        "schema_version": 2,
        "result_id": "r1",
        "issue": 2552,
        "work_goal_id": "V3-NATIVE-V2-HARD-CUTOVER-01",
        "package_id": "V3-NATIVE-V2-HARD-CUTOVER",
        "dispatch_id": "dispatch-1",
        "status": "waiting-review",
        "active_pr": 3000,
        "head_sha": head,
        "round": 1,
        "agent_id": "agent-A",
        "evidence": {"validation": "PASS"},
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
        default_branch="main",
        profile="local-senior-dev",
    )
    data.update(overrides)
    return wc.ResolverInput(**data)


class WorkControlV2Tests(unittest.TestCase):
    def test_round_trip_has_exact_frozen_19_field_surface(self):
        src = control()
        rendered = wc.render_work_control(src)
        wrapper = json.loads(rendered.split("```json\n", 1)[1].rsplit("\n```", 1)[0])
        self.assertEqual(wc.WORK_CONTROL_FIELDS, set(wrapper["huayan_work_control"]))
        parsed, code, diag = wc.parse_work_control(rendered)
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(src, parsed)

    def test_extra_or_legacy_authority_field_blocks(self):
        raw = control().as_dict()
        raw["ready_epoch"] = "legacy"
        body = wc.V2_MARKER + "\n```json\n" + json.dumps({"huayan_work_control": raw}) + "\n```"
        parsed, code, _ = wc.parse_work_control(body)
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_MALFORMED, code)

    def test_duplicate_control_blocks(self):
        block = wc.render_work_control(control())
        parsed, code, _ = wc.parse_work_control(block + "\n" + block)
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_DUPLICATE, code)

    def test_round_must_not_exceed_max_rounds(self):
        raw = control(round=3, max_rounds=2).as_dict()
        body = wc.V2_MARKER + "\n```json\n" + json.dumps({"huayan_work_control": raw}) + "\n```"
        self.assertEqual(wc.WC2_MALFORMED, wc.parse_work_control(body)[1])

    def test_correction_contract_is_exact(self):
        ctl = control(mode=wc.MODE_CORRECTION,
                      correction={"pr": 3000, "reviewed_head": "d" * 40,
                                  "instruction_ref": "review-1"})
        self.assertEqual(wc.WC2_OK, wc.parse_work_control(wc.render_work_control(ctl))[1])
        bad = control(mode=wc.MODE_CORRECTION, correction={"pr": 3000})
        self.assertEqual(wc.WC2_MALFORMED,
                         wc.parse_work_control(wc.render_work_control(bad))[1])

    def test_structural_admission_pass_and_parent_drift_block(self):
        expected = dict(work_type="AtomicTask", product_stage="V0.0",
                        product_version="V0.0.0.0", parent_wbs_number=1449,
                        owner_gate="approved")
        self.assertTrue(wc.structural_admission(expected, Facts()).ok)
        value = wc.structural_admission(expected, Facts(github_parent_number=999))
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

    def test_missing_default_branch_profile_blocks(self):
        value = wc.resolve(resolver_input(default_branch=None))
        self.assertEqual((wc.BLOCK, wc.B_FACTS_UNREADABLE), (value.kind, value.code))

    def test_unreadable_or_unmet_dependency(self):
        value = wc.resolve(resolver_input(dependency_facts_readable=False,
                                          dependencies_met=None))
        self.assertEqual((wc.BLOCK, wc.B_FACTS_UNREADABLE), (value.kind, value.code))
        value = wc.resolve(resolver_input(dependencies_met=False))
        self.assertEqual((wc.SKIP, wc.S_DEPENDENCIES), (value.kind, value.code))

    def test_unreadable_pr_inventory_blocks_not_empty(self):
        value = wc.resolve(resolver_input(pr_facts_readable=False))
        self.assertEqual((wc.BLOCK, wc.B_FACTS_UNREADABLE), (value.kind, value.code))

    def test_foreign_active_claim_blocks_task(self):
        value = wc.resolve(resolver_input(claims=[claim("agent-B")]))
        self.assertEqual(wc.B_CLAIM_FOREIGN, value.code)

    def test_claim_identity_and_exact_start_sha(self):
        value = wc.resolve(resolver_input(claims=[claim(issue=999)]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)
        value = wc.resolve(resolver_input(claims=[claim(start_sha="pending")]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_claim_remote_main_sha_alias_is_forbidden(self):
        value = wc.resolve(resolver_input(claims=[claim(remote_main_sha="a" * 40)]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_health_epoch0_lease_recovery_keeps_same_dispatch_start(self):
        first = claim(claimed_at=NOW - timedelta(hours=4), lease_until=(NOW - timedelta(hours=2)).isoformat())
        health = wc.claim_health_status([first], "dispatch-1", now=NOW)
        self.assertEqual(0, health.timeout_count)
        self.assertTrue(health.recovery_allowed)
        self.assertEqual("a" * 40, health.original_start_sha)

    def test_first_48h_expiry_allows_one_same_dispatch_recovery(self):
        first = claim(claimed_at=NOW - timedelta(hours=49))
        health = wc.claim_health_status([first], "dispatch-1", now=NOW)
        self.assertEqual(1, health.timeout_count)
        self.assertTrue(health.recovery_allowed)
        recovery = claim(claimed_at=NOW - timedelta(minutes=30), agent="agent-B")
        health = wc.claim_health_status([first, recovery], "dispatch-1", now=NOW)
        self.assertEqual(1, health.timeout_count)
        self.assertEqual("agent-B", health.winner["agent_id"])

    def test_second_48h_expiry_waits_for_owner_and_forbids_third_recovery(self):
        first = claim(claimed_at=NOW - timedelta(hours=100))
        recovery = claim(claimed_at=NOW - timedelta(hours=49), claim_id="recovery")
        health = wc.claim_health_status([first, recovery], "dispatch-1", now=NOW)
        self.assertEqual(2, health.timeout_count)
        self.assertFalse(health.recovery_allowed)
        value = wc.resolve(resolver_input(claims=[first, recovery]))
        self.assertEqual((wc.WAIT, wc.W_OWNER_ACTION, wc.B_TASK_HEALTH),
                         (value.kind, value.wait_kind, value.code))

    def test_waiting_review_result_dominates_second_health_timeout(self):
        first = claim(claimed_at=NOW - timedelta(hours=100))
        recovery = claim(claimed_at=NOW - timedelta(hours=49), claim_id="recovery")
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(
            claims=[first, recovery],
            open_prs=prs,
            results=[result()],
            canonical_branch_exists=True,
        ))
        self.assertEqual((wc.WAIT, wc.W_REVIEW), (value.kind, value.wait_kind))

    def test_same_dispatch_start_sha_drift_blocks(self):
        first = claim(claimed_at=NOW - timedelta(hours=49))
        recovery = claim(claimed_at=NOW - timedelta(minutes=10),
                         claim_id="recovery", start_sha="b" * 40)
        value = wc.resolve(resolver_input(claims=[first, recovery]))
        self.assertEqual(wc.B_CLAIM_CONFLICT, value.code)

    def test_waiting_review_requires_exact_live_pr_head(self):
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(open_prs=prs, results=[result()],
                                          canonical_branch_exists=True))
        self.assertEqual((wc.WAIT, wc.W_REVIEW), (value.kind, value.wait_kind))

    def test_result_identity_or_evidence_conflict_blocks(self):
        prs = [{"number": 3000, "branch": BRANCH, "base": "main", "head_sha": "b" * 40}]
        value = wc.resolve(resolver_input(open_prs=prs,
                                          results=[result(work_goal_id="wrong")],
                                          canonical_branch_exists=True))
        self.assertEqual(wc.B_RESULT_CONFLICT, value.code)
        value = wc.resolve(resolver_input(open_prs=prs,
                                          results=[result(evidence={})],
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
