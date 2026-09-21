"""Focused tests for #2770 thin Owner dispatch orchestration."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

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
WRITER_ID = "writer-1"
WORKSPACE_ID = "workspace-1"
LEASE_ID = "f" * 32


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
        writer_id=WRITER_ID,
        workspace_id=WORKSPACE_ID,
        lease_id=LEASE_ID,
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
                writer_id=WRITER_ID,
                workspace_id=WORKSPACE_ID,
                lease_id=LEASE_ID,
                carrier=carrier(1187),
            )
        )
        self.assertEqual(1187, facts.issue)
        self.assertEqual(ctl.work_goal_id, facts.work_goal_id)
        self.assertEqual(ctl.package_id, facts.package_id)
        self.assertEqual(ctl.owner_gate, facts.owner_gate)
        self.assertEqual(DISPATCH_B, facts.dispatch_id)
        self.assertEqual(2, facts.round)
        self.assertEqual(WRITER_ID, facts.writer_id)
        self.assertEqual(WORKSPACE_ID, facts.workspace_id)
        self.assertEqual(LEASE_ID, facts.lease_id)

    def test_two_distinct_writer_slots_prepare_two_packets(self):
        first = orch.OwnerCandidate(
            control=control(issue=100, priority="P0", queue_order=1),
            dependencies_satisfied=True, writer_available=True,
            writer_id="writer-1", workspace_id="workspace-1",
            lease_id="f" * 32, carrier=carrier(100, HEAD_A))
        second = orch.OwnerCandidate(
            control=control(issue=101, priority="P1", queue_order=2),
            dependencies_satisfied=True, writer_available=True,
            writer_id="writer-2", workspace_id="workspace-2",
            lease_id="e" * 32, carrier=carrier(101, HEAD_B))
        prepared, projections = orch.prepare_many(
            [second, first], writer_slots=2,
            policies_by_issue={100: policy(), 101: policy()},
            pr_bodies={1100: "# first\\n", 1101: "# second\\n"})
        self.assertEqual([100, 101], [item.issue for item in prepared])
        self.assertEqual(2, len(projections))
        self.assertEqual(2, len({item.packet["packet_id"] for item in prepared}))

    def test_two_ready_tasks_prepare_exactly_one_deterministic_body_update(self):
        low = orch.OwnerCandidate(
            control=control(issue=200, priority="P1", queue_order=1),
            dependencies_satisfied=True,
            writer_available=True,
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
            carrier=carrier(200, HEAD_B),
        )
        high = orch.OwnerCandidate(
            control=control(issue=100, priority="P0", queue_order=99),
            dependencies_satisfied=True,
            writer_available=True,
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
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
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
            carrier=carrier(100),
        )
        conflict = orch.OwnerCandidate(
            control=control(issue=101, dispatch_id=DISPATCH_B),
            dependencies_satisfied=True,
            source_conflict=True,
            writer_available=True,
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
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
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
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
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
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
            writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID,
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



class OwnerReadPathIntegrationTest(unittest.TestCase):
    def _item(self, ctl, **over):
        values = dict(
            issue=ctl.issue,
            work_goal_id=ctl.work_goal_id,
            package_id=ctl.package_id,
            dispatch_id=ctl.dispatch_id,
            state=ctl.state,
        )
        values.update(over)
        return SimpleNamespace(**values)

    def _resolver(self, ctl, **over):
        base = dict(
            control=ctl,
            control_code=wc.WC2_OK,
            dependency_facts_readable=True,
            dependencies_met=True,
            result_facts_readable=True,
            pr_facts_readable=True,
            open_prs=({
                "number": ctl.issue + 1000,
                "base": "main",
                "head": f"governance/{ctl.issue}-{ctl.work_goal_id}",
                "head_sha": HEAD_A,
            },),
            canonical_branch=f"governance/{ctl.issue}-{ctl.work_goal_id}",
            default_branch="main",
            admission=SimpleNamespace(ok=True, code="SA-OK", reason=""),
        )
        base.update(over)
        return SimpleNamespace(**base)

    def test_existing_owner_read_path_prepares_current_packet(self):
        ctl = control(issue=1187)
        item = self._item(
            ctl, result_status=None, pending_action=None, pending_reason=None)
        resolver = self._resolver(ctl)
        calls = []

        def scan_owner(*args, **kwargs):
            calls.append(("scan", kwargs.get("max_comment_reads")))
            return [item]

        def resolver_builder(issue, **kwargs):
            calls.append(("resolver", issue, kwargs["stage"]))
            return resolver

        def gh_json(args, label):
            self.assertIn("pulls/2187", args[-1])
            calls.append(("pr", label))
            return {
                "state": "open",
                "body": "# carrier\n",
                "head": {"ref": resolver.canonical_branch, "sha": HEAD_A},
                "base": {"ref": "main"},
            }

        prepared, projections, items = orch.prepare_from_owner_read_path(
            gh_json,
            lambda issue: {},
            lambda issue: [],
            executor_profile="local-senior-dev",
            resource_facts_for=lambda owner_item, facts: orch.OwnerResourceFacts(
                writer_available=True, writer_id=WRITER_ID,
                workspace_id=WORKSPACE_ID, lease_id=LEASE_ID),
            policies_by_issue={1187: policy()},
            scan_owner=scan_owner,
            resolver_builder=resolver_builder,
        )
        self.assertIsNotNone(prepared)
        self.assertEqual(1187, prepared.issue)
        self.assertEqual(od.READY_DISPATCH, projections[0].status)
        self.assertEqual((item,), items)
        self.assertEqual(["scan", "resolver", "pr"],
                         [entry[0] for entry in calls])

    def test_current_result_is_waiting_review_not_redispatched(self):
        ctl = control(issue=1187)
        item = self._item(
            ctl,
            result_status=wc.RESULT_WAITING_REVIEW,
            pending_action="review",
            pending_reason="waiting-review",
        )
        resolver = self._resolver(ctl)
        prepared, projections, _items = orch.prepare_from_owner_read_path(
            lambda *args: self.fail("carrier body must not be read"),
            lambda issue: {},
            lambda issue: [],
            executor_profile="local-senior-dev",
            resource_facts_for=lambda owner_item, facts: orch.OwnerResourceFacts(
                writer_available=True),
            policies_by_issue={1187: policy()},
            scan_owner=lambda *args, **kwargs: [item],
            resolver_builder=lambda *args, **kwargs: resolver,
        )
        self.assertIsNone(prepared)
        self.assertEqual(od.WAITING_REVIEW, projections[0].status)

    def test_unreadable_dependency_facts_fail_closed(self):
        ctl = control(issue=1187)
        item = self._item(
            ctl, result_status=None, pending_action=None, pending_reason=None)
        resolver = self._resolver(ctl, dependency_facts_readable=False)
        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.collect_owner_candidates(
                lambda *args: {},
                lambda issue: {},
                lambda issue: [],
                executor_profile="local-senior-dev",
                resource_facts_for=lambda owner_item, facts:
                    orch.OwnerResourceFacts(
                        writer_available=True, writer_id=WRITER_ID,
                        workspace_id=WORKSPACE_ID, lease_id=LEASE_ID),
                scan_owner=lambda *args, **kwargs: [item],
                resolver_builder=lambda *args, **kwargs: resolver,
            )

    def test_project_admission_missing_is_visible_not_ready(self):
        ctl = control(issue=1187)
        item = self._item(
            ctl, result_status=None, pending_action=None, pending_reason=None)
        resolver = self._resolver(
            ctl,
            admission=SimpleNamespace(
                ok=False, code="SA-PROJECT-MISSING", reason="Project item missing"),
        )
        candidates, _items = orch.collect_owner_candidates(
            lambda *args: {},
            lambda issue: {},
            lambda issue: [],
            executor_profile="local-senior-dev",
            resource_facts_for=lambda owner_item, facts:
                orch.OwnerResourceFacts(
                        writer_available=True, writer_id=WRITER_ID,
                        workspace_id=WORKSPACE_ID, lease_id=LEASE_ID),
            scan_owner=lambda *args, **kwargs: [item],
            resolver_builder=lambda *args, **kwargs: resolver,
        )
        projected = od.classify(orch.facts_from_candidate(candidates[0]))
        self.assertEqual(od.NOT_ADMISSIBLE, projected.status)
        self.assertIn("Project item missing", projected.reason)

    def test_live_carrier_head_drift_fails_closed(self):
        ctl = control(issue=1187)
        item = self._item(
            ctl, result_status=None, pending_action=None, pending_reason=None)
        resolver = self._resolver(ctl)

        def gh_json(args, label):
            return {
                "state": "open",
                "body": "# carrier\n",
                "head": {"ref": resolver.canonical_branch, "sha": HEAD_B},
                "base": {"ref": "main"},
            }

        with self.assertRaises(orch.OwnerDispatchOrchestrationError):
            orch.prepare_from_owner_read_path(
                gh_json,
                lambda issue: {},
                lambda issue: [],
                executor_profile="local-senior-dev",
                resource_facts_for=lambda owner_item, facts:
                    orch.OwnerResourceFacts(
                        writer_available=True, writer_id=WRITER_ID,
                        workspace_id=WORKSPACE_ID, lease_id=LEASE_ID),
                policies_by_issue={1187: policy()},
                scan_owner=lambda *args, **kwargs: [item],
                resolver_builder=lambda *args, **kwargs: resolver,
            )


# --------------------------------------------------------------------------- #
# #2789 connected bounded Owner cycle
#
# These assertions were relocated from the retired parallel ``owner_cycle``
# module.  The production entry is this existing orchestrator: one cycle via
# ``orch.run_owner_cycle`` and the bounded drain via ``orch.drain_owner_cycles``.
# --------------------------------------------------------------------------- #

LEASE_A = "a" * 32
LEASE_B = "b" * 32


def identity(lease=LEASE_ID, generation=1, writer=WRITER_ID,
             workspace=WORKSPACE_ID):
    return orch.ResultIdentity(writer, workspace, lease, generation)


def cycle_candidate(*, issue=100, dispatch_id=DISPATCH_A, lease_id=LEASE_ID,
                    workspace_id=WORKSPACE_ID, head=HEAD_A, writer_available=True):
    return orch.OwnerCandidate(
        control=control(issue=issue, dispatch_id=dispatch_id),
        dependencies_satisfied=True,
        writer_available=writer_available,
        writer_id=WRITER_ID,
        workspace_id=workspace_id,
        lease_id=lease_id,
        carrier=od.CarrierFacts(pr=issue + 1000,
                                branch=f"governance/{issue}-carrier",
                                head_sha=head),
    )


BODIES = {1100: "# carrier\n", 1101: "# carrier\n"}
POLICIES = {100: policy(), 101: policy()}


class OwnerCycleContractTest(unittest.TestCase):
    """The connected Owner-cycle contract on the ONE existing owner entry."""

    def setUp(self):
        self.calls = []
        self.published = []
        self.released = []

    def _publish(self, prepared):
        self.calls.append("publish")
        self.published.append(prepared)

    def _release(self, ident):
        self.calls.append("release")
        self.released.append(ident)

    def _consume(self, result):
        self.calls.append("consume")
        return orch.ResultConsumptionReadback(result.identity, True)

    def _fresh_reader(self, snapshot):
        """One-shot post-release reader on the drain's single read path."""
        def read():
            self.calls.append("fresh-read")
            return snapshot
        return read

    # 1. terminal Result -> exact consume readback -> release -> FRESH read -> successor
    def test_terminal_result_consumes_releases_then_publishes_successor(self):
        active = identity()
        # no candidate is visible before the release: the successor can only come
        # from the post-release fresh read
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(active_assignment=active,
                                    terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.DISPATCHED, out.status)
        self.assertEqual(active, out.released)
        self.assertEqual(["consume", "release", "fresh-read", "publish"],
                         self.calls)
        self.assertEqual([100], [item.issue for item in self.published])
        self.assertEqual([active], self.released)

    # 2. consume failure => zero release, zero fresh read, zero publish
    def test_consume_failure_releases_no_capacity(self):
        active = identity()
        def consume(_result):
            self.calls.append("consume")
            raise RuntimeError("CAS unavailable")
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=active,
                                    terminal_result=orch.TerminalResult("completed", active)),
            consume_result=consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertIsNone(out.released)
        self.assertEqual(["consume"], self.calls)
        self.assertIn("RESULT_CONSUME_FAILED", out.progress[-1])

    # 11.J release failure => zero fresh read, zero publish
    def test_release_failure_stops_before_refresh_and_publish(self):
        active = identity()
        def release(_ident):
            self.calls.append("release")
            raise RuntimeError("release CAS failed")
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=active,
                                    terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertIsNone(out.released)
        self.assertEqual(["consume", "release"], self.calls)
        self.assertEqual([], self.published)
        self.assertIn("RELEASE_CAPACITY_FAILED", out.progress[-1])

    def test_readback_mismatch_releases_no_capacity(self):
        active = identity()
        other = identity(lease=LEASE_B)
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=active,
                                    terminal_result=orch.TerminalResult("completed", active)),
            consume_result=lambda result: orch.ResultConsumptionReadback(other, True),
            release_capacity=self._release, publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.released)

    # 3. mismatched identity => fail closed (no consume at all)
    def test_mismatched_result_identity_fails_closed(self):
        active = identity()
        other = identity(lease=LEASE_B, generation=2)
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=active,
                                    terminal_result=orch.TerminalResult("completed", other)),
            consume_result=self._consume, release_capacity=self._release,
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.calls)

    def test_already_consumed_and_hard_failed_results_fail_closed(self):
        active = identity()
        for kwargs in ({"consumed": True}, {"hard_failed": True}):
            with self.subTest(**kwargs):
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(
                        candidates=(cycle_candidate(),), active_assignment=active,
                        terminal_result=orch.TerminalResult("completed", active, **kwargs)),
                    consume_result=self._consume, release_capacity=self._release,
                    publish_successor=self._publish,
                    policies_by_issue=POLICIES, pr_bodies=BODIES)
                self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.calls)

    def test_non_terminal_result_status_fails_closed(self):
        active = identity()
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=active,
                                    terminal_result=orch.TerminalResult("running", active)),
            consume_result=self._consume, release_capacity=self._release,
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.calls)

    # 4. duplicate terminal Result => fail closed
    def test_duplicate_terminal_results_fail_closed(self):
        active = identity()
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(terminal_results=(
                orch.TerminalResult("completed", active),
                orch.TerminalResult("completed", active))),
            consume_result=self._consume, release_capacity=self._release,
            publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertIn(orch.DUPLICATE_TERMINAL_RESULT, out.progress[-1])
        self.assertEqual([], self.calls)

    # 5. duplicate successor => fail closed
    # 6. duplicate authority => fail closed
    def test_duplicate_successor_and_duplicate_authority_fail_closed(self):
        for field, reason in (
            ("successor_already_published", orch.DUPLICATE_SUCCESSOR_ATTEMPT),
            ("duplicate_authority", orch.DUPLICATE_AUTHORITY),
        ):
            with self.subTest(field=field):
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(**{field: True}),
                    publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
                self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
                self.assertIn(reason, out.progress[-1])
        self.assertEqual([], self.calls)

    # 7. active assignment without terminal Result => IN_FLIGHT
    def test_active_assignment_without_result_is_in_flight(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    active_assignment=identity()),
            consume_result=self._consume, release_capacity=self._release,
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.IN_FLIGHT, out.status)
        self.assertEqual([], self.calls)

    # 8. Ready unbound without a legal Developer request
    def test_unbound_ready_requires_a_local_request(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),), ready_unbound=True),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.DISPATCH_REQUEST_REQUIRED, out.status)
        self.assertNotEqual(orch.TASK_POOL_DRAINED, out.status)
        self.assertEqual([], self.calls)

    def test_claim_request_binds_temporarily_then_dispatches(self):
        request = orch.ClaimRequest("claim-1", WRITER_ID, WORKSPACE_ID)
        seen = []
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),), ready_unbound=True),
            claim_request=request,
            claim_for_dispatch=lambda req, candidates: (seen.append(req)
                                                        or (cycle_candidate(),)),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.DISPATCHED, out.status)
        self.assertEqual([request], seen)
        self.assertEqual([100], [item.issue for item in self.published])

    def test_claim_without_compatible_workspace_waits_for_writer(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),), ready_unbound=True),
            claim_request=orch.ClaimRequest("claim-1", WRITER_ID, WORKSPACE_ID),
            claim_for_dispatch=lambda req, candidates: (),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.WAITING_WRITER, out.status)
        self.assertEqual([], self.calls)

    def test_malformed_claim_request_fails_closed(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),), ready_unbound=True),
            claim_request=orch.ClaimRequest("", WRITER_ID, WORKSPACE_ID),
            claim_for_dispatch=lambda req, candidates: (cycle_candidate(),),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.calls)

    # 9-13. waiting projections stay distinguishable, 14. real drain
    def test_waiting_and_drained_projections_stay_distinguishable(self):
        cases = (
            ("dependency_wait", orch.WAITING_DEPENDENCY),
            ("review_wait", orch.WAITING_REVIEW),
            ("writer_wait", orch.WAITING_WRITER),
            ("conflict_wait", orch.WAITING_CONFLICT),
            ("external_capability_blocked", orch.WAITING_EXTERNAL_CAPABILITY),
            ("owner_decision_required", orch.OWNER_DECISION_REQUIRED),
        )
        for field, expected in cases:
            with self.subTest(field=field):
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(**{field: True}),
                    publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
                self.assertEqual(expected, out.status)
        empty = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(), publish_successor=self._publish,
            policies_by_issue={}, pr_bodies={})
        self.assertEqual(orch.TASK_POOL_DRAINED, empty.status)
        self.assertEqual([], self.calls)

    def test_unavailable_writer_projects_writer_wait_without_mutation(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(writer_available=False),)),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.WAITING_WRITER, out.status)
        self.assertEqual([], self.calls)

    def test_waiting_projections_come_from_canonical_dispatcher_facts(self):
        cases = (
            ({"dependencies_satisfied": False}, orch.WAITING_DEPENDENCY),
            ({"pending_review": True}, orch.WAITING_REVIEW),
            ({"writer_available": False}, orch.WAITING_WRITER),
            ({"source_conflict": True}, orch.WAITING_CONFLICT),
        )
        for overrides, expected in cases:
            with self.subTest(expected=expected):
                fields = {
                    "control": control(issue=100),
                    "dependencies_satisfied": True,
                    "writer_available": True,
                    "writer_id": WRITER_ID,
                    "workspace_id": WORKSPACE_ID,
                    "lease_id": LEASE_ID,
                    "carrier": carrier(100),
                }
                fields.update(overrides)
                candidate = orch.OwnerCandidate(**fields)
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(candidates=(candidate,)),
                    publish_successor=self._publish,
                    policies_by_issue=POLICIES, pr_bodies=BODIES)
                self.assertEqual(expected, out.status)
                self.assertEqual([], self.published)

    # 15. same-epoch live writer + head re-freeze => fail closed
    def test_same_epoch_live_writer_refreeze_fails_closed(self):
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(is_head_refreeze=True, same_epoch_writer_live=True),
            publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertIn(orch.SAME_EPOCH_WRITER_LIVE, out.progress[-1])
        self.assertEqual([], self.calls)

    # 16. reentrant wake-up: coalesced onto the active workspace or fail closed
    def test_reentrant_wakeup_is_coalesced_or_fails_closed(self):
        coalesced = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(reentrant_wakeup=True,
                                    active_workspace_id=WORKSPACE_ID,
                                    wake_workspace_id=WORKSPACE_ID),
            publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
        self.assertEqual(orch.WAITING_WRITER, coalesced.status)
        self.assertIn(orch.REENTRANT_WAKEUP_COALESCED, coalesced.progress[-1])
        ambiguous = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(reentrant_wakeup=True),
            publish_successor=self._publish, policies_by_issue={}, pr_bodies={})
        self.assertEqual(orch.HARD_FAIL_CLOSED, ambiguous.status)
        self.assertIn(orch.REENTRANT_WAKEUP_AMBIGUOUS, ambiguous.progress[-1])
        self.assertEqual([], self.calls)

    # 17. valid same-physical-workspace serial reuse (post-release fresh facts)
    def test_same_physical_workspace_is_serially_reused(self):
        active = identity(lease=LEASE_A, generation=1)
        stale = cycle_candidate()                       # admissible, but PRE-release
        successor = cycle_candidate(issue=101, dispatch_id=DISPATCH_B,
                                    lease_id=LEASE_B, head=HEAD_B)
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(stale,), active_assignment=active,
                terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(successor,))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.DISPATCHED, out.status)
        self.assertEqual(["consume", "release", "fresh-read", "publish"],
                         self.calls)
        self.assertEqual([active], self.released)
        self.assertEqual([101], [item.issue for item in self.published])
        facts = self.published[0].selected.facts
        self.assertEqual(WORKSPACE_ID, facts.workspace_id)
        self.assertEqual(LEASE_B, facts.lease_id)
        self.assertEqual(DISPATCH_B, facts.dispatch_id)
        self.assertNotEqual(active.lease_id, facts.lease_id)

    # 11.A stale pre-release candidate is never published
    def test_stale_pre_release_candidate_is_never_published(self):
        active = identity()
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(cycle_candidate(),), active_assignment=active,
                terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(orch.OwnerCycleSnapshot()),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.TASK_POOL_DRAINED, out.status)
        self.assertEqual(active, out.released)
        self.assertEqual([], self.published)
        self.assertEqual(["consume", "release", "fresh-read"], self.calls)

    # 11.B post-release fresh read failures publish nothing
    def test_post_release_refresh_failures_publish_nothing(self):
        active = identity()

        def boom():
            self.calls.append("fresh-read")
            raise RuntimeError("canonical read unavailable")

        cases = (
            ("reader-missing", None, "POST_RELEASE_FRESH_READ_REQUIRED"),
            ("reader-raises", boom, "POST_RELEASE_FRESH_READ_FAILED"),
            ("illegal-snapshot", lambda: {"not": "a snapshot"},
             "POST_RELEASE_FRESH_READ_INVALID"),
        )
        for label, reader, detail in cases:
            with self.subTest(label=label):
                self.setUp()
                kwargs = {}
                if reader is not None:
                    kwargs["read_snapshot"] = reader
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(
                        candidates=(cycle_candidate(),), active_assignment=active,
                        terminal_result=orch.TerminalResult("completed", active)),
                    consume_result=self._consume, release_capacity=self._release,
                    publish_successor=self._publish,
                    policies_by_issue=POLICIES, pr_bodies=BODIES, **kwargs)
                self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
                self.assertEqual(active, out.released)
                self.assertEqual([], self.published)
                self.assertIn(detail, out.progress[-1])

    # 11.C fresh duplicate authority can never be overridden by the old read
    def test_fresh_duplicate_authority_publishes_no_successor(self):
        active = identity()
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(cycle_candidate(),), active_assignment=active,
                terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(orch.OwnerCycleSnapshot(
                candidates=(cycle_candidate(),), duplicate_authority=True)),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.published)
        self.assertIn(orch.DUPLICATE_AUTHORITY, out.progress[-1])

    # 11.D fresh active assignment without a Result is IN_FLIGHT
    def test_fresh_active_assignment_without_result_is_in_flight(self):
        active_a = identity(lease=LEASE_A, generation=1)
        active_b = identity(lease=LEASE_B, generation=2)
        successor = cycle_candidate(issue=101, dispatch_id=DISPATCH_B,
                                    lease_id=LEASE_B, head=HEAD_B)
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(successor,), active_assignment=active_a,
                terminal_result=orch.TerminalResult("completed", active_a)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(orch.OwnerCycleSnapshot(
                candidates=(successor,), active_assignment=active_b)),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.IN_FLIGHT, out.status)
        self.assertEqual(active_a, out.released)
        self.assertEqual([], self.published)
        self.assertEqual(["consume", "release", "fresh-read"], self.calls)

    # 11 (clarified): a fresh terminal Result is buffered, never IN_FLIGHT
    def test_fresh_terminal_result_is_buffered_not_in_flight(self):
        active_a = identity(lease=LEASE_A, generation=1)
        active_b = identity(lease=LEASE_B, generation=2)
        fresh = orch.OwnerCycleSnapshot(
            active_assignment=active_b,
            terminal_result=orch.TerminalResult("completed", active_b))
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                active_assignment=active_a,
                terminal_result=orch.TerminalResult("completed", active_a)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(fresh),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertNotEqual(orch.IN_FLIGHT, out.status)
        self.assertNotEqual(orch.TASK_POOL_DRAINED, out.status)
        self.assertEqual(active_a, out.released)
        # exactly one Result per bounded cycle: B was NOT consumed here
        self.assertEqual(["consume", "release", "fresh-read"], self.calls)
        self.assertEqual([], self.published)
        self.assertIs(fresh, out.resume_snapshot)
        self.assertIn("PHASE:fresh-terminal-result-buffered", out.progress)

    # 10. post-release fresh terminal Result chains into the next bounded cycle
    def test_fresh_terminal_result_chains_into_next_bounded_cycle(self):
        """A is consumed/released, the post-release read already carries a
        terminal B, then B is consumed by the NEXT bounded cycle of the SAME
        drain invocation: no Human relay, no lost Result, no redundant re-read."""
        active_a = identity(lease=LEASE_A, generation=1)
        active_b = identity(lease=LEASE_B, generation=2)
        ledger = []
        state = {
            "snapshot": orch.OwnerCycleSnapshot(
                active_assignment=active_a,
                terminal_result=orch.TerminalResult("completed", active_a)),
            "released": False,
        }

        def consume(result):
            ledger.append(f"consume:{result.identity.lease_id}")
            return orch.ResultConsumptionReadback(result.identity, True)

        def release(ident):
            ledger.append(f"release:{ident.lease_id}")
            self.released.append(ident)
            state["released"] = True
            # the next generation is ALREADY terminal in the very next read
            state["snapshot"] = orch.OwnerCycleSnapshot(
                active_assignment=(active_b if ident == active_a else None),
                terminal_result=(orch.TerminalResult("completed", active_b)
                                 if ident == active_a else None))

        def publish(prepared):
            ledger.append(f"publish:{prepared.issue}")
            self.published.append(prepared)

        def read_snapshot():
            ledger.append("fresh-read" if state["released"] else "read")
            return state["snapshot"]

        out = orch.drain_owner_cycles(
            read_snapshot, consume_result=consume, release_capacity=release,
            publish_successor=publish, policies_by_issue=POLICIES,
            pr_bodies_for=lambda snap: BODIES, max_cycles=5,
            deadline_seconds=30.0)

        self.assertEqual(orch.TASK_POOL_DRAINED, out.status)
        self.assertNotEqual(orch.IN_FLIGHT, out.status)
        self.assertEqual((active_a, active_b), out.released_identities)
        self.assertEqual(
            [f"consume:{LEASE_A}", f"release:{LEASE_A}", "fresh-read",
             f"consume:{LEASE_B}", f"release:{LEASE_B}", "fresh-read"],
            [item for item in ledger if item != "read"])
        self.assertEqual(1, ledger.count(f"consume:{LEASE_A}"))
        self.assertEqual(1, ledger.count(f"release:{LEASE_A}"))
        self.assertEqual(1, ledger.count(f"consume:{LEASE_B}"))
        self.assertEqual(1, ledger.count(f"release:{LEASE_B}"))
        # the buffered post-release read seeded cycle 2: exactly ONE drain read
        self.assertEqual(1, ledger.count("read"))
        self.assertEqual([], self.published)

    # 11.E/F/G fresh dependency/conflict/capacity facts override the old candidate
    def test_fresh_waiting_facts_override_old_candidate(self):
        active = identity()
        cases = (
            ({"dependencies_satisfied": False}, orch.WAITING_DEPENDENCY),
            ({"source_conflict": True}, orch.WAITING_CONFLICT),
            ({"writer_available": False}, orch.WAITING_WRITER),
        )
        for overrides, expected in cases:
            with self.subTest(expected=expected):
                self.setUp()
                fields = {
                    "control": control(issue=100),
                    "dependencies_satisfied": True,
                    "writer_available": True,
                    "writer_id": WRITER_ID,
                    "workspace_id": WORKSPACE_ID,
                    "lease_id": LEASE_ID,
                    "carrier": carrier(100),
                }
                fields.update(overrides)
                out = orch.run_owner_cycle(
                    orch.OwnerCycleSnapshot(
                        candidates=(cycle_candidate(),), active_assignment=active,
                        terminal_result=orch.TerminalResult("completed", active)),
                    consume_result=self._consume, release_capacity=self._release,
                    read_snapshot=self._fresh_reader(orch.OwnerCycleSnapshot(
                        candidates=(orch.OwnerCandidate(**fields),))),
                    publish_successor=self._publish,
                    policies_by_issue=POLICIES, pr_bodies=BODIES)
                self.assertEqual(expected, out.status)
                self.assertEqual([], self.published)

    # 11.H + 11.K the published packet uses the FRESH body basis, in the frozen order
    def test_fresh_pr_body_basis_is_used_after_release(self):
        active = identity()
        stale_body = "# stale carrier body\n"
        fresh_body = "# fresh carrier body\n"
        seen = []

        def bodies_for(snapshot):
            self.calls.append("fresh-body-read")
            seen.append(snapshot)
            return {1100: fresh_body}

        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(cycle_candidate(),), active_assignment=active,
                terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES,
            pr_bodies={1100: stale_body}, pr_bodies_for=bodies_for)
        self.assertEqual(orch.DISPATCHED, out.status)
        self.assertEqual(
            ["consume", "release", "fresh-read", "fresh-body-read", "publish"],
            self.calls)
        self.assertEqual(1, len(seen))
        self.assertEqual(fresh_body, self.published[0].expected_pr_body)
        self.assertIn(fresh_body, self.published[0].updated_pr_body)
        self.assertNotIn(stale_body, self.published[0].updated_pr_body)

    def test_fresh_body_basis_failure_publishes_no_successor(self):
        active = identity()
        def bodies_for(_snapshot):
            self.calls.append("fresh-body-read")
            raise RuntimeError("fresh body read failed")
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(
                candidates=(cycle_candidate(),), active_assignment=active,
                terminal_result=orch.TerminalResult("completed", active)),
            consume_result=self._consume, release_capacity=self._release,
            read_snapshot=self._fresh_reader(
                orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))),
            publish_successor=self._publish,
            policies_by_issue=POLICIES,
            pr_bodies={1100: "# stale carrier body\n"}, pr_bodies_for=bodies_for)
        self.assertEqual(orch.HARD_FAIL_CLOSED, out.status)
        self.assertEqual([], self.published)
        self.assertIn("FRESH_BODY_BASIS_FAILED", out.progress[-1])

    # 18. bounded cycle/deadline stop
    def test_drain_rejects_invalid_bounds_and_stops_deterministically(self):
        with self.assertRaises(orch.OwnerCycleError):
            orch.drain_owner_cycles(lambda: orch.OwnerCycleSnapshot(), max_cycles=0)
        with self.assertRaises(orch.OwnerCycleError):
            orch.drain_owner_cycles(lambda: orch.OwnerCycleSnapshot(), deadline_seconds=0)
        always_ready = orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),))
        with mock.patch.object(orch, "monotonic", side_effect=[0.0, 100.0]):
            deadline = orch.drain_owner_cycles(
                lambda: always_ready, consume_result=self._consume,
                release_capacity=self._release, publish_successor=self._publish,
                policies_by_issue=POLICIES, pr_bodies_for=lambda snapshot: BODIES,
                max_cycles=5, deadline_seconds=1.0)
        self.assertEqual(orch.HARD_FAIL_CLOSED, deadline.status)
        self.assertIn("deadline", deadline.reason)
        exhausted = orch.drain_owner_cycles(
            lambda: always_ready, consume_result=self._consume,
            release_capacity=self._release, publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies_for=lambda snapshot: BODIES,
            max_cycles=3, deadline_seconds=30.0)
        self.assertEqual(orch.HARD_FAIL_CLOSED, exhausted.status)
        self.assertEqual(3, exhausted.cycles)
        self.assertEqual(3, len(self.published))

    # 19/23. N=1 connected drain: no Human relay, serial reuse, exact release
    def test_n1_connected_drain_without_human_relay(self):
        """One physical capacity, corrected proof: the PRE-release snapshot only
        carries Result A plus a stale admissible candidate, and the real
        successor candidate B becomes visible ONLY through the post-release fresh
        read."""
        active_a = identity(lease=LEASE_A, generation=1)
        active_b = identity(lease=LEASE_B, generation=2)
        stale_issue = 999                       # admissible, must never publish
        stale = cycle_candidate(issue=stale_issue, dispatch_id="9" * 32,
                                lease_id="9" * 32, head=HEAD_B)
        successor = cycle_candidate(issue=101, dispatch_id=DISPATCH_B,
                                    lease_id=LEASE_B, head=HEAD_B)
        request = orch.ClaimRequest("claim-1", WRITER_ID, WORKSPACE_ID)
        policies = dict(POLICIES)
        policies[stale_issue] = policy()
        bodies = dict(BODIES)
        bodies[stale_issue + 1000] = "# stale carrier body\n"
        ledger = []
        current = {"snapshot": None, "released": False}

        def consume(result):
            ledger.append(f"consume:{result.identity.lease_id}")
            return orch.ResultConsumptionReadback(result.identity, True)

        def release(ident):
            ledger.append(f"release:{ident.lease_id}")
            self.released.append(ident)
            current["released"] = True
            # the next generation candidate only becomes visible NOW
            current["snapshot"] = (orch.OwnerCycleSnapshot(candidates=(successor,))
                                   if ident == active_a
                                   else orch.OwnerCycleSnapshot())

        def publish(prepared):
            ledger.append(f"publish:{prepared.issue}")
            self.published.append(prepared)
            current["released"] = False
            current["snapshot"] = orch.OwnerCycleSnapshot(
                candidates=(stale,),
                active_assignment=(active_a if prepared.issue == 100 else active_b))

        def read_snapshot():
            ledger.append("read-after-release" if current["released"] else "read")
            return current["snapshot"]

        def drain(snapshot):
            current["snapshot"] = snapshot
            return orch.drain_owner_cycles(
                read_snapshot,
                consume_result=consume, release_capacity=release,
                publish_successor=publish, policies_by_issue=policies,
                pr_bodies_for=lambda snap: bodies,
                claim_for_dispatch=lambda req, candidates: (cycle_candidate(),),
                max_cycles=4, deadline_seconds=30.0)

        # (a) Ready work but no legitimate Developer request yet
        first = drain(orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                              ready_unbound=True))
        self.assertEqual(orch.DISPATCH_REQUEST_REQUIRED, first.status)
        self.assertEqual(1, first.cycles)
        # (b) legitimate request -> temporary exact binding -> one dispatch, then
        #     IN_FLIGHT without any Human relay
        second = drain(orch.OwnerCycleSnapshot(
            candidates=(cycle_candidate(),), ready_unbound=True,
            claim_request=request))
        self.assertEqual(orch.IN_FLIGHT, second.status)
        self.assertEqual(2, second.cycles)
        self.assertEqual([100], [item.issue for item in self.published])
        # (c) active assignment without a terminal Result stays IN_FLIGHT even
        #     though a candidate is visible
        third = drain(orch.OwnerCycleSnapshot(candidates=(stale,),
                                              active_assignment=active_a))
        self.assertEqual(orch.IN_FLIGHT, third.status)
        self.assertEqual(1, third.cycles)
        self.assertEqual([100], [item.issue for item in self.published])
        # (d) exact Result A -> consume -> release -> FRESH read reveals B ->
        #     publish B on the SAME physical workspace -> IN_FLIGHT again
        fourth = drain(orch.OwnerCycleSnapshot(
            candidates=(stale,), active_assignment=active_a,
            terminal_result=orch.TerminalResult("completed", active_a)))
        self.assertEqual(orch.IN_FLIGHT, fourth.status)
        self.assertEqual(2, fourth.cycles)
        self.assertEqual((active_a,), fourth.released_identities)
        self.assertEqual([100, 101], [item.issue for item in self.published])
        # (e) exact Result B -> consume -> release -> fresh read -> truly drained
        fifth = drain(orch.OwnerCycleSnapshot(
            active_assignment=active_b,
            terminal_result=orch.TerminalResult("completed", active_b)))
        self.assertEqual(orch.TASK_POOL_DRAINED, fifth.status)
        self.assertEqual((active_b,), fifth.released_identities)

        # 11.K frozen order, mechanically: consume -> release -> fresh read ->
        # publish, with one fresh read per released Result
        self.assertEqual(
            ["publish:100",
             f"consume:{LEASE_A}", f"release:{LEASE_A}", "read-after-release",
             "publish:101",
             f"consume:{LEASE_B}", f"release:{LEASE_B}", "read-after-release"],
            [item for item in ledger
             if item.startswith(("consume", "release", "publish",
                                 "read-after-release"))])
        facts_a = self.published[0].selected.facts
        facts_b = self.published[1].selected.facts
        self.assertEqual(WORKSPACE_ID, facts_a.workspace_id)
        self.assertEqual(WORKSPACE_ID, facts_b.workspace_id)
        self.assertNotEqual(facts_a.lease_id, facts_b.lease_id)
        self.assertNotEqual(facts_a.dispatch_id, facts_b.dispatch_id)
        self.assertNotEqual(active_a.lease_id, facts_b.lease_id)
        # the successor never inherits the predecessor packet/claim identity,
        # and the stale candidate was never published
        self.assertEqual(2, len({item.packet["packet_id"]
                                 for item in self.published}))
        self.assertNotIn(stale_issue, [item.issue for item in self.published])

    # 20. readiness never provisions or mints Owner/Local Authority
    def test_readiness_projection_never_mints_authority(self):
        for name in ("provision", "provision_workspace", "mint_authority",
                     "create_lease", "create_claim", "write_receipt",
                     "create_workspace", "rotate_generation"):
            self.assertFalse(hasattr(orch, name), name)
            self.assertFalse(hasattr(wc, name), name)
        out = orch.run_owner_cycle(
            orch.OwnerCycleSnapshot(candidates=(cycle_candidate(),),
                                    ready_unbound=True, dependency_wait=True),
            publish_successor=self._publish,
            policies_by_issue=POLICIES, pr_bodies=BODIES)
        self.assertEqual(orch.DISPATCH_REQUEST_REQUIRED, out.status)
        self.assertEqual([], self.calls)
        self.assertEqual([], self.published)
        self.assertEqual([], self.released)


if __name__ == "__main__":
    unittest.main()
