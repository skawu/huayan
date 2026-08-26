"""Focused tests for the v1 execution-block contract + ready queue resolver.

V3-AT01 (#2275): valid ready, non-ready not eligible, pending gate, bad route,
explicit dependency facts (satisfied/open/unknown), missing ordered_children,
bool-as-int rejection, duplicate/malformed block, deterministic ordering.
"""
from __future__ import annotations

import copy
import json
import sys
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_execution_contract as ec


def make_block(**overrides):
    block = {
        "schema_version": 1,
        "kind": "execution-package",
        "package_id": "EP-1",
        "state": "ready",
        "priority": "P1",
        "queue_order": 100,
        "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "ordered_children": [1234, 1235],
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim",
        "owner_gate": "not-required",
        "max_rounds": 2,
        "planned_exit": "completed",
    }
    block.update(overrides)
    return block


def make_issue(number, block):
    return {"number": number, "title": "task %d" % number,
            "state": "open", "body": json.dumps({"huayan_execution": block})}


def sample_registry():
    return {"task_routes": [{"id": "governance.agent-assets"},
                            {"id": "code.cpp"}, {"id": "build.cmake"}]}


def satisfied_issue_fact(state="closed"):
    return {"type": "issue", "state": state, "satisfied": state == "closed"}


def satisfied_pr_fact(state="merged"):
    return {"type": "pr", "state": state, "satisfied": state == "merged"}


class ParseExecutionBlockTest(unittest.TestCase):

    def test_valid_block_parsed(self):
        issue = make_issue(10, make_block())
        block = ec.parse_execution_block(issue)
        self.assertEqual(block["package_id"], "EP-1")
        self.assertEqual(block["state"], "ready")

    def test_missing_marker_excluded(self):
        issue = {"number": 11, "title": "t", "state": "open", "body": "no block here"}
        with self.assertRaises(ec.ContractError):
            ec.parse_execution_block(issue)

    def test_duplicate_block_excluded(self):
        b = json.dumps({"huayan_execution": make_block()})
        issue = {"number": 12, "title": "t", "state": "open",
                 "body": b + "\n" + b}
        with self.assertRaises(ec.ContractError):
            ec.parse_execution_block(issue)

    def test_malformed_json_excluded(self):
        issue = {"number": 13, "title": "t", "state": "open",
                 "body": '{"huayan_execution": {"schema_version": }' }
        with self.assertRaises(ec.ContractError):
            ec.parse_execution_block(issue)


class ValidateSchemaTest(unittest.TestCase):

    def test_missing_field_fails_closed(self):
        block = make_block()
        del block["route"]
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_missing_ordered_children_fails_closed(self):
        block = make_block()
        del block["ordered_children"]
        with self.assertRaises(ec.ContractError) as ctx:
            ec.validate_schema(block)
        self.assertIn("ordered_children", str(ctx.exception))

    def test_wrong_type_fails_closed(self):
        block = make_block()
        block["queue_order"] = "not-an-int"
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bool_as_int_rejected(self):
        block = make_block(schema_version=True)
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bool_queue_order_rejected(self):
        block = make_block(queue_order=False)
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bool_max_rounds_rejected(self):
        block = make_block(max_rounds=True)
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bool_child_number_rejected(self):
        block = make_block(ordered_children=[1234, True])
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bool_dependency_number_rejected(self):
        block = make_block(dependencies={"issues": [True], "prs": []})
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_empty_ordered_children_rejected(self):
        block = make_block(ordered_children=[])
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_duplicate_ordered_children_rejected(self):
        block = make_block(ordered_children=[10, 10])
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_empty_package_id_rejected(self):
        block = make_block(package_id="   ")
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_unknown_dependency_key_rejected(self):
        block = make_block(dependencies={"issues": [], "prs": [], "other": []})
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bad_schema_version_fails_closed(self):
        block = make_block(schema_version=2)
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bad_state_fails_closed(self):
        block = make_block(state="in-progress")
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)

    def test_bad_owner_gate_fails_closed(self):
        block = make_block(owner_gate="approved-by-nobody")
        with self.assertRaises(ec.ContractError):
            ec.validate_schema(block)


class EligibilityTest(unittest.TestCase):

    def test_valid_ready_eligible(self):
        block = make_block()
        self.assertTrue(ec.eligible(block, sample_registry()))

    def test_defined_not_eligible(self):
        block = make_block(state="defined")
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry())

    def test_pending_gate_not_eligible(self):
        block = make_block(owner_gate="pending")
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry())

    def test_bad_route_not_eligible(self):
        block = make_block(route="no.such.route")
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry())

    def test_profile_mismatch_not_eligible(self):
        block = make_block(executor_profile="local-senior-dev")
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry(), executor_profile="local-assistant")

    def test_dependency_satisfied_eligible(self):
        block = make_block(dependencies={"issues": [9001], "prs": [9002]})
        facts = {9001: satisfied_issue_fact(), 9002: satisfied_pr_fact()}
        self.assertTrue(ec.eligible(block, sample_registry(), dependency_facts=facts))

    def test_dependency_open_fact_not_eligible(self):
        block = make_block(dependencies={"issues": [9001], "prs": []})
        facts = {9001: {"type": "issue", "state": "open", "satisfied": False}}
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry(), dependency_facts=facts)

    def test_dependency_unknown_fact_not_eligible(self):
        block = make_block(dependencies={"issues": [9001], "prs": []})
        facts = {9001: {"type": "issue", "state": "some-unknown", "satisfied": False}}
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry(), dependency_facts=facts)

    def test_dependency_missing_fact_not_eligible(self):
        block = make_block(dependencies={"issues": [9001], "prs": []})
        with self.assertRaises(ec.ContractError) as ctx:
            ec.eligible(block, sample_registry(), dependency_facts={})
        self.assertIn("no fact", str(ctx.exception))

    def test_pr_dependency_not_merged_not_eligible(self):
        block = make_block(dependencies={"issues": [], "prs": [9002]})
        facts = {9002: {"type": "pr", "state": "open", "satisfied": False}}
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, sample_registry(), dependency_facts=facts)


