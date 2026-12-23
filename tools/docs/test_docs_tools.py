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

from inventory import (
    FIELDNAMES,
    inventory_rows,
    iter_documents,
    validate_ledger_coverage,
    validate_p0_coverage,
)
from validate_docs import changed_paths, validate_structure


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

    def test_initialized_gitlink_is_not_a_huayan_document(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            subprocess.run(["git", "init", "-q", str(root)], check=True)
            vendor = root / "depends" / "vendor" / "README.md"
            vendor.parent.mkdir(parents=True)
            vendor.write_text("# Third-party\n", encoding="utf-8")
            own = root / "depends" / "README.md"
            own.write_text("# Huayan dependency policy\n", encoding="utf-8")
            # A gitlink entry is a separate repository identity, not a
            # recursively tracked tree in the host project.
            subprocess.run(["git", "-C", str(root), "update-index", "--add",
                            "--cacheinfo", "160000,1111111111111111111111111111111111111111,depends/vendor"],
                           check=True)
            found = {path.relative_to(root).as_posix() for path in iter_documents(root)}
            self.assertEqual(found, {"depends/README.md"})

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

    def test_ledger_content_fingerprint_drift_fails(self) -> None:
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
            source.write_text("# Changed\n", encoding="utf-8")
            errors = validate_ledger_coverage(inventory_rows(root), ledger)
            self.assertTrue(any("sha256" in error for error in errors))
            self.assertTrue(any("size_bytes" in error for error in errors))

    def test_ledger_authority_and_zone_drift_fail(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "docs/00-project/legacy.md"
            source.parent.mkdir(parents=True)
            source.write_text("# Legacy\n", encoding="utf-8")
            rows = inventory_rows(root)
            rows[0]["authority_state"] = "canonical"
            rows[0]["source_zone"] = "target-zh-CN"
            ledger = root / "ledger.csv"
            with ledger.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
                writer.writeheader()
                writer.writerows(rows)
            errors = validate_ledger_coverage(inventory_rows(root), ledger)
            self.assertTrue(any("authority_state" in error for error in errors))
            self.assertTrue(any("source_zone" in error for error in errors))

    def test_stale_ledger_row_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            source = root / "docs/README.md"
            source.parent.mkdir(parents=True)
            source.write_text("# Docs\n", encoding="utf-8")
            rows = inventory_rows(root)
            source.unlink()
            ledger = root / "ledger.csv"
            with ledger.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
                writer.writeheader()
                writer.writerows(rows)
            errors = validate_ledger_coverage(inventory_rows(root), ledger)
            self.assertTrue(any("已失效资产" in error for error in errors))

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
            index = ledger_dir.parent / "migration-ledger-index.csv"
            import hashlib
            with index.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(["file", "source_zone", "row_count", "sha256"])
                writer.writerow([
                    ledger.name,
                    rows[0]["source_zone"],
                    len(rows),
                    hashlib.sha256(ledger.read_bytes()).hexdigest(),
                ])
            self.assertEqual([], validate_ledger_coverage(rows, ledger_dir))

    def test_split_ledger_rejects_index_zone_drift_and_duplicates(self) -> None:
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
            import hashlib
            index = ledger_dir.parent / "migration-ledger-index.csv"
            with index.open("w", encoding="utf-8-sig", newline="") as stream:
                writer = csv.writer(stream)
                writer.writerow(["file", "source_zone", "row_count", "sha256"])
                item = [ledger.name, "wrong-zone", len(rows), hashlib.sha256(ledger.read_bytes()).hexdigest()]
                writer.writerow(item)
                writer.writerow(item)
            errors = validate_ledger_coverage(rows, ledger_dir)
            self.assertTrue(any("file 重复" in error for error in errors))
            self.assertTrue(any("来源区域不一致" in error for error in errors))

    def test_docs_quality_workflow_has_no_path_filter(self) -> None:
        root = Path(__file__).resolve().parents[2]
        workflow = (root / ".github/workflows/docs-quality.yml").read_text(encoding="utf-8")
        self.assertNotIn("paths:", workflow)
        self.assertNotIn("paths-ignore:", workflow)

    def test_p0_matrix_requires_all_ids_and_localized_status(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "p0.yaml"
            path.write_text(
                "items:\n"
                "  - id: P0-GOV\n"
                "    target_category: 00-文档治理\n"
                "    owner: documentation-governance-owner\n"
                "    status: partial\n"
                "    display_status: Partial\n"
                "    batch: C1\n",
                encoding="utf-8",
            )
            errors = validate_p0_coverage(path)
            self.assertTrue(any("缺少条目" in error for error in errors))
            self.assertTrue(any("状态未本地化" in error for error in errors))

    def test_p0_matrix_requires_content_fields(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "p0.yaml"
            path.write_text(
                'source_plan: "HY-DOC-GOV-001@7.1"\n'
                "items:\n"
                "  - id: P0-GOV\n"
                "    name: 文档治理基础\n"
                "    target_category: 00-文档治理\n"
                "    owner: documentation-governance-owner\n"
                "    status: partial\n"
                "    display_status: 部分覆盖\n"
                "    batch: C1\n",
                encoding="utf-8",
            )
            errors = validate_p0_coverage(path)
            self.assertTrue(any("required" in error for error in errors))
            self.assertTrue(any("evidence" in error for error in errors))
            self.assertTrue(any("missing" in error for error in errors))

    def test_p0_matrix_rejects_required_plan_drift(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "p0.yaml"
            path.write_text(
                'source_plan: "HY-DOC-GOV-001@7.1"\n'
                "items:\n"
                "  - id: P0-GOV\n"
                "    name: 文档治理基础\n"
                "    required: [错误条目]\n"
                "    target_category: 00-文档治理\n"
                "    owner: documentation-governance-owner\n"
                "    status: partial\n"
                "    display_status: 部分覆盖\n"
                "    evidence: [HY-DOC-GOV-001]\n"
                "    missing: [错误条目]\n"
                "    batch: C1\n",
                encoding="utf-8",
            )
            errors = validate_p0_coverage(path)
            self.assertTrue(any("来源计划不一致" in error for error in errors))

    def test_p0_status_must_match_evidence_and_missing(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "p0.yaml"
            path.write_text(
                'source_plan: "HY-DOC-GOV-001@7.1"\n'
                "items:\n"
                "  - id: P0-GOV\n"
                "    name: 文档治理基础\n"
                "    required: [文档治理标准, 信息架构, 分类存放规则, 事实源登记表, 术语表]\n"
                "    target_category: 00-文档治理\n"
                "    owner: documentation-governance-owner\n"
                "    status: partial\n"
                "    display_status: 部分覆盖\n"
                "    evidence: []\n"
                "    missing: []\n"
                "    batch: C1\n",
                encoding="utf-8",
            )
            errors = validate_p0_coverage(path)
            self.assertTrue(any("必须同时有证据和缺口" in error for error in errors))


class RetiredRootTests(unittest.TestCase):
    def test_retired_root_is_rejected_without_strict_mode(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            retired = root / "docs/05-ai-project-os/README.md"
            retired.parent.mkdir(parents=True)
            retired.write_text("# Forbidden\n", encoding="utf-8")
            for locale in ("zh-CN", "en-US", "de-DE", "ru-RU"):
                (root / "docs" / locale).mkdir(parents=True)
            rules = {
                "locales": {
                    "zh-CN": {"directories": []},
                    "en-US": {"directories": []},
                    "de-DE": {"directories": []},
                    "ru-RU": {"directories": []},
                },
                "forbidden_path_fragments": [],
                "legacy_roots": [],
                "retired_roots": ["docs/05-ai-project-os"],
            }
            errors: list[str] = []
            validate_structure(root, rules, errors, None, False)
            self.assertTrue(any("已下线目录禁止重新出现" in error for error in errors))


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

    def test_retired_addition_root_allows_existing_tree_but_rejects_new_paths(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            self.init_repo(root)
            existing = root / "archive/services-legacy/source.py"
            existing.parent.mkdir(parents=True)
            existing.write_text("# historical source\n", encoding="utf-8")
            self.git(root, "add", ".")
            self.git(root, "commit", "-m", "add existing archive source")
            base = self.git(root, "rev-parse", "HEAD")

            rules = {
                "locales": {
                    "zh-CN": {"directories": []},
                    "en-US": {"directories": []},
                    "de-DE": {"directories": []},
                    "ru-RU": {"directories": []},
                },
                "forbidden_path_fragments": [],
                "legacy_roots": [],
                "retired_roots": [],
                "retired_addition_roots": ["archive"],
            }
            existing_errors: list[str] = []
            validate_structure(root, rules, existing_errors, base, False)
            self.assertFalse(
                any("冻结历史根" in error for error in existing_errors),
                existing_errors,
            )

            restored = root / "archive/user/user-manual-v1-outline.md"
            restored.parent.mkdir(parents=True)
            restored.write_text("# Restored legacy manual\n", encoding="utf-8")
            self.git(root, "add", ".")
            self.git(root, "commit", "-m", "restore legacy document")
            errors: list[str] = []
            validate_structure(root, rules, errors, base, False)
            self.assertTrue(
                any("不得向冻结历史根新增内容" in error for error in errors),
                errors,
            )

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
