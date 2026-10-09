from __future__ import annotations

import ast
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[1]


class ProductionRoleGenerationTest(unittest.TestCase):
    @staticmethod
    def _text(name: str) -> str:
        return (ROOT / name).read_text(encoding="utf-8")

    @staticmethod
    def _literal_assignment(name: str, symbol: str):
        path = ROOT / name
        tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        for node in tree.body:
            if not isinstance(node, ast.Assign):
                continue
            if any(isinstance(target, ast.Name) and target.id == symbol
                   for target in node.targets):
                return ast.literal_eval(node.value)
        raise AssertionError(f"assignment {symbol} not found in {path}")

    def test_self_discovery_semantic_markers_exclude_legacy_and_runtime_identity(self) -> None:
        markers = {
            str(value).strip().lower()
            for value in self._literal_assignment(
                "self_discovery_core.py", "DEVELOPER_ROLE_MARKERS"
            )
        }
        self.assertNotIn("hr-dev-01", markers)
        self.assertNotIn("local-senior-dev", markers)
        self.assertNotIn("local-assistant", markers)

    def test_self_discovery_role_only_ids_are_profiles_not_runtime_names(self) -> None:
        role_only = {
            str(value).strip()
            for value in self._literal_assignment(
                "self_discovery_core.py", "_ROLE_ONLY_IDS"
            )
        }
        self.assertNotIn("local-senior-dev", role_only)
        self.assertNotIn("local-assistant", role_only)
        self.assertIn("EXECUTOR.DEVELOPER", role_only)

    def test_bootstrap_does_not_generate_legacy_executor_profile(self) -> None:
        text = self._text("_bootstrap_remote_main_impl.py")
        self.assertNotIn('executor_profile: str = "HR-DEV-01"', text)
        self.assertNotIn("executor_profile: str = 'HR-DEV-01'", text)

    def test_production_session_does_not_generate_legacy_owner_role(self) -> None:
        text = self._text("native_v2_production_session.py")
        self.assertNotIn('owner_role="HR-03"', text)
        self.assertNotIn("owner_role='HR-03'", text)

    def test_current_production_sources_do_not_describe_legacy_as_current_profile(self) -> None:
        session = self._text("native_v2_production_session.py")
        # Legacy values may remain only in explicit read-old fixtures/seams, not
        # in ordinary production-session examples or current semantic wording.
        self.assertNotIn("capability profile, e.g. ``HR-DEV-01``", session)


if __name__ == "__main__":
    unittest.main()
