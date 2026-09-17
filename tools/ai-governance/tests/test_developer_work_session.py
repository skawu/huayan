from __future__ import annotations

import sys
import unittest
from pathlib import Path
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_continuation as nvc  # noqa: E402


def decision(issue: int, dispatch: int) -> dict:
    return {
        "kind": "EXECUTE",
        "control": SimpleNamespace(
            issue=issue,
            dispatch_id=f"{dispatch:032x}",
        ),
    }


class DeveloperWorkSessionTest(unittest.TestCase):
    def test_nine_distinct_tasks_drain_in_one_trigger(self):
        queue = [decision(i, i) for i in range(1, 10)]
        claimed: list[int] = []
        executed: list[int] = []

        def resolver():
            return queue.pop(0) if queue else {"kind": "QUEUE-EMPTY"}

        report = nvc.session_loop(
            resolver=resolver,
            claim_appender=lambda d: claimed.append(d["control"].issue),
            executor=lambda d: (
                executed.append(d["control"].issue)
                or {"code": "RESULT-PUBLISHED"}),
            result_releaser=lambda _report: True,
        )

        self.assertTrue(report["ok"])
        self.assertTrue(report["queue_empty"])
        self.assertEqual(list(range(1, 10)), claimed)
        self.assertEqual(list(range(1, 10)), executed)
        self.assertEqual(9, len(report["executed"]))

    def test_repeated_generation_fails_closed_as_no_progress(self):
        same = decision(7, 7)
        claimed: list[int] = []

        report = nvc.session_loop(
            resolver=lambda: same,
            claim_appender=lambda d: claimed.append(d["control"].issue),
            executor=lambda _d: {"code": "RESULT-PUBLISHED"},
            result_releaser=lambda _report: True,
        )

        self.assertFalse(report["ok"])
        self.assertFalse(report["queue_empty"])
        self.assertEqual("BLOCK", report["stopped"]["kind"])
        self.assertEqual("B-NO-CANONICAL-PROGRESS",
                         report["stopped"]["code"])
        self.assertEqual([7], claimed,
                         "repeated generation must be blocked before second Claim")

    def test_explicit_budget_is_fail_closed_not_normal_skip(self):
        queue = [decision(1, 1), decision(2, 2)]

        report = nvc.session_loop(
            resolver=lambda: queue.pop(0),
            claim_appender=lambda _d: None,
            executor=lambda _d: {"code": "RESULT-PUBLISHED"},
            result_releaser=lambda _report: True,
            max_tasks=1,
        )

        self.assertFalse(report["ok"])
        self.assertFalse(report["queue_empty"])
        self.assertEqual("BLOCK", report["stopped"]["kind"])
        self.assertEqual("B-SESSION-BUDGET", report["stopped"]["code"])
        self.assertNotEqual("MAX-TASKS", report["stopped"]["code"])

    def test_execute_without_generation_binding_fails_closed(self):
        report = nvc.session_loop(
            resolver=lambda: {"kind": "EXECUTE", "control": object()},
            claim_appender=lambda _d: self.fail("must not Claim unbound generation"),
            executor=lambda _d: {},
            result_releaser=lambda _report: True,
        )
        self.assertFalse(report["ok"])
        self.assertEqual("B-SESSION-GENERATION-UNBOUND",
                         report["stopped"]["code"])


if __name__ == "__main__":
    unittest.main()
