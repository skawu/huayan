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
        issue=issue,
        work_goal_id=f"WG-{issue}",
        package_id=f"PKG-{issue}",
        dispatch_id=f"dispatch-{issue}",
        state=wc.STATE_READY,
        mode=wc.MODE_FRESH,
        revision=1,
        round=1,
        owner_gate="approved",
        priority="P0",
        queue_order=issue,
        route="governance.agent-assets",
        executor_profile="local-senior-dev",
        ready_epoch=f"epoch-{issue}",
        ordered_children=[issue],
        dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim",
    )
    data.update(overrides)
    return wc.WorkControlV2(**data)


def issue(ctl):
    body = (
        "Parent WBS: #1449\n"
        "Product Stage: V0.0\n"
        "Product Version: V0.0.0.0\n"
        "Work Type: AtomicTask\n"
        "Owner Gate: approved\n\n"
        + wc.render_work_control(ctl)
    )
    return {"number": ctl.issue, "state": "open", "body": body}


def claim(ctl, agent="agent-A", start=MAIN):
    now = datetime.now(timezone.utc)
    return {
        "claim_id": f"claim-{ctl.issue}",
        "issue": ctl.issue,
        "package_id": ctl.package_id,
        "dispatch_id": ctl.dispatch_id,
        "agent_id": agent,
        "claimed_at": now.isoformat(),
        "lease_until": (now + timedelta(hours=1)).isoformat(),
        "round": ctl.round,
        "start_sha": start,
    }


def facts(ctl, *, claims=None, prs=None, branch=False):
    return nv.CandidateFacts(
        admission=wc.StructuralAdmissionResult(True, wc.GATE_ST_OK, "ok"),
        dependency_facts_readable=True,
        dependencies_met=True,
        claim_facts_readable=True,
        claims=list(claims or []),
        result_facts_readable=True,
        results=[],
        pr_facts_readable=True,
        open_prs=list(prs or []),
        branch_facts_readable=True,
        branch_exists=branch,
        ancestry_facts_readable=True,
        ancestry_proven=True,
    )


class NativeV2ProductionPathTests(unittest.TestCase):
    def test_canonical_branch_uses_existing_git_prefix_policy(self):
        self.assertEqual("chore/task-12", nv.canonical_branch(12, "governance.agent-assets"))
        self.assertEqual("docs/task-13", nv.canonical_branch(13, "docs.formal"))
        self.assertEqual("feature/task-14", nv.canonical_branch(14, "code.cpp"))
        with self.assertRaises(nv.NativeV2Error):
            nv.canonical_branch(15, "unknown.route")

    def test_same_resolver_runs_pre_and_post_claim_before_selection(self):
        ctl = control()
        scene = issue(ctl)
        own = claim(ctl)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[], []]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{}, {}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MAIN]), \
             mock.patch.object(nv, "collect_candidate_facts",
                               side_effect=[facts(ctl), facts(ctl, claims=[own])]), \
             mock.patch.object(nv, "publish_claim", return_value=own) as publish, \
             mock.patch.object(nv.wc, "resolve", wraps=nv.wc.resolve) as resolver:
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertEqual(2, resolver.call_count)
        publish.assert_called_once_with(ctl.issue, ctl, "agent-A", MAIN)
        self.assertEqual(ctl.issue, out["selected"]["issue"])
        self.assertEqual(MAIN, out["selected"]["claim"]["start_sha"])

    def test_remote_main_move_after_claim_blocks_before_second_resolver(self):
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
        self.assertTrue(out["clean_exit"])
        self.assertTrue(any(d.get("code") == "STALE_BASE_AFTER_CLAIM"
                            for d in out["decisions"]))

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
                 facts(first, claims=[foreign]), facts(second),
                 facts(second, claims=[own_second])]), \
             mock.patch.object(nv, "publish_claim", return_value=own_second):
            out = nv.select_execution("agent-A", "local-senior-dev")
        self.assertEqual(101, out["selected"]["issue"])
        self.assertTrue(any(d["issue"] == 100 and d["decision"] == wc.BLOCK
                            for d in out["decisions"]))

    def test_correction_claim_start_is_reviewed_head_not_main(self):
        branch = nv.canonical_branch(100, "governance.agent-assets")
        pr = {"number": 3000, "branch": branch, "base": "main",
              "head_sha": REVIEWED, "body": "Refs #100"}
        ctl = control(mode=wc.MODE_CORRECTION,
                      correction={"pr": 3000, "reviewed_head": REVIEWED,
                                  "instruction_ref": "review-1"})
        scene = issue(ctl)
        own = claim(ctl, start=REVIEWED)
        with mock.patch.object(nv, "fetch_open_issues", side_effect=[[scene], [scene]]), \
             mock.patch.object(nv, "fetch_open_prs", side_effect=[[pr], [pr]]), \
             mock.patch.object(nv, "fetch_branches", side_effect=[{branch: REVIEWED}, {branch: REVIEWED}]), \
             mock.patch.object(nv, "fetch_remote_main_sha", side_effect=[MAIN, MOVED]), \
             mock.patch.object(nv, "collect_candidate_facts", side_effect=[
                 facts(ctl, prs=[pr], branch=True),
                 facts(ctl, claims=[own], prs=[pr], branch=True)]), \
             mock.patch.object(nv, "publish_claim", return_value=own) as publish:
            out = nv.select_execution("agent-A", "local-senior-dev")
        publish.assert_called_once_with(100, ctl, "agent-A", REVIEWED)
        self.assertEqual(wc.MODE_CORRECTION, out["selected"]["mode"])

    def test_shared_pr_snapshot_failure_is_session_global(self):
        ctl = control()
        scene = issue(ctl)
        with mock.patch.object(nv, "fetch_open_issues", return_value=[scene]), \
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
