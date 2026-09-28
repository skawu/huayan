from __future__ import annotations

import tempfile
import unittest
from pathlib import Path
from unittest import mock

from agent_governance import github_store as gs


class GitHubStoreRootBindingTest(unittest.TestCase):
    def test_production_store_without_root_fails_closed(self):
        with mock.patch.dict("os.environ", {gs.ENV_REPO_ROOT: ""}, clear=False):
            with self.assertRaises(gs.GitHubStoreError) as caught:
                gs.GitHubStore("demo/other")
        self.assertIn("repository root", str(caught.exception))

    def test_fake_transport_can_be_filesystem_free(self):
        store = gs.GitHubStore(
            "demo/other", transport=lambda cmd, context: {"number": 1})
        self.assertIsNone(store.repo_root)
        self.assertEqual(1, store.read_issue(1)["number"])

    def test_production_child_receives_exact_bound_cwd(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp).resolve()
            captured = []

            class Result:
                rc = 0
                stdout = '{"number": 1}'
                stderr = ""
                timed_out = False
                stalled = False
                stall_seconds = 0.0
                classification = "PASS"

            def runner(argv, **kwargs):
                captured.append((list(argv), dict(kwargs)))
                return Result()

            store = gs.GitHubStore("demo/other", repo_root=root)
            with mock.patch.object(gs.obs, "run_observable", side_effect=runner):
                self.assertEqual(1, store.read_issue(1)["number"])
            self.assertEqual(str(root), captured[0][1]["cwd"])


if __name__ == "__main__":
    unittest.main()
