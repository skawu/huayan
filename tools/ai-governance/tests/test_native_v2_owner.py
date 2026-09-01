from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_owner as adapter  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as owner  # noqa: E402


def issue_body(**over):
    lines = [
        "Parent WBS: #3", "Programme: #2548", "Product Stage: V0.0",
        "Product Version: V0.0.0.0", "Work Type: AtomicTask", "Priority: P0",
        "Primary Responsible Role: HR-04", "Execution Role: HR-DEV-01",
        "Acceptance Role: HR-05", "Max Rounds: 2 semantic rounds",
        "Work Goal ID: `WG-X`", "", "## goal", "implement things",
    ]
    return "\n".join(lines)


def issue_data(body=None, number=7):
    return {"number": number, "state": "open",
            "body": body if body is not None else issue_body()}


class StaticFactsTest(unittest.TestCase):
    def test_parse_static_facts(self):
        facts = adapter.parse_static_facts(issue_data())
        self.assertEqual(7, facts["issue"])
        self.assertEqual("AtomicTask", facts["work_type"])
        self.assertEqual("V0.0", facts["product_stage"])
        self.assertEqual("V0.0.0.0", facts["product_version"])
        self.assertEqual(3, facts["parent_issue"])
        self.assertEqual("WG-X", facts["work_goal_id"])
        self.assertEqual(2, facts["max_rounds"])

    def test_missing_required_fact_fails_closed(self):
        body = issue_body().replace("Work Type: AtomicTask\n", "")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "work_type"):
            adapter.parse_static_facts(issue_data(body=body))

    def test_unparsable_parent_fails_closed(self):
        body = issue_body().replace("Parent WBS: #3", "Parent WBS: broken")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Parent WBS"):
            adapter.parse_static_facts(issue_data(body=body))


class StructuralAdmissionWiringTest(unittest.TestCase):
    def _collected(self, **over):
        base = dict(issue=7, project_number=2, item_count=1,
                    work_type="AtomicTask", product_stage="V0.0",
                    product_version="V0.0.0.0", parent_issue=3,
                    parent_item_count=1, github_parent_number=3)
        base.update(over)
        return adapter.ready_admission.ProjectAdmissionFacts(**base)

    def test_admission_uses_collected_facts_not_hardcode(self):
        facts = adapter.parse_static_facts(issue_data())
        facts["owner_gate"] = "not-required"
        with mock.patch.object(adapter.ready_admission,
                               "collect_project_admission",
                               return_value=self._collected()) as collect:
            gate = adapter.structural_admission_for(facts)
        self.assertTrue(gate.ok, gate.reason)
        collect.assert_called_once()

    def test_admission_blocks_on_project_drift(self):
        facts = adapter.parse_static_facts(issue_data())
        facts["owner_gate"] = "not-required"
        with mock.patch.object(adapter.ready_admission,
                               "collect_project_admission") as collect:
            collect.return_value = self._collected(item_count=0)
            gate = adapter.structural_admission_for(facts)
        self.assertFalse(gate.ok)
        self.assertEqual("SA-ITEM-NOT-EXACTLY-ONCE", gate.code)


class ActionTransactionTest(unittest.TestCase):
    def _args(self, **over):
        argv = ["--issue", "7", "--action", "block"]
        ns = adapter.build_parser().parse_args(argv)
        for k, v in over.items():
            setattr(ns, k, v)
        return ns

    def test_block_full_transaction_with_readback(self):
        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=1, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        store = {"body": issue_body()}

        def read(i, g):
            return issue_data(body=store["body"])

        def patch(i, b, g):
            store["body"] = b
            return {"number": i, "body": b}

        with mock.patch.object(adapter, "read_issue", read), \
                mock.patch.object(adapter, "patch_issue_body", patch), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            ready_report = adapter.run(self._args(
                action="ready", owner_gate="not-required", package_id="PKG-7"))
            self.assertTrue(ready_report["ok"])
            report = adapter.run(self._args())
        self.assertTrue(report["ok"])
        self.assertEqual("blocked", report["state"])
        self.assertEqual(2, report["revision"])

    def test_ready_publication_via_adapter(self):
        args = self._args(action="ready", owner_gate="not-required",
                          package_id="PKG-7")
        facts_store = {"body": issue_body()}

        def read(i, g):
            return issue_data(body=facts_store["body"])

        def patch(i, b, g):
            facts_store["body"] = b
            return {"number": i, "body": b}

        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=1, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        with mock.patch.object(adapter, "read_issue", read), \
                mock.patch.object(adapter, "patch_issue_body", patch), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            report = adapter.run(args)
        self.assertTrue(report["ok"])
        self.assertEqual("ready", report["state"])
        self.assertEqual(1, report["revision"])
        # exact readback: body now carries exactly one WC block
        control, code, diag = wc.parse_work_control(facts_store["body"])
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(wc.STATE_READY, control.state)
        self.assertEqual("not-required", control.owner_gate)

    def test_ready_blocked_by_structural_admission(self):
        args = self._args(action="ready", owner_gate="not-required",
                          package_id="PKG-7")
        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=0, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        with mock.patch.object(adapter, "read_issue",
                               lambda i, g: issue_data()), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "SA-ITEM-NOT-EXACTLY-ONCE"):
                adapter.run(args)

    def test_resume_requires_owner_round_policy(self):
        with mock.patch.object(adapter, "read_issue",
                               lambda i, g: issue_data()):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "round-policy"):
                adapter.run(self._args(action="resume"))

    def test_no_hardcoded_issue_dependency(self):
        source = Path(adapter.__file__).read_text(encoding="utf-8")
        self.assertNotIn("2557", source)


if __name__ == "__main__":
    unittest.main()
