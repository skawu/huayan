#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused tests for the V3 final operating model (issue #2552).

Covers B1 canonical role triggers, B2 derived role views, B3 one global
Developer queue, B4 agent-global one-active-task occupancy, B5 Developer-closable
Ready gate, B6 execution closure and B7 disposable workspace release.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]  # tools/ai-governance
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_roles as nvr  # noqa: E402

HR01 = "作为产品负责人，执行当前工作"
HR02 = "作为架构负责人，执行当前工作"
HR03 = "作为项目交付负责人，执行当前工作"
HR04 = "作为工程体系负责人，执行当前工作"
HR05 = "作为质量与发布负责人，执行当前工作"
HRDEV = "作为项目高级开发工程师，执行当前工作"


class RoleTriggerRouterTest(unittest.TestCase):
    """B1: canonical phrases resolve; deprecated aliases cannot be independent."""

    def test_all_six_canonical_phrases_route(self):
        for phrase, role in (
            (HR01, "HR-01"), (HR02, "HR-02"), (HR03, "HR-03"),
            (HR04, "HR-04"), (HR05, "HR-05"), (HRDEV, "HR-DEV-01"),
        ):
            with self.subTest(phrase=phrase):
                route = nvr.route_trigger(phrase)
                self.assertTrue(route.canonical)
                self.assertFalse(route.deprecated)
                self.assertEqual(route.role, role)
                self.assertEqual(route.kind, "canonical")

    def test_phrase_embedded_in_sentence(self):
        route = nvr.route_trigger("请 " + HRDEV + " 并回报")
        self.assertTrue(route.canonical)
        self.assertEqual(route.role, "HR-DEV-01")

    def test_deprecated_aliases_marked_and_roleless(self):
        for phrase in nvr.DEPRECATED_GENERIC_TRIGGERS:
            with self.subTest(phrase=phrase):
                route = nvr.route_trigger(phrase)
                self.assertTrue(route.deprecated, phrase)
                self.assertFalse(route.canonical, phrase)
                self.assertIsNone(route.role, phrase)
                self.assertEqual(route.kind, "deprecated")

    def test_deprecated_alias_cannot_create_second_semantics(self):
        # A deprecated alias never yields a role of its own; it only normalizes.
        self.assertIsNone(nvr.resolve_role("执行当前 Ready 工作"))
        self.assertIsNone(nvr.resolve_role("执行当前 Owner 调度"))

    def test_unknown_phrase_is_none(self):
        route = nvr.route_trigger("随便说点别的")
        self.assertEqual(route.kind, "none")
        self.assertIsNone(route.role)
        self.assertFalse(route.deprecated)

    def test_non_text_input_fails_closed(self):
        for bad in (None, 123, "", "   "):
            with self.subTest(bad=bad):
                self.assertEqual(nvr.route_trigger(bad).kind, "none")

    def test_role_filter_contradiction_fails_closed(self):
        self.assertIsNone(nvr.resolve_role(HR01, "HR-04"))
        self.assertEqual(nvr.resolve_role(HR01, "HR-01"), "HR-01")

    def test_human_owner_not_autonomous(self):
        self.assertIn("HR-00", nvr.NON_AUTONOMOUS_ROLES)
        self.assertNotIn("HR-00", nvr.AUTONOMOUS_ROLES)
        self.assertIsNone(nvr.resolve_role(HR01, "HR-00"))

    def test_registry_projection_roundtrip(self):
        projection = nvr.role_trigger_projection()
        registry = {"governance_policies": {nvr.REGISTRY_TRIGGER_KEY: projection}}
        table = nvr.role_triggers_from_registry(registry)
        self.assertEqual(table, nvr.CANONICAL_ROLE_TRIGGERS)
        for phrase in nvr.CANONICAL_ROLE_TRIGGERS:
            self.assertEqual(
                nvr.route_trigger(phrase, table).role,
                nvr.CANONICAL_ROLE_TRIGGERS[phrase])

    def test_registry_projection_missing_fails_closed(self):
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_triggers_from_registry({"governance_policies": {}})
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_triggers_from_registry({})

    def test_registry_granting_non_autonomous_role_fails_closed(self):
        registry = {"governance_policies": {
            nvr.REGISTRY_TRIGGER_KEY: {
                "schema_version": nvr.ROLE_TRIGGER_SCHEMA_VERSION,
                "triggers": {HR01: "HR-00"},
            }}}
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_triggers_from_registry(registry)


