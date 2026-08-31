from __future__ import annotations

import sys
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import bootstrap_remote_main
import self_discovery as sd


class NativeV2EntryTests(unittest.TestCase):
    def test_issue_pointer_parsing(self):
        self.assertEqual(2487, sd._issue_number("#2487"))
        self.assertEqual(2487, sd._issue_number("2487"))
        with self.assertRaises(ValueError):
            sd._issue_number("issue-2487")

    def test_generic_ready_is_native_execution(self):
        self.assertTrue(sd._is_ordinary_execution(["--request", "run current ready work"]))
        self.assertTrue(sd._is_ordinary_execution(["--ready"]))

    def test_explicit_issue_is_native_execution(self):
        self.assertTrue(sd._is_ordinary_execution(["--issue-pointer", "#2487"]))

    def test_generic_routes_only_to_remote_native_bootstrap(self):
        with mock.patch.object(bootstrap_remote_main, "main", return_value=0) as native, \
             mock.patch.object(sd._core, "main", return_value=9) as legacy:
            rc = sd.main([
                "--request", "run current ready work",
                "--profile", "local-senior-dev",
                "--agent-id", "agent-A",
                "--no-claim",
            ])
        self.assertEqual(0, rc)
        native.assert_called_once_with([
            "--profile", "local-senior-dev",
            "--agent-id", "agent-A",
            "--no-claim",
        ])
        legacy.assert_not_called()

    def test_explicit_routes_only_to_remote_native_bootstrap(self):
        with mock.patch.object(bootstrap_remote_main, "main", return_value=0) as native, \
             mock.patch.object(sd._core, "main", return_value=9) as legacy:
            rc = sd.main([
                "--issue-pointer", "#2552", "--agent-id", "agent-A",
            ])
        self.assertEqual(0, rc)
        native.assert_called_once_with(["--agent-id", "agent-A", "--issue", "2552"])
        legacy.assert_not_called()

    def test_invalid_explicit_pointer_blocks_before_bootstrap(self):
        with mock.patch.object(bootstrap_remote_main, "main", return_value=0) as native:
            rc = sd.main(["--issue-pointer", "not-an-issue", "--agent-id", "agent-A"])
        self.assertEqual(2, rc)
        native.assert_not_called()

    def test_non_writable_intake_compatibility_does_not_enter_native(self):
        with mock.patch.object(bootstrap_remote_main, "main", return_value=0) as native, \
             mock.patch.object(sd._core, "main", return_value=7) as legacy:
            rc = sd.main(["--request", "inspect metadata only"])
        self.assertEqual(7, rc)
        legacy.assert_called_once()
        native.assert_not_called()


if __name__ == "__main__":
    unittest.main()
