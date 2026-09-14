"""Regression tests for the HR-DEV-01 generic Self-discovery entry (#2703)."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import self_discovery as sd


class DeveloperGenericTriggerTest(unittest.TestCase):

    def test_project_senior_developer_current_work_enters_self_discovery(self):
        self.assertEqual(
            sd.detect_mode("作为项目高级开发工程师，执行当前工作"),
            sd.MODE_SELF_DISCOVERY,
        )

    def test_hr_dev_01_current_work_enters_self_discovery(self):
        self.assertEqual(
            sd.detect_mode("作为 HR-DEV-01，执行当前工作"),
            sd.MODE_SELF_DISCOVERY,
        )

    def test_whitespace_variation_is_supported(self):
        self.assertEqual(
            sd.detect_mode("作为 项目高级开发工程师，\n执行 当前工作"),
            sd.MODE_SELF_DISCOVERY,
        )

    def test_existing_ready_trigger_remains_supported(self):
        self.assertEqual(
            sd.detect_mode("执行当前 Ready 工作"),
            sd.MODE_SELF_DISCOVERY,
        )

    def test_explicit_issue_pointer_keeps_explicit_mode(self):
        self.assertEqual(
            sd.detect_mode(
                "作为项目高级开发工程师，执行当前工作 #33",
                has_issue_pointer=True,
            ),
            sd.MODE_EXPLICIT,
        )

    def test_owner_new_requirement_keeps_intake_only_precedence(self):
        self.assertEqual(
            sd.detect_mode(
                "作为项目高级开发工程师，执行当前工作",
                has_owner_new_requirement=True,
            ),
            sd.MODE_INTAKE_ONLY,
        )

    def test_owner_generic_prompt_is_not_absorbed(self):
        self.assertEqual(
            sd.detect_mode("作为产品负责人，执行当前工作"),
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