class ResolveTest(unittest.TestCase):

    def setUp(self):
        self.registry = sample_registry()

    def test_only_ready_candidates(self):
        issues = [
            make_issue(1, make_block(state="ready", priority="P1")),
            make_issue(2, make_block(state="defined", priority="P1")),
        ]
        res = ec.resolve(issues, self.registry)
        self.assertEqual([c["issue"] for c in res["candidates"]], [1])
        self.assertEqual(res["excluded"][0]["issue"], 2)
        self.assertIn("state=defined", res["excluded"][0]["reason"])

    def test_pending_and_bad_route_excluded(self):
        issues = [
            make_issue(1, make_block(state="ready", priority="P1")),
            make_issue(2, make_block(state="ready", priority="P1", owner_gate="pending")),
            make_issue(3, make_block(state="ready", priority="P1", route="bad.route")),
        ]
        res = ec.resolve(issues, self.registry)
        self.assertEqual([c["issue"] for c in res["candidates"]], [1])
        self.assertEqual(len(res["excluded"]), 2)
        reasons = [e["reason"] for e in res["excluded"]]
        self.assertTrue(any("pending" in r for r in reasons))
        self.assertTrue(any("bad.route" in r for r in reasons))

    def test_duplicate_block_excluded_in_resolve(self):
        dup = make_block()
        issues = [
            make_issue(1, make_block(state="ready", priority="P1")),
            make_issue(2, make_block(state="ready", priority="P1")),
            {"number": 3, "title": "dup", "state": "open",
             "body": json.dumps({"huayan_execution": dup}) * 2},
        ]
        res = ec.resolve(issues, self.registry)
        self.assertEqual(len(res["candidates"]), 2)
        self.assertEqual(len(res["excluded"]), 1)
        reasons = [e["reason"] for e in res["excluded"]]
        self.assertTrue(any("duplicate" in r for r in reasons))

    def test_dependency_open_and_unknown_excluded(self):
        issues = [
            make_issue(1, make_block(state="ready", priority="P1",
                                     dependencies={"issues": [9001], "prs": []})),
            make_issue(2, make_block(state="ready", priority="P1",
                                     dependencies={"issues": [9002], "prs": []})),
        ]
        facts = {9001: {"type": "issue", "state": "open", "satisfied": False}}
        res = ec.resolve(issues, self.registry, dependency_facts=facts)
        self.assertEqual(res["candidates"], [])
        self.assertEqual(len(res["excluded"]), 2)
        reasons = [e["reason"] for e in res["excluded"]]
        self.assertTrue(any("9001" in r and "not terminal" in r for r in reasons))
        self.assertTrue(any("9002" in r and "no fact" in r for r in reasons))

    def test_missing_ordered_children_excluded_no_crash(self):
        block = make_block()
        del block["ordered_children"]
        issues = [make_issue(1, block)]
        res = ec.resolve(issues, self.registry)
        self.assertEqual(res["candidates"], [])
        self.assertEqual(len(res["excluded"]), 1)
        self.assertIn("ordered_children", res["excluded"][0]["reason"])

    def test_bool_as_int_excluded(self):
        issues = [
            make_issue(1, make_block(state="ready", priority="P1", queue_order=True)),
            make_issue(2, make_block(state="ready", priority="P1")),
        ]
        res = ec.resolve(issues, self.registry)
        self.assertEqual([c["issue"] for c in res["candidates"]], [2])
        self.assertEqual(len(res["excluded"]), 1)
        self.assertIn("integer", res["excluded"][0]["reason"])

    def test_priority_determinism(self):
        issues = [
            make_issue(30, make_block(state="ready", priority="P2")),
            make_issue(10, make_block(state="ready", priority="P0")),
            make_issue(20, make_block(state="ready", priority="P1")),
            make_issue(40, make_block(state="ready", priority="P3")),
        ]
        res = ec.resolve(issues, self.registry)
        order = [c["issue"] for c in res["candidates"]]
        self.assertEqual(order, [10, 20, 30, 40])

    def test_queue_order_then_issue_number(self):
        issues = [
            make_issue(5, make_block(state="ready", priority="P0", queue_order=200)),
            make_issue(9, make_block(state="ready", priority="P0", queue_order=100)),
            make_issue(2, make_block(state="ready", priority="P0", queue_order=100)),
        ]
        res = ec.resolve(issues, self.registry)
        order = [c["issue"] for c in res["candidates"]]
        self.assertEqual(order, [2, 9, 5])

    def test_deterministic_on_same_snapshot(self):
        issues = [
            make_issue(3, make_block(state="ready", priority="P1")),
            make_issue(1, make_block(state="ready", priority="P0")),
            make_issue(2, make_block(state="defined", priority="P1")),
        ]
        r1 = ec.resolve(issues, self.registry)
        r2 = ec.resolve(issues, self.registry)
        self.assertEqual(r1, r2)


if __name__ == "__main__":
    unittest.main()