class RoleQueueViewTest(unittest.TestCase):
    """B2: role views are derived read-only projections of ONE pool."""

    def _pool(self):
        return [
            {"issue": 1, "state": "ready", "primary_responsible_role": "HR-DEV-01"},
            {"issue": 2, "state": "waiting-review", "acceptance_role": "HR-05"},
            {"issue": 3, "state": "defined", "primary_responsible_role": "HR-03"},
            {"issue": 4, "state": "ready"},  # no ownership -> fail closed
        ]

    def test_developer_view_selects_ready_claim(self):
        view = nvr.role_queue_view(self._pool(), "HR-DEV-01")
        actions = {i.issue: i.action for i in view}
        self.assertEqual(actions.get(1), "claim")

    def test_missing_ownership_fails_closed(self):
        view = nvr.role_queue_view(self._pool(), "HR-DEV-01")
        blocked = [i for i in view if i.issue == 4]
        self.assertTrue(blocked)
        self.assertEqual(blocked[0].action, "blocked")
        self.assertIn("ownership", blocked[0].reason)

    def test_action_beyond_role_authority_blocked(self):
        view = nvr.role_queue_view(self._pool(), "HR-03")
        # HR-03 may schedule a defined task but must not accept/release.
        actions = {i.issue: i.action for i in view}
        self.assertEqual(actions.get(3), "ready-admission")
        self.assertNotIn(2, actions)  # waiting-review is not an HR-03 action

    def test_hr05_acceptance(self):
        view = nvr.role_queue_view(self._pool(), "HR-05")
        actions = {i.issue: i.action for i in view}
        self.assertEqual(actions.get(2), "acceptance")

    def test_strict_mode_raises_on_missing_ownership(self):
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_queue_view(self._pool(), "HR-DEV-01", strict=True)

    def test_unknown_role_rejected(self):
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_queue_view([], "HR-99")

    def test_non_autonomous_role_has_no_view(self):
        with self.assertRaises(nvr.RoleModelError):
            nvr.role_queue_view([], "HR-00")


class GlobalDeveloperQueueTest(unittest.TestCase):
    """B3: ONE global queue; role never partitions it."""

    def test_ordering_priority_then_queue_order_then_issue(self):
        pool = [
            {"issue": 9, "state": "ready", "priority": "P2", "queue_order": 1,
             "primary_responsible_role": "HR-01"},
            {"issue": 5, "state": "ready", "priority": "P0", "queue_order": 70,
             "primary_responsible_role": "HR-04"},
            {"issue": 7, "state": "ready", "priority": "P0", "queue_order": 10,
             "primary_responsible_role": "HR-03"},
            {"issue": 3, "state": "ready", "priority": "P1", "queue_order": 1,
             "primary_responsible_role": "HR-05"},
        ]
        ordered = nvr.global_developer_ready_queue(pool)
        self.assertEqual([i["issue"] for i in ordered], [7, 5, 3, 9])

    def test_non_ready_excluded(self):
        pool = [{"issue": 1, "state": "ready", "priority": "P1", "queue_order": 1},
                {"issue": 2, "state": "defined", "priority": "P0", "queue_order": 0}]
        self.assertEqual([i["issue"] for i in nvr.global_developer_ready_queue(pool)], [1])

    def test_role_source_does_not_partition_queue(self):
        pool = [
            {"issue": 2, "state": "ready", "priority": "P0", "queue_order": 5,
             "primary_responsible_role": "HR-01"},
            {"issue": 1, "state": "ready", "priority": "P0", "queue_order": 1,
             "primary_responsible_role": "HR-05"},
        ]
        ordered = nvr.global_developer_ready_queue(pool)
        self.assertEqual([i["issue"] for i in ordered], [1, 2])

    def test_missing_ordering_fields_sort_last(self):
        pool = [{"issue": 1, "state": "ready"},
                {"issue": 2, "state": "ready", "priority": "P3", "queue_order": 99}]
        ordered = nvr.global_developer_ready_queue(pool)
        self.assertEqual([i["issue"] for i in ordered], [2, 1])


