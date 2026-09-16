"""Focused tests for #2770 thin Owner dispatch orchestration."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_dispatcher as od  # noqa: E402
import owner_dispatcher_orchestrator as orch  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


ACCEPTED = "c" * 40
HEAD_A = "a" * 40
HEAD_B = "b" * 40
DISPATCH_A = "d" * 32
DISPATCH_B = "e" * 32


def control(*, issue=100, priority="P1", queue_order=20,
            dispatch_id=DISPATCH_A, round_number=1, owner_gate="approved"):
    return wc.WorkControlV2(
        revision=1,
        work_goal_id=f"WG-{issue}",
        issue=issue,
        package_id=f"PKG-{issue}",
        state=wc.STATE_READY,
        dispatch_id=dispatch_id,
        round=round_number,
        max_rounds=3,
        mode=wc.MODE_FRESH,
        priority=priority,
        queue_order=queue_order,
        executor_profile="local-senior-dev",
        route="runtime",
        dependencies={"issues": [], "prs": []},
        base_policy="main-protected",
        owner_gate=owner_gate,
        planned_exit="waiting-review",
        correction=None,
        required_evidence=(),
    )


def carrier(issue, head=HEAD_A):
    return od.CarrierFacts(
        pr=issue + 1000,
        branch=f"governance/{issue}-carrier",
        head_sha=head,
    )


def policy():
    return od.PacketPolicy(
        repository="skawu/huayan",
        accepted_control_plane_commit=ACCEPTED,
        temporary_helper_budget=0,
        allow_commit=True,
        allow_push=True,
        stop_after_push=True,
        forbidden_generated_helpers=True,
    )


def prepared_one():
    candidate = orch.OwnerCandidate(
        control=control(issue=100),
        dependencies_satisfied=True,
        writer_available=True,
        carrier=carrier(100),
    )
    prepared, _ = orch.prepare_one(
        [candidate],
        policies_by_issue={100: policy()},
        pr_bodies={1100: "# carrier\n"},
    )
    assert prepared is not None
    return prepared


class OwnerDispatcherOrchestratorTest(unittest.TestCase):
    def test_canonical_work_control_fields_are_projected_not_retyped(self):
        ctl = control(issue=1187, dispatch_id=DISPATCH_B, round_number=2)
        facts = orch.facts_from_candidate(
            orch.OwnerCandidate(
                control=ctl,
                dependencies_satisfied=True,
                writer_available=True,
                carrier=carrier(1187),
            )
        )
        self.assertEqual(1187, facts.issue)
        self.assertEqual(ctl.work_goal_id, facts.work_goal_id)
        self.assertEqual(ctl.package_id, facts.package_id)
        self.assertEqual(ctl.owner_gate, facts.owner_gate)
        self.assertEqual(DISPATCH_B, facts.dispatch_id)
        self.assertEqual(2, facts.round)

    def test_two_ready_tasks_prepare_exactly_one_deterministic_body_update(self):
        low = orch.OwnerCandidate(
            control=control(issue=200, priority="P1", queue_order=1),
            dependencies_satisfied=True,
            writer_available=True,
            carrier=carrier(200, HEAD_B),
        )
        high = orch.OwnerCandidate(
            control=control(issue=100, priority="P0", queue_order=99),
            dependencies_satisfied=True,
            writer_available=True,
            carrier=carrier(100, HEAD_A),
        )
        prepared, projections = orch.prepare_one(
            [low, high],
            policies_by_issue={100: policy(), 200: policy()},
            pr_bodies={1100: "# high\n", 1200: "# low\n"},
        )
        self.assertIsNotNone(prepared)
        self.assertEqual(100, prepared.issue)
        self.assertEqual(1100, prepared.pr)
        self.assertEqual(2, len(projections))
        self.assertEqual(1, od.packet_marker_count(prepared.updated_pr_body))
        self.assertIn(DISPATCH_A, prepared.updated_pr_body)
        self.assertEqual("# high\n", prepared.expected_pr_body)

    def test_no_writer_returns_waiting_projection_not_false_empty(self):
        candidate = orch.OwnerCandidate(
            control=control(issue=100),
            dependencies_satisfied=True,
            writer_available=False,
            carrier=carrier(100),
        )
        prepared, projections = orch.prepare_one(
            [candidate],
            policies_by_issue={100: policy()},
            pr_bodies={1100: "# carrier\n"},
        )
        self.assertIsNone(prepared)
        self.assertEqual(1, len(projections))
        self.assertEqual(od.WAITING_WRITER, projections[0].status)

    def test_dependency_and_conflict_reasons_remain_distinguishable(self):
        dep = orch.OwnerCandidate(
            control=control(issue=100),
            dependencies_satisfied=False,
            writer_available=True,
            carrier=carrier(100),
        )
        conflict = orch.OwnerCandidate(
            control=control(issue=101, dispatch_id=DISPATCH_B),
            dependencies_satisfied=True,
            source_conflict=True,
            writer_available=True,
            carrier=carrier(101),
        )
        prepared, projections = orch.prepare_one(
            [dep, conflict],
            policies_by_issue={100: policy(), 101: policy()},
            pr_bodies={1100: "a", 1101: "b"},
        )
        self.assertIsNone(prepared)
        states = {item.issue: item.status for item in projections}
        self.assertEqual(od.WAITING_DEPENDENCY, states[100])
        self.assertEqual(od.WAITING_CONFLICT, states[101])

    def test_missing_policy_or_pr_body_fails_closed(self):
        candidate = orch.OwnerCandidate(
            control=control(issue=100),
            dependencies_satisfied=True,
            writer_available=True,
            carrier=carrier(100),
        )
        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.prepare_one(
                [candidate], policies_by_issue={}, pr_bodies={1100: "# carrier\n"}
            )
        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.prepare_one(
                [candidate], policies_by_issue={100: policy()}, pr_bodies={}
            )

    def test_successor_generation_replaces_body_packet_once(self):
        first_candidate = orch.OwnerCandidate(
            control=control(issue=100, dispatch_id=DISPATCH_A, round_number=1),
            dependencies_satisfied=True,
            writer_available=True,
            carrier=carrier(100, HEAD_A),
        )
        first, _ = orch.prepare_one(
            [first_candidate],
            policies_by_issue={100: policy()},
            pr_bodies={1100: "# carrier\n"},
        )
        self.assertIsNotNone(first)

        second_candidate = orch.OwnerCandidate(
            control=control(issue=100, dispatch_id=DISPATCH_B, round_number=2),
            dependencies_satisfied=True,
            writer_available=True,
            carrier=carrier(100, HEAD_B),
        )
        second, _ = orch.prepare_one(
            [second_candidate],
            policies_by_issue={100: policy()},
            pr_bodies={1100: first.updated_pr_body},
        )
        self.assertIsNotNone(second)
        self.assertEqual(1, od.packet_marker_count(second.updated_pr_body))
        self.assertIn(DISPATCH_B, second.updated_pr_body)
        self.assertNotIn(DISPATCH_A, second.updated_pr_body)
        self.assertIn(HEAD_B, second.updated_pr_body)
        self.assertNotIn(HEAD_A, second.updated_pr_body)


class CanonicalStorePublicationTest(unittest.TestCase):
    class FakeStore:
        def __init__(self, *, wrong_body=False):
            self.calls = []
            self.wrong_body = wrong_body

        def patch_issue_body(self, number, body, *, expected_basis):
            self.calls.append((number, body, expected_basis))
            live = "WRONG" if self.wrong_body else body
            return SimpleNamespace(payload={"body": live}, fingerprint="f" * 64)

    def test_pr_body_publication_reuses_existing_issue_body_cas(self):
        prepared = prepared_one()
        store = self.FakeStore()
        readback = orch.publish_prepared(store, prepared)
        self.assertEqual(1, len(store.calls))
        number, body, basis = store.calls[0]
        self.assertEqual(prepared.pr, number)
        self.assertEqual(prepared.updated_pr_body, body)
        self.assertEqual(prepared.expected_pr_body, basis)
        self.assertEqual(prepared.updated_pr_body, readback.payload["body"])

    def test_store_without_canonical_cas_capability_fails_closed(self):
        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.publish_prepared(object(), prepared_one())

    def test_store_wrong_body_readback_fails_closed(self):
        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.publish_prepared(self.FakeStore(wrong_body=True), prepared_one())

    def test_store_readback_must_retain_exact_packet_identity(self):
        prepared = prepared_one()

        class MarkerOnlyStore:
            def patch_issue_body(self, number, body, *, expected_basis):
                del number, expected_basis
                stripped = body.replace(prepared.packet["packet_id"], "other-packet")
                return SimpleNamespace(payload={"body": stripped}, fingerprint="f" * 64)

        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.publish_prepared(MarkerOnlyStore(), prepared)


if __name__ == "__main__":
    unittest.main()
