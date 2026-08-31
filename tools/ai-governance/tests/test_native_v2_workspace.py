from __future__ import annotations

from pathlib import Path
import unittest
from unittest import mock

import native_v2_workspace as ws


class WorkspaceTests(unittest.TestCase):
    def test_unsafe_branch_is_rejected_before_git_mutation(self):
        with self.assertRaises(ws.WorkspaceError):
            ws._branch_ref("../bad branch")

    def test_resume_requires_existing_remote_branch(self):
        fake = mock.Mock(returncode=1, stdout="", stderr="")
        with mock.patch.object(ws, "_fetch"), \
             mock.patch.object(ws, "_worktrees", return_value=[]), \
             mock.patch.object(Path, "exists", return_value=False), \
             mock.patch.object(ws, "_run", return_value=fake):
            with self.assertRaises(ws.WorkspaceError):
                ws.materialize(
                    "/repo", issue=2552, branch="chore/task-2552",
                    start_sha="a" * 40, mode="resume", branch_exists=False)

    def test_remote_branch_inventory_fails_closed_on_invalid_sha(self):
        fake = mock.Mock(returncode=0, stdout="not-a-sha\trefs/heads/chore/task-2552\n", stderr="")
        with mock.patch.object(ws, "_run", return_value=fake):
            with self.assertRaises(ws.WorkspaceError):
                ws.remote_branch_exists("/repo", "chore/task-2552")

    def test_fresh_new_workspace_requires_claim_start_head(self):
        calls = []
        def run(cmd, cwd=None, check=True):
            calls.append(list(cmd))
            if cmd[:4] == ["git", "show-ref", "--verify", "--quiet"]:
                return mock.Mock(returncode=1, stdout="", stderr="")
            if cmd[:2] == ["git", "rev-parse"]:
                return mock.Mock(returncode=0, stdout="a" * 40 + "\n", stderr="")
            if cmd[:3] == ["git", "status", "--porcelain"]:
                return mock.Mock(returncode=0, stdout="", stderr="")
            return mock.Mock(returncode=0, stdout="", stderr="")
        with mock.patch.object(ws, "_fetch"), \
             mock.patch.object(ws, "_worktrees", return_value=[]), \
             mock.patch.object(Path, "exists", return_value=False), \
             mock.patch.object(ws, "_run", side_effect=run):
            ctx = ws.materialize(
                "/repo", issue=2552, branch="chore/task-2552",
                start_sha="a" * 40, mode="fresh", branch_exists=False)
        self.assertFalse(ctx.reused)
        self.assertEqual("a" * 40, ctx.head_sha)
        flattened = [" ".join(c) for c in calls]
        self.assertTrue(any("worktree add -b chore/task-2552" in c for c in flattened))


if __name__ == "__main__":
    unittest.main()