class AgentOccupancyTest(unittest.TestCase):
    """B4: agent-global one-active-task invariant."""

    def test_idle_agent_is_free(self):
        occ = nvr.agent_occupancy([nvr.GenerationState(1, "p1")], "agent-a")
        self.assertEqual(occ.state, "free")
        self.assertTrue(nvr.occupancy_allows_new_claim(occ))

    def test_owning_agent_must_resume_not_claim_another(self):
        gens = [nvr.GenerationState(10, "p10", "agent-a", False),
                nvr.GenerationState(11, "p11")]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "own")
        self.assertEqual(occ.issues, (10,))
        self.assertFalse(nvr.occupancy_allows_new_claim(occ))

    def test_higher_priority_task_does_not_override_own(self):
        queue = [{"issue": 99, "state": "ready"}, {"issue": 10, "state": "ready"}]
        occ = nvr.AgentOccupancy("own", (10,), "resume")
        chosen = nvr.select_for_agent(queue, occ)
        self.assertIsNotNone(chosen)
        self.assertEqual(chosen["issue"], 10)

    def test_waiting_review_releases_ownership(self):
        gens = [nvr.GenerationState(10, "p10", "agent-a", True)]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "released")
        self.assertTrue(nvr.occupancy_allows_new_claim(occ))
        queue = [{"issue": 99, "state": "ready"}]
        self.assertEqual(nvr.select_for_agent(queue, occ)["issue"], 99)

    def test_duplicate_same_agent_occupancy_is_breach(self):
        gens = [nvr.GenerationState(10, "p10", "agent-a", False),
                nvr.GenerationState(11, "p11", "agent-a", False)]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "breach")
        self.assertEqual(occ.issues, (10, 11))
        self.assertFalse(nvr.occupancy_allows_new_claim(occ))
        self.assertIsNone(nvr.select_for_agent([{"issue": 1}], occ))

    def test_released_generation_does_not_count_as_active(self):
        # live-acceptance finding (#2552): one released + one active generation
        # must be OWN of the active task, never breach.
        gens = [nvr.GenerationState(10, "p10", "agent-a", True),
                nvr.GenerationState(11, "p11", "agent-a", False)]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "own")
        self.assertEqual(occ.issues, (11,))
        self.assertTrue(nvr.occupancy_allows_new_claim(occ) is False)

    def test_only_released_generations_free_the_agent(self):
        gens = [nvr.GenerationState(10, "p10", "agent-a", True),
                nvr.GenerationState(11, "p11", "agent-a", True)]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "released")
        self.assertTrue(nvr.occupancy_allows_new_claim(occ))

    def test_other_agent_claim_does_not_occupy_me(self):
        gens = [nvr.GenerationState(10, "p10", "agent-b", False)]
        self.assertEqual(nvr.agent_occupancy(gens, "agent-a").state, "free")

    def test_foreign_result_does_not_release_my_occupancy(self):
        gens = [nvr.GenerationState(10, "p10", "agent-a", False),
                nvr.GenerationState(10, "p10", "agent-b", True)]
        occ = nvr.agent_occupancy(gens, "agent-a")
        self.assertEqual(occ.state, "own")

    def test_empty_agent_id_fails_closed(self):
        for bad in ("", "   ", None):
            with self.subTest(bad=bad):
                with self.assertRaises(nvr.RoleModelError):
                    nvr.agent_occupancy([], bad)

    def test_restart_reconstructs_occupancy_from_facts_only(self):
        controls = [{"issue": 10, "package_id": "p10"}]
        claims = {10: [{"agent_id": "agent-a", "package_id": "p10"}]}
        results = {10: []}

        def arbitrate(items):
            return items[-1] if items else None

        states = nvr.build_generation_states(
            controls, claims_by_issue=claims, results_by_issue=results,
            arbitrate=arbitrate)
        occ = nvr.agent_occupancy(states, "agent-a")
        self.assertEqual(occ.state, "own")
        self.assertEqual(occ.issues, (10,))

    def test_result_from_winner_marks_release(self):
        controls = [{"issue": 10, "package_id": "p10"}]
        claims = {10: [{"agent_id": "agent-a", "package_id": "p10"}]}
        results = {10: [{"agent_id": "agent-a", "status": "waiting-review"}]}
        states = nvr.build_generation_states(
            controls, claims_by_issue=claims, results_by_issue=results,
            arbitrate=lambda items: items[-1] if items else None)
        self.assertEqual(nvr.agent_occupancy(states, "agent-a").state, "released")


