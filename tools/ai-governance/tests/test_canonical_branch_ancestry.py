from __future__ import annotations

import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


START = "1" * 40
HEAD = "2" * 40


def control() -> wc.WorkControlV2:
    return wc.WorkControlV2(
        revision=3,
        work_goal_id="WG-T",
        issue=2687,
        package_id="PKG-T",
        state=wc.STATE_READY,
        dispatch_id="a" * 32,
        round=1,
        max_rounds=2,
        mode=wc.MODE_RESUME,
        priority="P1",
        queue_order=30,
        executor_profile="HR-DEV-01",
        route="governance.agent-assets",
        dependencies={"issues": []},
        base_policy="remote-main-at-claim",
        owner_gate="approved",
        planned_exit="waiting-review",
        correction=None,
    )


class CanonicalBranchAncestryTest(unittest.TestCase):
    def test_branch_head_status_reads_exact_ref_sha(self):
        ctl = control()
        branch = native_v2.canonical_branch_for(ctl)

        def gh_json(_cmd, _context):
            return [{"ref": f"refs/heads/{branch}",
                     "object": {"sha": HEAD}}]

        readable, exists, head = native_v2.branch_head_status(ctl, gh_json)
        self.assertTrue(readable)
        self.assertTrue(exists)
        self.assertEqual(HEAD, head)

    def test_resolver_input_proves_existing_branch_without_open_pr(self):
        ctl = control()
        body = wc.render_work_control(ctl)
        branch = native_v2.canonical_branch_for(ctl)
        calls: list[str] = []

        def gh_json(cmd, context):
            calls.append(context)
            endpoint = cmd[-1]
            if endpoint.endswith("/issues/2687"):
                return {"number": 2687, "body": body}
            if any("issues/2687/comments" in str(part) for part in cmd):
                return []
            if endpoint.endswith(f"matching-refs/heads/{branch}"):
                return [{"ref": f"refs/heads/{branch}",
                         "object": {"sha": HEAD}}]
            if endpoint.endswith("/branches/main"):
                return {"commit": {"sha": START}}
            if endpoint.endswith(f"compare/{START}...{HEAD}"):
                return {"status": "ahead"}
            raise AssertionError(f"unexpected gh call: {cmd!r} ({context})")

        admitted = wc.StructuralAdmissionResult(True, "SA-PASS", "", {})
        with mock.patch.object(native_v2, "fetch_open_prs",
                               return_value=(True, [])), \
             mock.patch.object(native_v2, "collect_project_admission_facts",
                               return_value=admitted):
            inp = native_v2.build_resolver_input(
                2687,
                agent_id="agent-A",
                executor_profile="HR-DEV-01",
                stage=wc.STAGE_PRE_CLAIM,
                gh_json=gh_json,
                expected_static={})

        self.assertTrue(inp.canonical_branch_exists)
        self.assertTrue(inp.ancestry_facts_readable)
        self.assertTrue(inp.ancestry_proven)
        self.assertEqual([], list(inp.open_prs))
        self.assertTrue(any("ancestry" in c for c in calls))

    def test_existing_branch_with_diverged_head_still_blocks(self):
        ctl = control()
        branch = native_v2.canonical_branch_for(ctl)

        def gh_json(cmd, _context):
            endpoint = cmd[-1]
            if endpoint.endswith(f"matching-refs/heads/{branch}"):
                return [{"ref": f"refs/heads/{branch}",
                         "object": {"sha": HEAD}}]
            if endpoint.endswith(f"compare/{START}...{HEAD}"):
                return {"status": "diverged"}
            raise AssertionError(cmd)

        readable, exists, head = native_v2.branch_head_status(ctl, gh_json)
        self.assertTrue(readable and exists)
        ancestry_readable, proven = native_v2.ancestry_status(
            START, head, gh_json)
        self.assertTrue(ancestry_readable)
        self.assertFalse(proven)


if __name__ == "__main__":
    unittest.main()
