#!/usr/bin/env python3
"""Offline deterministic contract validation for the wbs-reviewer Skill (#1462).

There is no reviewer executable runtime, so the reviewer behavior boundary is
frozen as a contract read from the canonical `.agents/skills/wbs-reviewer/SKILL.md`
and cross-checked against `.agents/rules/wbs-governance.md`. These tests are
read-only and never mutate canonical files.
"""
from __future__ import annotations

import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
REVIEWER_SKILL = REPO_ROOT / ".agents" / "skills" / "wbs-reviewer" / "SKILL.md"
WBS_RULE = REPO_ROOT / ".agents" / "rules" / "wbs-governance.md"

# Authoritative 4-state Coverage (Rule, section 5) — Conflicts / Obsolete is ONE
# combined state, never two, never a hyphenated machine enum.
COVERAGE_ROLE_EXPECTED = ["Authority", "Input", "Historical Evidence", "Existing Implementation"]
COVERAGE_STATE_EXPECTED = ["Fully Covers", "Partially Covers", "Conflicts / Obsolete", "Missing"]

OUTPUT_FIELDS_EXPECTED = [
    "parent_completeness",
    "per_item_verdicts",
    "sibling_overlap_findings",
    "missing_work_findings",
    "vertical_responsibility_findings",
    "artifact_coverage_findings",
    "gate_vs_wbs_findings",
    "revision_required",
    "owner_gate_required",
    "owner_gate_reason",
    "approved_for_task_planning",
]


class WbsReviewerContractTest(unittest.TestCase):
    """Freeze the three-verdict behavior contract of the wbs-reviewer Skill."""

    @classmethod
    def setUpClass(cls) -> None:
        cls.skill_text = REVIEWER_SKILL.read_text(encoding="utf-8")
        cls.rule_text = WBS_RULE.read_text(encoding="utf-8")

    def test_rule_authoritative_coverage_is_four_states(self) -> None:
        """The Rule must be the exact 4-state Coverage source of truth."""
        for token in COVERAGE_STATE_EXPECTED:
            self.assertIn(token, self.rule_text, f"Rule missing Coverage state: {token}")
        # A hyphenated machine enum must never be introduced as the authoritative name.
        self.assertNotIn("Conflicts-Obsolete", self.rule_text)
        # Conflicts / Obsolete must remain a single combined state, not a split pair
        # nor a comma-joined variant.
        self.assertNotIn("Conflicts / Obsolete / Missing", self.rule_text)
        self.assertNotIn("Conflicts / Obsolete, Missing", self.rule_text)
        self.assertIn("Conflicts / Obsolete", self.rule_text)
        # The Rule must not offer a 5th independent Coverage state (Conflicts and
        # Obsolete are not listed as standalone bullet states).
        self.assertNotIn("- `Conflicts`", self.rule_text)
        self.assertNotIn("- `Obsolete`", self.rule_text)

    def test_reviewer_coverage_matches_rule_exactly(self) -> None:
        """Reviewer Coverage list must EQUAL the Rule's authoritative 4-state set exactly.

        This verifies an exact 4-state enumeration, not merely that all four words
        appear somewhere. Any 5-token inline string or missing state must fail.
        """
        self.assertIn("二维 Artifact Coverage", self.skill_text)
        for role in COVERAGE_ROLE_EXPECTED:
            self.assertIn(role, self.skill_text, f"Reviewer missing Asset Role: {role}")
        # Negative: the machine-parsable 5-token split must never appear.
        self.assertNotIn(
            "Fully Covers / Partially Covers / Conflicts / Obsolete / Missing",
            self.skill_text,
        )
        self.assertNotIn("Conflicts-Obsolete", self.skill_text)
        # Exact list equality from the explicit Coverage block (no new parser;
        # deterministic line-based extraction of the canonical 4-item list).
        coverage_states: list[str] = []
        in_coverage = False
        for line in self.skill_text.splitlines():
            s = line.strip()
            if s == "Coverage:":
                in_coverage = True
                continue
            if in_coverage:
                if s == "":
                    break
                if s.startswith("- "):
                    coverage_states.append(s[2:].strip())
        self.assertEqual(COVERAGE_STATE_EXPECTED, coverage_states,
                         "Reviewer Coverage must be the exact 4-state list")

    def test_outputs_contain_all_fields(self) -> None:
        self.assertIn("## Outputs", self.skill_text)
        for field in OUTPUT_FIELDS_EXPECTED:
            self.assertIn(field, self.skill_text, f"Outputs missing field: {field}")

    def test_fail_closed_rules(self) -> None:
        self.assertIn("revision_required = true        → approved_for_task_planning = false",
                      self.skill_text)
        self.assertIn("owner_gate_required = true      → approved_for_task_planning = false",
                      self.skill_text)

    def test_case_r1_revision_required(self) -> None:
        self.assertIn("Case R1 — Revision Required", self.skill_text)
        self.assertIn("revision_required = true", self.skill_text)
        self.assertIn("approved_for_task_planning = false", self.skill_text)
        self.assertIn("handoff = wbs-planner", self.skill_text)
        # Reviewer never modifies the candidate plan and never enters planning directly.
        self.assertIn("不修改 candidate plan", self.skill_text)
        self.assertIn("不直接进入 `planning`", self.skill_text)
        self.assertIn("不生成 Atomic Tasks", self.skill_text)

    def test_case_r2_owner_gate_required(self) -> None:
        self.assertIn("Case R2 — Owner Gate Required", self.skill_text)
        self.assertIn("owner_gate_required = true", self.skill_text)
        self.assertIn("approved_for_task_planning = false", self.skill_text)
        self.assertIn("handoff = owner-gate", self.skill_text)
        for trigger in ("Product Version change", "architecture semantic change", "security boundary change"):
            self.assertIn(trigger, self.skill_text, f"Owner-gate trigger missing: {trigger}")
        self.assertIn("不自行裁决", self.skill_text)

    def test_case_r3_review_pass(self) -> None:
        self.assertIn("Case R3 — Review PASS", self.skill_text)
        self.assertIn("revision_required = false", self.skill_text)
        self.assertIn("owner_gate_required = false", self.skill_text)
        self.assertIn("semantic review = PASS", self.skill_text)
        self.assertIn("approved_for_task_planning = true", self.skill_text)
        self.assertIn("handoff = planning", self.skill_text)
        # Reviewer DOES NOT generate Atomic Tasks; planning owns the Atomic Task DAG.
        self.assertIn("不生成 Atomic Tasks", self.skill_text)
        self.assertIn("Atomic Task DAG 由 `planning` 产生", self.skill_text)


if __name__ == "__main__":
    unittest.main()
