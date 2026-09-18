#!/usr/bin/env python3
# -*- coding: utf-8 -*-
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from agent_governance import owner_cycle
import owner_dispatcher as dispatcher
import owner_dispatcher_orchestrator
from agent_governance import work_control_v2 as wc


def consume(result):
    return owner_cycle.ResultConsumptionReadback(result.identity, True)


def candidate(issue=10):
    control = wc.WorkControlV2(
        issue=issue, max_rounds=3, mode="fresh", owner_gate="approved",
        package_id="pkg", priority="P0", queue_order=1,
        route="governance.agent-assets", revision=1, round=1,
        state=wc.STATE_READY, work_goal_id="goal", dispatch_id="a" * 32,
        executor_profile="HR-DEV-01", planned_exit="review",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
    )
    return owner_dispatcher_orchestrator.OwnerCandidate(
        control=control, dependencies_satisfied=True, writer_available=True,
        writer_id="writer-1", workspace_id="workspace-1", lease_id="c" * 32,
        carrier=dispatcher.CarrierFacts(20, "feature/canonical", "b" * 40),
    )


class OwnerCycleContractTest(unittest.TestCase):
    def setUp(self):
        self.policy = dispatcher.PacketPolicy(
            repository="skawu/huayan", accepted_control_plane_commit="d" * 40,
            allowed_files=("tools/ai-governance/agent_governance/owner_cycle.py",),
        )

    def test_unbound_ready_requires_owner_request(self):
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(ready_unbound=True),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.DISPATCH_REQUEST_REQUIRED, out.status)

    def test_claim_request_binds_only_during_dispatch(self):
        request = owner_cycle.ClaimRequest("claim-1", "writer-1", "workspace-1")
        published = []
        seen = []

        def bind(req, _candidates):
            seen.append(req)
            return (candidate(),)

        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(ready_unbound=True),
            claim_request=request, claim_for_dispatch=bind,
            publish_successor=published.append,
            policies_by_issue={10: self.policy}, pr_bodies={20: "carrier body"})
        self.assertEqual(owner_cycle.DISPATCHED, out.status)
        self.assertEqual([request], seen)
        self.assertEqual(1, len(published))
        self.assertEqual("writer-1", published[0].packet["writer_id"])
        self.assertEqual("workspace-1", published[0].packet["workspace_id"])
        self.assertTrue(published[0].packet["lease_id"])

    def test_two_unbound_ready_tasks_are_claimed_sequentially(self):
        request = owner_cycle.ClaimRequest("claim-serial", "writer-1", "workspace-1")
        snapshots = iter((
            owner_cycle.OwnerCycleSnapshot(ready_unbound=True),
            owner_cycle.OwnerCycleSnapshot(ready_unbound=True),
        ))
        published = []
        calls = []

        def bind(_request, _candidates):
            issue = 10 if not calls else 11
            calls.append(issue)
            item = candidate(issue)
            return (item,)

        policy_11 = dispatcher.PacketPolicy(
            repository="skawu/huayan", accepted_control_plane_commit="d" * 40,
            allowed_files=("tools/ai-governance/agent_governance/owner_cycle.py",))
        out = owner_cycle.run_continuously(
            lambda: next(snapshots), claim_request=request,
            claim_for_dispatch=bind, publish_successor=published.append,
            policies_by_issue={10: self.policy, 11: policy_11},
            pr_bodies_for=lambda _snapshot: {20: "carrier body"},
            max_cycles=2)
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([10, 11], calls)
        self.assertEqual(2, len(published))

    def test_terminal_result_releases_exact_capacity_once(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        released = []
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            active_assignment=ident, consume_result=consume, release_capacity=released.append,
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.TASK_POOL_DRAINED, out.status)
        self.assertEqual([ident], released)

    def test_continuation_uses_fresh_snapshot_assignment_readback(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        released = []
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                active_assignment=ident,
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            consume_result=consume, release_capacity=released.append, publish_successor=mock.Mock(),
            policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.TASK_POOL_DRAINED, out.status)
        self.assertEqual([ident], released)

    def test_duplicate_result_is_fail_closed(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult(
                    "completed", ident, consumed=True)),
            active_assignment=ident, consume_result=consume, release_capacity=mock.Mock(),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)

    def test_two_unconsumed_terminal_results_fail_closed(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        result = owner_cycle.TerminalResult("completed", ident)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(terminal_results=(result, result)),
            active_assignment=ident, consume_result=consume, release_capacity=mock.Mock(),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn(owner_cycle.DUPLICATE_TERMINAL_RESULT, out.reason)

    def test_hard_failed_generation_is_not_retried(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult(
                    "failed", ident, hard_failed=True)),
            active_assignment=ident, consume_result=consume, release_capacity=mock.Mock(),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)

    def test_release_callback_error_is_fail_closed(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)

        def fail_release(_):
            raise RuntimeError("release unavailable")

        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            active_assignment=ident, consume_result=consume, release_capacity=fail_release,
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn("RELEASE_CAPACITY_FAILED", out.progress[-1])

    def test_result_consume_readback_mismatch_is_fail_closed(self):
        ident = owner_cycle.ResultIdentity("w", "ws", "l" * 32, 4)
        def consume_bad(_):
            return owner_cycle.ResultConsumptionReadback(
                owner_cycle.ResultIdentity("other", "ws", "l" * 32, 4), True)
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                terminal_result=owner_cycle.TerminalResult("completed", ident)),
            active_assignment=ident, consume_result=consume_bad,
            release_capacity=mock.Mock(), publish_successor=mock.Mock(),
            policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn("RESULT_CONSUME_FAILED", out.progress[-1])

    def test_successor_publish_error_is_fail_closed(self):
        def fail_publish(_):
            raise RuntimeError("store unavailable")

        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(candidates=(candidate(),)),
            publish_successor=fail_publish,
            policies_by_issue={10: self.policy}, pr_bodies={20: "carrier body"})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn("PUBLISH_SUCCESSOR_FAILED", out.progress[-1])

    def test_continuous_drain_stops_at_explicit_empty_pool(self):
        snapshots = iter((
            owner_cycle.OwnerCycleSnapshot(candidates=(candidate(),)),
            owner_cycle.OwnerCycleSnapshot(),
        ))
        published = []
        out = owner_cycle.run_continuously(
            lambda: next(snapshots), publish_successor=published.append,
            policies_by_issue={10: self.policy},
            pr_bodies_for=lambda snap: {20: "carrier body"})
        self.assertEqual(owner_cycle.TASK_POOL_DRAINED, out.status)
        self.assertEqual(1, len(published))
        self.assertEqual(2, out.cycles)

    def test_same_epoch_head_refreeze_is_fail_closed(self):
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                is_head_refreeze=True, same_epoch_writer_live=True),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn(owner_cycle.SAME_EPOCH_WRITER_LIVE, out.progress[-1])



    def test_reentrant_same_workspace_wakeup_coalesces_without_mutation(self):
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(
                reentrant_wakeup=True,
                active_workspace_id="workspace-1",
                wake_workspace_id="workspace-1",
            ),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.WAITING_WRITER, out.status)
        self.assertIn(owner_cycle.REENTRANT_WAKEUP_COALESCED, out.progress[-1])

    def test_duplicate_authority_and_successor_fail_closed(self):
        for field, reason in (
            ("duplicate_authority", owner_cycle.DUPLICATE_AUTHORITY),
            ("successor_already_published", owner_cycle.DUPLICATE_SUCCESSOR_ATTEMPT),
        ):
            snapshot = owner_cycle.OwnerCycleSnapshot(**{field: True})
            out = owner_cycle.run_cycle(
                snapshot, publish_successor=mock.Mock(),
                policies_by_issue={}, pr_bodies={})
            self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
            self.assertIn(reason, out.progress[-1])

    def test_ambiguous_reentrant_wakeup_fails_closed(self):
        out = owner_cycle.run_cycle(
            owner_cycle.OwnerCycleSnapshot(reentrant_wakeup=True),
            publish_successor=mock.Mock(), policies_by_issue={}, pr_bodies={})
        self.assertEqual(owner_cycle.HARD_FAIL_CLOSED, out.status)
        self.assertIn(owner_cycle.REENTRANT_WAKEUP_AMBIGUOUS, out.progress[-1])

    def test_dispatcher_never_selects_same_physical_workspace_twice(self):
        c = candidate()
        with self.assertRaises(dispatcher.OwnerDispatchError):
            dispatcher.select_many([
                dispatcher.DispatchFacts(
                    issue=1, work_goal_id="a", package_id="p", state=wc.STATE_READY,
                    priority="P0", queue_order=1, owner_gate="approved",
                    dispatch_id="a" * 32, round=1, dependencies_satisfied=True,
                    writer_available=True, writer_id="w", workspace_id="ws",
                    lease_id="a" * 32, carrier=c.carrier),
                dispatcher.DispatchFacts(
                    issue=2, work_goal_id="b", package_id="p", state=wc.STATE_READY,
                    priority="P0", queue_order=2, owner_gate="approved",
                    dispatch_id="b" * 32, round=1, dependencies_satisfied=True,
                    writer_available=True, writer_id="w", workspace_id="ws",
                    lease_id="b" * 32,
                    carrier=dispatcher.CarrierFacts(21, "feature/other", "c" * 40)),
            ], 2)


if __name__ == "__main__":
    unittest.main()