class DeveloperClosableGateTest(unittest.TestCase):
    """B5: static Developer Closure fact gates Ready admission."""

    def _contract(self, **over):
        base = {
            "work_type": "AtomicTask",
            "execution_roles": ["HR-DEV-01"],
            "developer_closure": "Result v2 / waiting-review",
            "work_goal_id": "WG-1",
            "route": "docs.formal",
            "owner_gate": "approved",
            "max_rounds": 1,
        }
        base.update(over)
        return base

    def test_closable_contract_passes(self):
        ok, reason = nvr.developer_closable(self._contract())
        self.assertTrue(ok)
        self.assertEqual(reason, "developer-closable")

    def test_non_atomic_type_blocked(self):
        ok, reason = nvr.developer_closable(self._contract(work_type="Epic"))
        self.assertFalse(ok)
        self.assertIn("Atomic", reason)

    def test_zero_or_multiple_execution_roles_blocked(self):
        ok, _ = nvr.developer_closable(self._contract(execution_roles=[]))
        self.assertFalse(ok)
        ok, _ = nvr.developer_closable(
            self._contract(execution_roles=["HR-DEV-01", "HR-04"]))
        self.assertFalse(ok)

    def test_non_developer_role_blocked(self):
        ok, reason = nvr.developer_closable(self._contract(execution_roles=["HR-04"]))
        self.assertFalse(ok)
        self.assertIn("HR-DEV-01", reason)

    def test_missing_closure_statement_blocked(self):
        contract = self._contract()
        del contract["developer_closure"]
        ok, reason = nvr.developer_closable(contract)
        self.assertFalse(ok)
        self.assertIn("developer_closure", reason)

    def test_drifted_closure_statement_blocked(self):
        ok, _ = nvr.developer_closable(
            self._contract(developer_closure="Result v1 / done"))
        self.assertFalse(ok)

    def test_ambiguous_static_fact_blocked(self):
        for key in ("work_goal_id", "route", "owner_gate", "max_rounds"):
            with self.subTest(key=key):
                ok, reason = nvr.developer_closable(self._contract(**{key: ""}))
                self.assertFalse(ok)
                self.assertIn(key, reason)

    def test_unreadable_contract_blocked(self):
        for bad in (None, "text", 42):
            with self.subTest(bad=bad):
                ok, _ = nvr.developer_closable(bad)
                self.assertFalse(ok)

    def test_closure_is_not_a_work_control_field(self):
        # Static authoring fact only: Work Control v2 keeps its 19-field surface.
        self.assertNotIn("developer_closure", ("state", "action", "round"))
        self.assertEqual(nvr.DEVELOPER_CLOSURE_STATEMENT, "Result v2 / waiting-review")


class ExecutionClosureTest(unittest.TestCase):
    """B6: execution must run through to waiting-review."""

    def test_full_chain_passes(self):
        ok, reason = nvr.execution_closure_progress(list(nvr.EXECUTION_CLOSURE_CHAIN))
        self.assertTrue(ok)
        self.assertEqual(reason, "closure-complete")

    def test_selection_only_return_fails(self):
        ok, reason = nvr.execution_closure_progress(["Claim", "isolated workspace"])
        self.assertFalse(ok)
        self.assertIn("waiting-review", reason)

    def test_out_of_order_fails(self):
        ok, _ = nvr.execution_closure_progress(["Claim", "commit", "implementation"])
        self.assertFalse(ok)

    def test_unknown_step_fails(self):
        ok, _ = nvr.execution_closure_progress(["Claim", "freestyle", "waiting-review"])
        self.assertFalse(ok)

    def test_empty_trace_fails(self):
        ok, _ = nvr.execution_closure_progress([])
        self.assertFalse(ok)


class WorkspaceReleaseTest(unittest.TestCase):
    """B7: disposable workspace release is fail-closed."""

    SHA = "a" * 40

    def test_clean_and_equal_releases(self):
        decision = nvr.workspace_release_decision(
            clean=True, local_head=self.SHA, remote_head=self.SHA,
            result_readback_ok=True)
        self.assertTrue(decision.allowed)

    def test_dirty_blocked(self):
        decision = nvr.workspace_release_decision(
            clean=False, local_head=self.SHA, remote_head=self.SHA,
            result_readback_ok=True)
        self.assertFalse(decision.allowed)
        self.assertIn("dirty", decision.reason)

    def test_ahead_or_diverged_blocked(self):
        decision = nvr.workspace_release_decision(
            clean=True, local_head=self.SHA, remote_head="b" * 40,
            result_readback_ok=True)
        self.assertFalse(decision.allowed)
        self.assertIn("remote head", decision.reason)

    def test_unreadable_head_blocked(self):
        for local, remote in ((None, self.SHA), (self.SHA, None), ("", "")):
            with self.subTest(local=local, remote=remote):
                decision = nvr.workspace_release_decision(
                    clean=True, local_head=local, remote_head=remote,
                    result_readback_ok=True)
                self.assertFalse(decision.allowed)

    def test_unproven_readback_blocked(self):
        decision = nvr.workspace_release_decision(
            clean=True, local_head=self.SHA, remote_head=self.SHA,
            result_readback_ok=False)
        self.assertFalse(decision.allowed)
        self.assertIn("read-back", decision.reason)

    def test_case_insensitive_sha_comparison(self):
        decision = nvr.workspace_release_decision(
            clean=True, local_head=self.SHA.upper(), remote_head=self.SHA,
            result_readback_ok=True)
        self.assertTrue(decision.allowed)


if __name__ == "__main__":
    unittest.main()
