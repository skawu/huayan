from __future__ import annotations

import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from check_atomic_issue import check_text as check_issue_text

_BASE_ISSUE = """## 目标

实现工作收口最小收敛机制。

## 允许修改范围

AGENTS.md 指针 + autonomous-execution.md A~D + checkers。

## 禁止修改范围

Registry/Route/Profile/Skill 不变。

## 验收标准

- Root bytes <= 8500
- Work Closure 机制在 Rule 中

## 依赖

无

## 停止条件

Max Rounds 超限即停。

Classification: atomic-task
Claimability: claimable
Route ID: governance.agent-assets
Validation profile: governance.atomic-task
Owner Gate: not-required
Next action: claim
"""


class AtomicIssueWorkClosureTest(unittest.TestCase):
    def test_max_rounds_valid_passes(self):
        issue = _BASE_ISSUE + "\nMax Rounds: 5\n"
        reporter = check_issue_text(issue, source="<issue>")
        self.assertNotIn("G030", [d.code for d in reporter.items if d.severity == "ERROR"])

    def test_max_rounds_too_high_fails(self):
        issue = _BASE_ISSUE + "\nMax Rounds: 7\n"
        reporter = check_issue_text(issue, source="<issue>")
        codes = [d.code for d in reporter.items if d.severity == "ERROR"]
        self.assertIn("G030", codes)

    def test_max_rounds_non_integer_fails(self):
        issue = _BASE_ISSUE + "\nMax Rounds: many\n"
        reporter = check_issue_text(issue, source="<issue>")
        codes = [d.code for d in reporter.items if d.severity == "ERROR"]
        self.assertIn("G030", codes)

    def test_dod_empty_fails(self):
        issue = _BASE_ISSUE.replace(
            "## 验收标准\n\n- Root bytes <= 8500\n- Work Closure 机制在 Rule 中\n",
            "## 验收标准\n\n",
        )
        reporter = check_issue_text(issue, source="<issue>")
        codes = [d.code for d in reporter.items if d.severity == "ERROR"]
        self.assertIn("G031", codes)


if __name__ == "__main__":
    unittest.main()
