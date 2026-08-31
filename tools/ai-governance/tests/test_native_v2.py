from __future__ import annotations

import unittest
from datetime import datetime, timedelta, timezone
from unittest import mock

import native_v2 as nv
from agent_governance import work_control_v2 as wc

MAIN = "a" * 40
MOVED = "b" * 40
REVIEWED = "c" * 40


def control(issue=100, **overrides):
    data = dict(
        revision=1, work_goal_id=f"WG-{issue}", issue=issue,
        package_id=f"PKG-{issue}", state=wc.STATE_READY,
        dispatch_id=f"dispatch-{issue}", round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=issue,
        executor_profile="local-senior-dev", route="governance.agent-assets",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
        owner_gate="approved", planned_exit="completed", correction=None,
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def issue(ctl):
    body = (
        "Parent WBS: #1449\nProduct Stage: V0.0\nProduct Version: V0.0.0.0\n"
        "Work Type: AtomicTask\nOwner Gate: approved\n"
        "Execution Role: HR-DEV-01\nDeveloper Closure: Result v2 / waiting-review\n\n"
        + wc.render_work_control(ctl)
    )
    return {"number": ctl.issue, "state": "open", "body": body}


def claim(ctl, agent="agent-A", start=MAIN, claimed_at=None, lease_hours=1,
          claim_id=None):
    now = claimed_at or datetime.now(timezone.utc)
    return {
        "schema_version": 2,
        "claim_id": claim_id or f"claim-{ctl.issue}-{now.timestamp()}",
        "issue": ctl.issue,
        "package_id": ctl.package_id,
        "dispatch_id": ctl.dispatch_id,
        "agent_id": agent,
        "claimed_at": now.isoformat(),
        "lease_until": (now + timedelta(hours=lease_hours)).isoformat(),
        "round": ctl.round,
        "start_sha": start,
    }


def facts(ctl, *, claims=None, prs=None, branch=False, branch_name=None,
          branch_head=None, ancestry=True):
    name = branch_name or nv.canonical_branch(ctl.issue, ctl.route)
    return nv.CandidateFacts(
        admission=wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok"),
        dependency_facts_readable=True, dependencies_met=True,
        claim_facts_readable=True, claims=list(claims or []),
        result_facts_readable=True, results=[], pr_facts_readable=True,
        open_prs=list(prs or []), branch_facts_readable=True,
        branch_exists=branch, ancestry_facts_readable=True,
        ancestry_proven=ancestry, delivery_branch=name,
        delivery_branch_head=(branch_head if branch else None),
    )


class NativeV2ProductionPathTests(unittest.TestCase):
    def test_fresh_branch_policy(self):
        self.assertEqual("chore/12-task", nv.canonical_branch(12, "governance.agent-assets"))
        self.assertEqual("docs/13-task", nv.canonical_branch(13, "docs.formal"))
        self.assertEqual("feat/14-task", nv.canonical_branch(14, "code.cpp"))
        with self.assertRaises(nv.NativeV2Error):
            nv.canonical_branch(15, "unknown.route")

    def test_unique_inflight_pr_preserves_existing_delivery_branch(self):
        prs = [{"number": 2553, "branch": "chore/formal-2487", "base": "main",
                "head_sha": REVIEWED, "body": "Refs #2487"}]
        self.assertEqual("chore/formal-2487",
                         nv.resolve_delivery_branch(2487, "docs.formal", prs))

    def test_same_resolver_runs_pre_and_post_claim_before_selection(self):
        ctl = control()
        scene = issue(ctl)
        own = claim(ctl)
        pre = facts(ctl)
        post = facts(ctl, claims=[own])
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[], []]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{}, {}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MAIN]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[pre, post]), \
             mock.patch.object(nv, "publish_claim", return_value=own) as publish, \
             mock.patch.object(nv.wc, "resolve", wraps=nv.wc.resolve) as resolver:
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertEqual(2, resolver.call_count)
        publish.assert_called_once_with(ctl.issue, ctl, "agent-A", MAIN)
        self.assertEqual(ctl.issue, out["selected"]["issue"])
        self.assertEqual(MAIN, out["selected"]["claim"]["start_sha"])
        self.assertEqual("governance", out["selected"]["validation_profile"])

    def test_first_fresh_claim_remote_main_move_blocks_before_second_resolver(self):
        ctl = control()
        scene = issue(ctl)
        own = claim(ctl)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[], []]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{}, {}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MOVED]), \
             mock.patch.object(nv, "collect_candidate_facts", return_value=facts(ctl)), \
             mock.patch.object(nv, "publish_claim", return_value=own), \
             mock.patch.object(nv.wc, "resolve", wraps=nv.wc.resolve) as resolver:
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertEqual(1, resolver.call_count)
        self.assertTrue(any(d.get("code") == "STALE_BASE_AFTER_CLAIM"
                            for d in out["decisions"]))

    def test_same_dispatch_health_recovery_preserves_original_start_even_if_main_moved(self):
        ctl = control()
        scene = issue(ctl)
        now = datetime.now(timezone.utc)
        old = claim(ctl, start=MAIN, claimed_at=now - timedelta(hours=49), claim_id="old")
        recovery = claim(ctl, start=MAIN, claimed_at=now, claim_id="recovery")
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[], []]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{}, {}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MOVED, MOVED]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[
                 facts(ctl, claims=[old]), facts(ctl, claims=[old, recovery])]), \
             mock.patch.object(nv, "publish_claim", return_value=recovery) as publish:
            out = nv.select_execution("agent-A", "local-senior-dev")
        publish.assert_called_once_with(ctl.issue, ctl, "agent-A", MAIN)
        self.assertEqual(MAIN, out["selected"]["claim"]["start_sha"])

    def test_foreign_claim_is_task_local_and_next_candidate_executes(self):
        first = control(100, queue_order=1)
        second = control(101, queue_order=2)
        scenes = [issue(first), issue(second)]
        foreign = claim(first, agent="agent-B")
        own_second = claim(second)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[scenes, scenes]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[], []]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{}, {}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MAIN]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[
                 facts(first, claims=[foreign]), facts(second), facts(second, claims=[own_second])]), \
             mock.patch.object(nv, "publish_claim", return_value=own_second):
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertEqual(101, out["selected"]["issue"])
        self.assertTrue(any(d["issue"] == 100 and d["decision"] == wc.BLOCK
                            for d in out["decisions"]))

    def test_correction_first_claim_start_is_reviewed_head_not_main(self):
        branch = nv.canonical_branch(100, "governance.agent-assets")
        pr = {"number": 3000, "branch": branch, "base": "main",
              "head_sha": REVIEWED, "body": "Refs #100"}
        ctl = control(mode=wc.MODE_CORRECTION,
                      correction={"pr": 3000, "reviewed_head": REVIEWED,
                                  "instruction_ref": "review-1"})
        scene = issue(ctl)
        own = claim(ctl, start=REVIEWED)
        pre = facts(ctl, prs=[pr], branch=True, branch_head=REVIEWED)
        post = facts(ctl, claims=[own], prs=[pr], branch=True, branch_head=REVIEWED)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[pr], [pr]]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{branch: REVIEWED}, {branch: REVIEWED}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MOVED]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[pre, post]), \
             mock.patch.object(nv, "publish_claim", return_value=own) as publish:
            out = nv.select_execution("agent-A", "local-senior-dev")
        publish.assert_called_once_with(100, ctl, "agent-A", REVIEWED)
        self.assertEqual(wc.MODE_CORRECTION, out["selected"]["mode"])

    def test_resume_existing_delivery_first_v2_claim_anchors_live_branch_head(self):
        branch = "chore/legacy-100"
        pr = {"number": 2999, "branch": branch, "base": "main",
              "head_sha": REVIEWED, "body": "Refs #100"}
        ctl = control()
        scene = issue(ctl)
        own = claim(ctl, start=REVIEWED)
        pre = facts(ctl, prs=[pr], branch=True, branch_name=branch, branch_head=REVIEWED)
        post = facts(ctl, claims=[own], prs=[pr], branch=True,
                     branch_name=branch, branch_head=REVIEWED)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[pr], [pr]]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{branch: REVIEWED}, {branch: REVIEWED}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MOVED]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[pre, post]), \
             mock.patch.object(nv, "publish_claim", return_value=own) as publish:
            out = nv.select_execution("agent-A", "local-senior-dev")
        publish.assert_called_once_with(100, ctl, "agent-A", REVIEWED)
        self.assertEqual(branch, out["selected"]["canonical_branch"])
        self.assertEqual(wc.MODE_RESUME, out["selected"]["mode"])

    def test_shared_pr_snapshot_failure_is_session_global(self):
        ctl = control()
        with mock.patch.object(nv, "fetch_open_issues", return_value=[issue(ctl)]), \
             mock.patch.object(nv, "fetch_open_prs",
                               side_effect=nv.NativeV2Error("unreadable PR snapshot")):
            with self.assertRaises(nv.NativeV2Error):
                nv.select_execution("agent-A", "local-senior-dev")

    def test_queue_empty_is_clean_exit_and_has_no_legacy_fallback(self):
        with mock.patch.object(nv, "fetch_open_issues", return_value=[]), \
             mock.patch.object(nv, "fetch_open_prs", return_value=[]), \
             mock.patch.object(nv, "fetch_branches", return_value={}), \
             mock.patch.object(nv, "fetch_remote_main_sha", return_value=MAIN):
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertTrue(out["clean_exit"])
        self.assertEqual([], out["decisions"])


if __name__ == "__main__":
    unittest.main()
