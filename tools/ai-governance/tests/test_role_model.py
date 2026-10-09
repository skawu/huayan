from __future__ import annotations

import ast
import json
from pathlib import Path
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import roles
import native_v2_roles


class RoleModelTests(unittest.TestCase):
    def test_repository_model_has_one_enabled_huayan_profile_set(self) -> None:
        model = roles.load_role_model()
        self.assertEqual(
            roles.enabled_owner_profiles(model=model),
            (
                "OWNER.PRODUCT",
                "OWNER.ARCHITECTURE",
                "OWNER.DELIVERY",
                "OWNER.ENGINEERING",
                "OWNER.QUALITY",
                "OWNER.EXPERIENCE",
            ),
        )
        self.assertEqual(
            roles.enabled_executor_profiles(model=model),
            ("EXECUTOR.DEVELOPER",),
        )
        self.assertEqual(
            roles.accountable_owner("engineering", model=model),
            "OWNER.ENGINEERING",
        )

    def test_legacy_aliases_normalize_exactly_once(self) -> None:
        model = roles.load_role_model()
        expected = {
            "HR-01": "OWNER.PRODUCT",
            "HR-02": "OWNER.ARCHITECTURE",
            "HR-03": "OWNER.DELIVERY",
            "HR-04": "OWNER.ENGINEERING",
            "HR-05": "OWNER.QUALITY",
            "HR-06": "OWNER.EXPERIENCE",
            "HR-DEV-01": "EXECUTOR.DEVELOPER",
        }
        self.assertEqual(roles.legacy_aliases(model=model), expected)
        for legacy, canonical in expected.items():
            self.assertEqual(
                roles.normalize_role_id(legacy, model=model), canonical
            )
            self.assertEqual(
                roles.normalize_role_id(canonical, model=model), canonical
            )

    def test_unknown_legacy_alias_fails_closed(self) -> None:
        with self.assertRaisesRegex(roles.RoleModelError, "unknown legacy role alias"):
            roles.normalize_role_id("HR-99")

    def _fixture_root(self) -> Path:
        temp = Path(tempfile.mkdtemp(prefix="huayan-role-model-"))
        self.addCleanup(lambda: shutil.rmtree(temp, ignore_errors=True))
        target = temp / ".agents" / "roles"
        target.mkdir(parents=True)
        source = ROOT.parents[1] / ".agents" / "roles"
        for name in ("catalog.json", "project-role-manifest.json"):
            shutil.copyfile(source / name, target / name)
        return temp

    @staticmethod
    def _read(root: Path, name: str) -> dict:
        return json.loads((root / ".agents" / "roles" / name).read_text(encoding="utf-8"))

    @staticmethod
    def _write(root: Path, name: str, value: dict) -> None:
        (root / ".agents" / "roles" / name).write_text(
            json.dumps(value, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )

    @staticmethod
    def _literal_assignment(path: Path, name: str):
        tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        for node in tree.body:
            if not isinstance(node, ast.Assign):
                continue
            if not any(isinstance(target, ast.Name) and target.id == name for target in node.targets):
                continue
            return ast.literal_eval(node.value)
        raise AssertionError(f"assignment {name} not found in {path}")

    def test_alias_collision_fails_closed(self) -> None:
        root = self._fixture_root()
        catalog = self._read(root, "catalog.json")
        catalog["profiles"][1]["legacy_aliases"] = ["HR-01"]
        self._write(root, "catalog.json", catalog)
        with self.assertRaisesRegex(roles.RoleModelError, "legacy alias collision"):
            roles.load_role_model(root)

    def test_owner_executor_overlap_fails_closed(self) -> None:
        root = self._fixture_root()
        manifest = self._read(root, "project-role-manifest.json")
        manifest["executor_profiles"].append("OWNER.ENGINEERING")
        self._write(root, "project-role-manifest.json", manifest)
        with self.assertRaisesRegex(roles.RoleModelError, "both Owner and Executor"):
            roles.load_role_model(root)

    def test_accountable_domain_must_match_unique_enabled_owner_declarer(self) -> None:
        root = self._fixture_root()
        manifest = self._read(root, "project-role-manifest.json")
        manifest["accountable_owners"]["engineering"] = "OWNER.PRODUCT"
        self._write(root, "project-role-manifest.json", manifest)
        with self.assertRaisesRegex(roles.RoleModelError, "does not match"):
            roles.load_role_model(root)

    def test_required_authority_domain_overlap_fails_closed(self) -> None:
        root = self._fixture_root()
        catalog = self._read(root, "catalog.json")
        catalog["profiles"][1]["authority_domains"].append("product")
        self._write(root, "catalog.json", catalog)
        with self.assertRaisesRegex(
            roles.RoleModelError, "must have exactly one enabled Owner declarer"
        ):
            roles.load_role_model(root)

    def test_required_authority_domain_missing_declaration_fails_closed(self) -> None:
        root = self._fixture_root()
        catalog = self._read(root, "catalog.json")
        catalog["profiles"][0]["authority_domains"] = ["product-secondary"]
        self._write(root, "catalog.json", catalog)
        with self.assertRaisesRegex(
            roles.RoleModelError, "must have exactly one enabled Owner declarer"
        ):
            roles.load_role_model(root)

    def test_self_discovery_role_markers_do_not_use_legacy_or_runtime_identity(self) -> None:
        path = ROOT / "self_discovery_core.py"
        markers = self._literal_assignment(path, "DEVELOPER_ROLE_MARKERS")
        normalized = {str(value).strip().lower() for value in markers}
        self.assertNotIn("hr-dev-01", normalized)
        self.assertNotIn("local-senior-dev", normalized)
        self.assertNotIn("local-assistant", normalized)

    def test_self_discovery_role_only_ids_do_not_treat_runtime_names_as_roles(self) -> None:
        path = ROOT / "self_discovery_core.py"
        role_only_ids = self._literal_assignment(path, "_ROLE_ONLY_IDS")
        normalized = {str(value).strip().lower() for value in role_only_ids}
        self.assertNotIn("local-senior-dev", normalized)
        self.assertNotIn("local-assistant", normalized)

    def test_same_canonical_and_legacy_owner_metadata_is_compatible(self) -> None:
        parsed = native_v2_roles.parse_static_ownership(
            "Accountable Owner Profile: OWNER.ENGINEERING\n"
            "Primary Responsible Role: HR-04\n"
            "Executor Profile: EXECUTOR.DEVELOPER\n"
            "Execution Role: HR-DEV-01\n"
            "Acceptance Owner Profile: OWNER.QUALITY\n"
            "Acceptance Role: HR-05\n"
        )
        self.assertEqual(parsed["primary_responsible_role"], "OWNER.ENGINEERING")
        self.assertEqual(parsed["execution_role"], "EXECUTOR.DEVELOPER")
        self.assertEqual(parsed["acceptance_role"], "OWNER.QUALITY")

    def test_conflicting_canonical_and_legacy_owner_metadata_fails_closed(self) -> None:
        with self.assertRaisesRegex(native_v2_roles.RoleAuthorityError, "conflicting ownership metadata"):
            native_v2_roles.parse_static_ownership(
                "Accountable Owner Profile: OWNER.ENGINEERING\n"
                "Primary Responsible Role: HR-01\n"
            )

    def test_unknown_legacy_metadata_fails_closed(self) -> None:
        with self.assertRaisesRegex(native_v2_roles.RoleAuthorityError, "unknown legacy role alias"):
            native_v2_roles.parse_static_ownership(
                "Executor Profile: HR-99\n"
            )


if __name__ == "__main__":
    unittest.main()