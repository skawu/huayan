#!/usr/bin/env python3
"""文档治理工具回归测试。"""

from __future__ import annotations

import csv
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from inventory import FIELDNAMES, inventory_rows, iter_documents, validate_ledger_coverage
from validate_docs import changed_paths


class InventoryTests(unittest.TestCase):
    def test_docs_assets_are_not_filtered_by_suffix(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            assets = {
                "docs/manifest.yaml": b"schema_version: 1\n",
                "docs/api/openapi.yaml": b"openapi: 3.1.0\n",
                "docs/schema/project.json": b"{}\n",
                "docs/manual.docx": b"docx",
                "docs/review.mp4": b"video",
            }
            for relative, data in assets.items():
                path = root / relative
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)

            found = {path.relative_to(root).as_posix() for path in iter_documents(root)}
            self.assertTrue(set(assets).issubset(found))

    def test_control_data_does_not_inventory_itself(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            control = root / ".github/documentation-restructuring/README.md"
            control.parent.mkdir(parents=True)
            control.write_text("# Control\n", encoding="utf-8")
            self.assertEqual([], list(iter_documents(root)))

    def test_missing_ledger_row_fails_coverage(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "docs/README.md"
            source.parent.mkdir(parents=True)
            source.write_text("# Docs\n", encoding="utf-8")
            ledger = root / "ledger.csv"
            with ledger.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
                writer.writeheader()
            errors = validate_ledger_coverage(inventory_rows(root), ledger)
            self.assertTrue(any("docs/README.md" in error for error in errors))

    def test_complete_ledger_passes_coverage(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "docs/README.md"
            source.parent.mkdir(parents=True)
            source.write_text("# Docs\n", encoding="utf-8")
            rows = inventory_rows(root)
            ledger = root / "ledger.csv"
            with ledger.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
                writer.writeheader()
                writer.writerows(rows)
            self.assertEqual([], validate_ledger_coverage(rows, ledger))

    def test_split_ledger_directory_passes_coverage(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "docs/README.md"
            source.parent.mkdir(parents=True)
            source.write_text("# Docs\n", encoding="utf-8")
            rows = inventory_rows(root)
            ledger_dir = root / "ledger"
            ledger_dir.mkdir()
            ledger = ledger_dir / "ledger-docs-01.csv"
            with ledger.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
                writer.writeheader()
                writer.writerows(rows)
            self.assertEqual([], validate_ledger_coverage(rows, ledger_dir))


class ChangedPathsTests(unittest.TestCase):
    def git(self, root: Path, *args: str) -> str:
        proc = subprocess.run(
            ["git", *args],
            cwd=root,
            text=True,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            check=True,
        )
        return proc.stdout.strip()

    def init_repo(self, root: Path) -> str:
        self.git(root, "init")
        self.git(root, "config", "user.email", "docs-test@example.invalid")
        self.git(root, "config", "user.name", "Docs Test")
        source = root / "docs/en-US/README.md"
        source.parent.mkdir(parents=True)
        source.write_text("# Entry\n", encoding="utf-8")
        self.git(root, "add", ".")
        self.git(root, "commit", "-m", "initial")
        return self.git(root, "rev-parse", "HEAD")

    def test_invalid_base_fails_closed(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.init_repo(root)
            errors: list[str] = []
            self.assertEqual(changed_paths(root, "missing-base", errors), [])
            self.assertTrue(errors)
            self.assertIn("差异门禁关闭失败", errors[0])

    def test_rename_target_is_reported(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            base = self.init_repo(root)
            target = root / "docs/00-project/controlled-entry-renamed.md"
            target.parent.mkdir(parents=True)
            self.git(
                root,
                "mv",
                "docs/en-US/README.md",
                "docs/00-project/controlled-entry-renamed.md",
            )
            self.git(root, "commit", "-m", "rename into legacy")
            errors: list[str] = []
            changes = changed_paths(root, base, errors)
            self.assertFalse(errors)
            self.assertTrue(
                any(
                    status.startswith("R")
                    and path == "docs/00-project/controlled-entry-renamed.md"
                    for status, path in changes
                )
            )


if __name__ == "__main__":
    unittest.main()
