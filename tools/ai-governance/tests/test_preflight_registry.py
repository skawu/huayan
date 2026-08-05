from __future__ import annotations

import json
from pathlib import Path
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.registry import Registry
from check_atomic_issue import check_text
from tests.test_governance import VALID_ISSUE, valid_registry


class PreflightRegistryTests(unittest.TestCase):
    def setUp(self) -> None:
        self._temp = tempfile.TemporaryDirectory()
        self.root = Path(self._temp.name)
        data = valid_registry()
        data["validation_profiles"].append(
            {
                "id": "governance",
                "canonical_source": "Registry",
                "required_checks": ["governance"],
            }
        )
        registry_path = self.root / ".agents/registry.json"
        registry_path.parent.mkdir(parents=True, exist_ok=True)
        registry_path.write_text(
            json.dumps(data, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )
        self.registry = Registry.load(self.root)

    def tearDown(self) -> None:
        self._temp.cleanup()

    @staticmethod
    def codes(reporter) -> set[str]:
        return {item.code for item in reporter.items}

    def check(self, text: str):
        return check_text(
            text,
            registry=self.registry,
            open_pr_check="clear",
            source="preflight.md",
        )

    def test_exact_registry_route_and_profile_pass(self) -> None:
        self.assertEqual(self.check(VALID_ISSUE).error_count, 0)
        quoted = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: `review.pr`")
        quoted = quoted.replace("Validation profile: review", "Validation profile: `review`")
        self.assertEqual(self.check(quoted).error_count, 0)

    def test_invented_route_fails(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: ROUTE-CUSTOM")
        self.assertIn("G019", self.codes(self.check(text)))

    def test_unknown_profile_fails(self) -> None:
        text = VALID_ISSUE.replace("Validation profile: review", "Validation profile: custom")
        self.assertIn("G020", self.codes(self.check(text)))

    def test_route_profile_mismatch_fails(self) -> None:
        text = VALID_ISSUE.replace("Validation profile: review", "Validation profile: governance")
        self.assertIn("G021", self.codes(self.check(text)))

    def test_claimable_task_cannot_be_unresolved(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: unresolved")
        text = text.replace("Validation profile: review", "Validation profile: unresolved")
        self.assertIn("G022", self.codes(self.check(text)))

    def test_route_and_profile_must_resolve_together(self) -> None:
        text = VALID_ISSUE.replace("Route ID: review.pr", "Route ID: unresolved")
        self.assertIn("G023", self.codes(self.check(text)))

    def test_non_claimable_task_may_be_unresolved(self) -> None:
        text = VALID_ISSUE.replace("Classification: atomic-task", "Classification: blocked")
        text = text.replace("Claimability: claimable", "Claimability: not-claimable")
        text = text.replace("Route ID: review.pr", "Route ID: unresolved")
        text = text.replace("Validation profile: review", "Validation profile: unresolved")
        text = text.replace("Next action: claim", "Next action: await-owner")
        self.assertEqual(self.check(text).error_count, 0)


if __name__ == "__main__":
    unittest.main()
