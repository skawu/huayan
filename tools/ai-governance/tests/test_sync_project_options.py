"""Focused tests for Owner-approved ProjectV2 option evolution."""
from __future__ import annotations

import json
import sys
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import sync_project_options as spo


def approval_block(payload):
    return (
        spo.APPROVAL_MARKER
        + "\n```json\n"
        + json.dumps(payload, ensure_ascii=False)
        + "\n```"
    )


def approval(**overrides):
    payload = {
        "schema_version": 1,
        "kind": "project-options-approval",
        "issue": 2549,
        "project_number": 2,
        "fields": {
            "WorkType": ["MinorVersionParent", "FunctionalRevision"],
            "ProductStage": ["V1.1", "V1.2"],
        },
    }
    payload.update(overrides)
    return payload


class ApprovalParsingTest(unittest.TestCase):

    def test_valid_owner_issue_authority(self):
        body = "Owner Gate: approved\n" + approval_block(approval())
        issue = {"state": "open", "author_association": "OWNER", "body": body}
        self.assertEqual(spo._validate_issue_authority(issue, 2549), body)

    def test_closed_or_non_owner_or_unapproved_issue_fails_closed(self):
        cases = [
            {"state": "closed", "author_association": "OWNER",
             "body": "Owner Gate: approved"},
            {"state": "open", "author_association": "MEMBER",
             "body": "Owner Gate: approved"},
            {"state": "open", "author_association": "OWNER",
             "body": "Owner Gate: pending"},
        ]
        for issue in cases:
            with self.subTest(issue=issue):
                with self.assertRaises(spo.ProjectOptionError):
                    spo._validate_issue_authority(issue, 2549)

    def test_valid_approval(self):
        parsed = spo._extract_approval(approval_block(approval()))
        fields = spo._validate_approval(parsed, issue=2549, project_number=2)
        self.assertEqual(fields["ProductStage"], ["V1.1", "V1.2"])
        self.assertEqual(
            fields["WorkType"], ["MinorVersionParent", "FunctionalRevision"])

    def test_missing_or_duplicate_marker_fails_closed(self):
        with self.assertRaises(spo.ProjectOptionError):
            spo._extract_approval("none")
        block = approval_block(approval())
        with self.assertRaises(spo.ProjectOptionError):
            spo._extract_approval(block + "\n" + block)

    def test_unapproved_field_family_fails_closed(self):
        parsed = approval(fields={"Status": ["Ready"]})
        with self.assertRaisesRegex(spo.ProjectOptionError, "not allowed"):
            spo._validate_approval(parsed, issue=2549, project_number=2)

    def test_text_product_version_field_is_not_option_evolution(self):
        parsed = approval(fields={"产品版本": ["V1.1.0.0"]})
        with self.assertRaisesRegex(spo.ProjectOptionError, "not allowed"):
            spo._validate_approval(parsed, issue=2549, project_number=2)

    def test_duplicate_approved_option_fails_closed(self):
        parsed = approval(fields={"ProductStage": ["V1.1", "V1.1"]})
        with self.assertRaisesRegex(spo.ProjectOptionError, "duplicate option"):
            spo._validate_approval(parsed, issue=2549, project_number=2)


class OptionPlanTest(unittest.TestCase):

    def test_existing_identity_is_preserved_and_only_missing_value_added(self):
        existing = [
            {
                "id": "OPT1",
                "name": "V1.0",
                "color": "BLUE",
                "description": "existing",
            }
        ]
        updated, additions = spo._build_updated_options(
            existing, ["V1.0", "V1.1"], issue=2549)
        self.assertEqual(additions, ["V1.1"])
        self.assertEqual(updated[0], existing[0])
        self.assertNotIn("id", updated[1])
        self.assertEqual(updated[1]["name"], "V1.1")
        self.assertEqual(updated[1]["color"], "GRAY")
        self.assertEqual(
            {option["name"] for option in updated}, {"V1.0", "V1.1"})

    def test_no_addition_when_all_values_exist(self):
        existing = [
            {"id": "A", "name": "AtomicTask", "color": "GRAY", "description": ""}
        ]
        updated, additions = spo._build_updated_options(
            existing, ["AtomicTask"], issue=2549)
        self.assertEqual(additions, [])
        self.assertEqual(updated, existing)

    def test_non_single_select_field_fails_before_option_plan(self):
        with self.assertRaisesRegex(spo.ProjectOptionError, "not SINGLE_SELECT"):
            spo._validate_current_options(
                "产品版本", {"id": "PVTF", "name": "产品版本", "dataType": "TEXT"})


if __name__ == "__main__":
    unittest.main()
