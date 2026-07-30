#!/usr/bin/env python3

from __future__ import annotations

import json
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
TOOLS_ROOT = REPO_ROOT / "tools" / "assets"
sys.path.insert(0, str(TOOLS_ROOT))

from validate_builtin_asset_package import ValidationError, validate_package  # noqa: E402


class BuiltinAssetPackageTest(unittest.TestCase):
    package_root = REPO_ROOT / "assets" / "primitives" / "industrial-assets"

    def copy_package(self) -> tuple[tempfile.TemporaryDirectory[str], Path]:
        temporary = tempfile.TemporaryDirectory()
        destination = Path(temporary.name) / "industrial-assets"
        shutil.copytree(self.package_root, destination)
        return temporary, destination

    def test_real_package_loads_offline_and_builds_plan(self) -> None:
        report = validate_package(self.package_root)
        self.assertTrue(report["package"]["readOnly"])
        self.assertTrue(report["package"]["offline"])
        self.assertEqual(len(report["assets"]), 4)
        self.assertEqual(len(report["plans"]), 1)
        plan = report["plans"][0]
        self.assertEqual(plan["template"]["id"], "template.pump-station.overview")
        self.assertEqual(plan["requiredKits"][0]["id"], "kit.pump-station.monitoring")
        self.assertEqual(len(plan["pages"]), 1)
        self.assertEqual(len(plan["pages"][0]["components"]), 2)

    def test_version_mismatch_fails_closed(self) -> None:
        temporary, package_root = self.copy_package()
        self.addCleanup(temporary.cleanup)
        template_path = package_root / "templates" / "template.pump-station-overview.json"
        template = json.loads(template_path.read_text(encoding="utf-8"))
        template["requiredKits"][0]["version"] = "9.9.9"
        template_path.write_text(json.dumps(template, ensure_ascii=False, indent=2), encoding="utf-8")

        with self.assertRaisesRegex(ValidationError, "unresolved kit"):
            validate_package(package_root)

    def test_catalog_path_escape_fails_closed(self) -> None:
        temporary, package_root = self.copy_package()
        self.addCleanup(temporary.cleanup)
        catalog_path = package_root / "catalog.json"
        catalog = json.loads(catalog_path.read_text(encoding="utf-8"))
        catalog["components"][0] = "../outside.json"
        catalog_path.write_text(json.dumps(catalog, ensure_ascii=False, indent=2), encoding="utf-8")

        with self.assertRaisesRegex(ValidationError, "escapes package root"):
            validate_package(package_root)

    def test_unlisted_definition_fails_closed(self) -> None:
        temporary, package_root = self.copy_package()
        self.addCleanup(temporary.cleanup)
        extra = package_root / "components" / "component.unlisted.json"
        extra.write_text(
            json.dumps(
                {
                    "id": "component.unlisted",
                    "version": "0.1.0",
                    "type": "Unlisted",
                    "name": "Unlisted",
                    "category": "test",
                    "designerEntryUri": "qrc:/unused.qml",
                    "runtimeEntryUri": "qrc:/unused.qml",
                    "defaultSize": {"width": 1, "height": 1},
                }
            ),
            encoding="utf-8",
        )

        with self.assertRaisesRegex(ValidationError, "inventory mismatch"):
            validate_package(package_root)


if __name__ == "__main__":
    unittest.main()
