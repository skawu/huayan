#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Fixture e2e deliverable for controlled acceptance issue #2562 (disposable).

Real focused assertions locking the Q16/Q17 machine contract that this fixture
task exercises. Removed with the fixture branch after acceptance.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import temp_workspace_guard as guard  # noqa: E402
import validation_tiers as vt  # noqa: E402


class FixtureContractTest(unittest.TestCase):
    def test_temp_root_is_repo_local_and_never_authority(self):
        self.assertEqual(guard.TEMP_ROOT, "temp/")
        self.assertEqual(guard.REQUIRED_RECOVERY, "github-and-remote-branch-only")

    def test_ordinary_task_never_escalates_without_trigger(self):
        self.assertEqual(vt.select_tiers(), ("focused", "impacted-profile"))

    def test_hard_cutover_escalates_full_profile(self):
        tiers = vt.select_tiers_for_task(is_hard_cutover=True)
        self.assertIn("full-profile", tiers)


if __name__ == "__main__":
    unittest.main()
