#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused Q14 wiring tests: Developer-Closable admission gate inside the
Ready-queue resolver (fail-closed, role-aware, queue continues)."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_roles as nvr  # noqa: E402
import self_discovery_core as sdc  # noqa: E402

MARKER = "<!-- huayan-execution:v1 -->"


def _issue(number, *, work_type="AtomicTask", execution_role="HR-DEV-01",
           closure="Result v2 / waiting-review", goal="WG-1", state="ready"):
    body = f"""# task {number}

Work Type: {work_type}
Execution Role: {execution_role}
Developer Closure: {closure}

{MARKER}
```json
{{"huayan_execution": {{"schema_version": 2, "state": "{state}",
  "work_goal_id": "{goal}", "issue": {number}, "package_id": "P{number}",
  "priority": "P0", "queue_order": 10, "route": "governance.agent-assets",
  "dependencies": {{"issues": [], "prs": []}},
  "owner_gate": "approved", "max_rounds": 1, "round": 1,
  "mode": "fresh", "executor_profile": "none", "base_policy": "remote-main-at-claim",
  "planned_exit": "completed", "correction": null}}}}
```"""
    return {"number": number, "body": body, "state": "open"}


def _candidate(number):
    return {"issue": number, "package_id": f"P{number}", "priority": "P0",
            "queue_order": 10}


class StaticContractTest(unittest.TestCase):
    def test_parses_all_three_body_facts(self):
        contract = nvr.static_developer_contract(_issue(1))
        self.assertEqual(contract["work_type"], "AtomicTask")
        self.assertEqual(contract["execution_role"], "HR-DEV-01")
        self.assertEqual(contract["developer_closure"], "Result v2 / waiting-review")
        self.assertEqual(contract["work_goal_id"], "WG-1")

    def test_missing_body_fact_is_absent_not_guessed(self):
        issue = _issue(2)
        issue["body"] = issue["body"].replace("Developer Closure: "
                                              "Result v2 / waiting-review\n", "")
        contract = nvr.static_developer_contract(issue)
        self.assertNotIn("developer_closure", contract)

    def test_unreadable_issue_fails_closed(self):
        self.assertEqual(nvr.static_developer_contract(None), {})
        self.assertEqual(nvr.static_developer_contract({"number": 3}), {})


class Q14AdmissionWiringTest(unittest.TestCase):
    """select_next_package with request_role=HR-DEV-01 enforces the gate."""

    def _resolve(self, cands, excluded=None):
        return {"candidates": cands, "excluded": excluded or []}

    def test_closable_candidate_selected(self):
        issues = [_issue(11)]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(11)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-DEV-01")
        self.assertEqual(nxt["issue"], 11)
        self.assertEqual(resolved["excluded"], [])

    def test_non_atomic_candidate_excluded_queue_continues(self):
        issues = [_issue(12, work_type="Epic"), _issue(13)]
        with mock.patch.object(sdc.ec, "resolve", return_value=self._resolve(
                [_candidate(12), _candidate(13)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-DEV-01")
        self.assertEqual(nxt["issue"], 13)
        self.assertEqual(len(resolved["excluded"]), 1)
        self.assertIn("not an executable Atomic Task",
                      resolved["excluded"][0]["reason"])
        # the downstream claim loop iterates resolved["candidates"] -- the
        # gated-out candidate must be gone from it (regression: a gated-out
        # Epic was claimed because only the local list was filtered).
        self.assertEqual([c["issue"] for c in resolved["candidates"]], [13])

    def test_wrong_execution_role_excluded(self):
        issues = [_issue(14, execution_role="HR-04")]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(14)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-DEV-01")
        self.assertIsNone(nxt)
        self.assertIn("HR-04", resolved["excluded"][0]["reason"])

    def test_missing_closure_statement_excluded(self):
        issues = [_issue(15, closure="done when done")]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(15)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-DEV-01")
        self.assertIsNone(nxt)
        self.assertIn("developer_closure", resolved["excluded"][0]["reason"])

    def test_gate_not_applied_to_other_roles(self):
        issues = [_issue(16, work_type="Epic")]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(16)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-04")
        self.assertEqual(nxt["issue"], 16)
        self.assertEqual(resolved["excluded"], [])

    def test_gate_not_applied_without_role(self):
        issues = [_issue(17, work_type="Epic")]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(17)])):
            nxt, _ = sdc.select_next_package(issues, {}, {})
        self.assertEqual(nxt["issue"], 17)

    def test_all_candidates_gated_out_is_clean_exit(self):
        issues = [_issue(18, closure=None)]
        with mock.patch.object(sdc.ec, "resolve",
                               return_value=self._resolve([_candidate(18)])):
            nxt, resolved = sdc.select_next_package(
                issues, {}, {}, request_role="HR-DEV-01")
        self.assertIsNone(nxt)
        self.assertEqual(len(resolved["excluded"]), 1)


if __name__ == "__main__":
    unittest.main()
