"""#2687 R2: Owner Pending Intake is bounded in TOTAL remote requests.

The acceptance metric is total remote request count, not just list-call count.
These fixtures drive a large OPEN queue containing mostly NON-actionable Issues
and assert that:

  * non-actionable Issues cost zero per-Issue detail GETs and zero comment reads;
  * a large pool of SETTLED Native-v2 tasks costs zero comment reads (stage-1
    projection), so comment reads never grow one-per-task;
  * actionable tasks cost exactly one comment read each;
  * enumeration stays page-bounded as the queue grows;
  * the comment-read bound fails closed BEFORE issuing any read.

Zero live network: every case injects fake readers.
"""

from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_v2  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

DISPATCH = "d" * 32


def _task_body(issue: int, state: str = "ready") -> str:
    control = wc.WorkControlV2(
        revision=1, work_goal_id=f"WG-{issue}", issue=issue,
        package_id=f"PKG-{issue}", state=state, dispatch_id=DISPATCH,
        round=1, max_rounds=2, mode="fresh", priority="P1",
        queue_order=issue, executor_profile="HR-DEV-01",
        route="governance.agent-assets", base_policy="fresh",
        owner_gate="not-required", planned_exit="result", dependencies={})
    return "# task\n\nParent WBS: #1\n\n" + wc.render_work_control(control)


class _Counter:
    def __init__(self):
        self.list_calls = 0
        self.issue_reads = 0
        self.comment_reads = 0

    @property
    def total(self) -> int:
        return self.list_calls + self.issue_reads + self.comment_reads


def _endpoint(cmd) -> str:
    """The API endpoint token in a gh argv (flags/values skipped)."""
    for token in cmd:
        if str(token).startswith("repos/"):
            return str(token)
    raise AssertionError(f"no endpoint in argv: {cmd}")


def _scan(entries, *, per_page: int = 100, max_comment_reads=None):
    """entries: list of (number, body) pairs."""
    counter = _Counter()
    pool = [{"number": n, "body": b} for n, b in entries]

    def gh_json(cmd, context):
        path = _endpoint(cmd)
        if "issues?state=open" not in path:
            raise AssertionError(f"unexpected endpoint: {cmd}")
        counter.list_calls += 1
        page = int(path.rsplit("page=", 1)[-1])
        start = (page - 1) * per_page
        return pool[start:start + per_page]

    def read_issue(issue):
        counter.issue_reads += 1
        return next(item for item in pool if item["number"] == issue)

    def read_comments(issue):
        counter.comment_reads += 1
        return []

    items = owner_v2.scan(gh_json, read_issue, read_comments,
                          max_comment_reads=max_comment_reads)
    return counter, items


class OwnerIntakeBoundsTest(unittest.TestCase):
    def test_non_actionable_issues_cost_no_detail_or_comment_reads(self):
        for n_plain in (0, 50, 250):
            with self.subTest(n_plain=n_plain):
                entries = [(90000 + i, "just a normal issue")
                           for i in range(n_plain)]
                counter, items = _scan(entries)
                self.assertEqual([], items)
                self.assertEqual(0, counter.issue_reads,
                                 "enumeration must not GET each open Issue")
                self.assertEqual(0, counter.comment_reads)
                self.assertLessEqual(counter.list_calls,
                                     max(1, n_plain // 100 + 1))

    def test_settled_native_v2_tasks_cost_zero_comment_reads(self):
        """A large pool of terminal tasks must not cost one read per task."""
        for n in (1, 30, 200):
            with self.subTest(n=n):
                entries = [(1000 + i, _task_body(1000 + i, state="completed"))
                           for i in range(n)]
                counter, items = _scan(entries)
                self.assertEqual([], items,
                                 "terminal tasks need no Owner action")
                self.assertEqual(0, counter.comment_reads,
                                 "stage-1 projection must settle terminal tasks")
                self.assertEqual(0, counter.issue_reads)
                self.assertLessEqual(counter.total, max(1, n // 100 + 1),
                                     "total reads must stay page-bounded")

    def test_comment_reads_do_not_grow_one_per_task(self):
        """The core A assertion: reads grow with CANDIDATES, not with tasks."""
        settled, candidates = 300, 2
        entries = [(1000 + i, _task_body(1000 + i, state="cancelled"))
                   for i in range(settled)]
        entries += [(5000 + i, _task_body(5000 + i, state="ready"))
                    for i in range(candidates)]
        counter, items = _scan(entries)
        self.assertEqual(candidates, len(items))
        self.assertEqual(candidates, counter.comment_reads,
                         f"{settled} settled tasks must not add comment reads")
        self.assertLess(counter.comment_reads, settled,
                        "comment reads must not scale with the task pool")

    def test_enumeration_is_page_bounded_in_total_requests(self):
        counter, _ = _scan([(90000 + i, "plain") for i in range(250)])
        self.assertLessEqual(counter.total, 4,
                             f"expected a page-bounded walk, got {counter.total}")

    def test_actionable_tasks_cost_exactly_one_comment_read_each(self):
        for n_tasks in (1, 3):
            with self.subTest(n_tasks=n_tasks):
                entries = [(90000 + i, "plain") for i in range(200)]
                entries += [(1000 + i, _task_body(1000 + i, state="blocked"))
                            for i in range(n_tasks)]
                counter, items = _scan(entries)
                self.assertEqual(n_tasks, len(items))
                self.assertEqual(n_tasks, counter.comment_reads)
                self.assertEqual(0, counter.issue_reads)

    def test_detail_reads_are_never_issued_during_enumeration(self):
        entries = [(90000 + i, "plain") for i in range(300)]
        entries += [(1000 + i, _task_body(1000 + i, state="needs-decision"))
                    for i in range(2)]
        counter, items = _scan(entries)
        self.assertEqual(2, len(items))
        self.assertEqual(0, counter.issue_reads,
                         "stage 1 must derive facts from the list payload")

    def test_comment_bound_fails_closed_before_reading(self):
        calls = {"n": 0}
        reads = {"n": 0}
        pages = {
            1: [{"number": 100 + i, "body": _task_body(100 + i, state="ready")}
                for i in range(100)],
            2: [{"number": 200 + i, "body": _task_body(200 + i, state="ready")}
                for i in range(50)],
        }

        def gh_json(cmd, context):
            calls["n"] += 1
            return pages.get(int(_endpoint(cmd).rsplit("page=", 1)[-1]), [])

        def read_comments(issue):
            reads["n"] += 1
            return []

        with self.assertRaises(owner_v2.OwnerScanError) as ctx:
            owner_v2.scan(gh_json, lambda i: {}, read_comments,
                          max_comment_reads=2)
        self.assertIn("exceed the bound", str(ctx.exception))
        self.assertEqual(0, reads["n"],
                         "the bound must fail closed before any read is issued")

    def test_non_advancing_cursor_fails_closed(self):
        def gh_json(cmd, context):
            return [{"number": 1, "body": ""}] * 100

        with self.assertRaises(owner_v2.OwnerScanError):
            owner_v2.scan(gh_json, lambda i: {}, lambda i: [])

    def test_unreadable_page_fails_closed(self):
        def gh_json(cmd, context):
            return {"not": "a list"}

        with self.assertRaises(owner_v2.OwnerScanError):
            owner_v2.scan(gh_json, lambda i: {}, lambda i: [])


if __name__ == "__main__":
    unittest.main()
