"""Regression tests for the HR-DEV-01 generic Self-discovery entry (#2703)."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import self_discovery as sd
import self_discovery_core as core


class DeveloperGenericTriggerTest(unittest.TestCase):

    def assertModeBoth(self, request, expected, **kwargs):
        """Canonical core and stable entry must classify the same request identically."""
        self.assertEqual(core.detect_mode(request, **kwargs), expected)
        self.assertEqual(sd.detect_mode(request, **kwargs), expected)
        self.assertIs(sd.detect_mode, core.detect_mode)

    def test_project_senior_developer_current_work_enters_self_discovery(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_hr_dev_01_current_work_enters_self_discovery(self):
        self.assertModeBoth(
            "作为 HR-DEV-01，执行当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_whitespace_variation_is_supported(self):
        self.assertModeBoth(
            "作为 项目高级开发工程师，\n执行 当前工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_existing_ready_trigger_remains_supported(self):
        self.assertModeBoth(
            "执行当前 Ready 工作",
            sd.MODE_SELF_DISCOVERY,
        )

    def test_explicit_issue_pointer_keeps_explicit_mode(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作 #33",
            sd.MODE_EXPLICIT,
            has_issue_pointer=True,
        )

    def test_owner_new_requirement_keeps_intake_only_precedence(self):
        self.assertModeBoth(
            "作为项目高级开发工程师，执行当前工作",
            sd.MODE_INTAKE_ONLY,
            has_owner_new_requirement=True,
        )

    def test_owner_generic_prompt_is_not_absorbed(self):
        self.assertModeBoth(
            "作为产品负责人，执行当前工作",
            sd.MODE_EXPLICIT,
        )

    def test_legacy_audit_generic_ready_uses_same_detection(self):
        self.assertTrue(
            sd._is_generic_ready(
                ["--request", "作为项目高级开发工程师，执行当前工作"]
            )
        )


if __name__ == "__main__":
    unittest.main()
