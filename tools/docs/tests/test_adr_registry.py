#!/usr/bin/env python3
"""ADR 注册表校验器正反测试。

使用临时目录，不污染仓库。运行：
    python -m unittest discover -s tools/docs/tests -p "test_*adr*py"
"""

from __future__ import annotations

import json
import shutil
import tempfile
import unittest
from pathlib import Path

import validate_adr_registry as vr


def write_adr(root: Path, doc_id: str, title: str, lifecycle_code: str = "effective", filename=None) -> None:
    adr_dir = root / "docs" / "zh-CN" / "04-系统架构" / "ADR"
    adr_dir.mkdir(parents=True, exist_ok=True)
    if filename is None:
        safe = doc_id.replace("/", "-")
        filename = f"{safe}.md"
    path = adr_dir / filename
    path.write_text(
        "---\n"
        f"doc_id: {doc_id}\n"
        "locale: zh-CN\n"
        f"lifecycle_code: {lifecycle_code}\n"
        f"title: {title}\n"
        "---\n\n# {title}\n",
        encoding="utf-8",
    )


def write_index(root: Path, doc_ids) -> None:
    adr_dir = root / "docs" / "zh-CN" / "04-系统架构" / "ADR"
    adr_dir.mkdir(parents=True, exist_ok=True)
    lines = ["# Huayan 架构决策记录索引\n"]
    for d in doc_ids:
        lines.append(f"- {d}\n")
    (adr_dir / "README.md").write_text("".join(lines), encoding="utf-8")


class TestAdrRegistry(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp(prefix="adr-test-"))
        self.addCleanup(shutil.rmtree, self.tmp, ignore_errors=True)

    def _registry(self, records, next_num=13):
        return {
            "schema_version": "1.0",
            "registry_id": "HY-ADR-REGISTRY",
            "owner": "architecture-owner",
            "governance_issue": "#1167",
            "number_format": "ADR-HY-%03d",
            "next_unassigned_number": next_num,
            "number_reuse_forbidden": True,
            "reservation_required_before_draft": True,
            "records": records,
        }

    def _record(self, number, doc_id, title, state, lifecycle, source, issue="#1", pr="#2", reserved_on="2026-07-31", approved_on=None, effective_on=None):
        rec = {
            "number": number,
            "doc_id": doc_id,
            "title": title,
            "allocation_state": state,
            "document_lifecycle": lifecycle,
            "source_path": source,
            "issue": issue,
            "pull_request": pr,
            "reserved_on": reserved_on,
        }
        if approved_on:
            rec["approved_on"] = approved_on
        if effective_on:
            rec["effective_on"] = effective_on
        return rec

    # 1. 正常 registry
    def test_normal_registry_passes(self):
        write_adr(self.tmp, "ADR-HY-005", "基线", "effective", filename="ADR-HY-005-基线.md")
        write_index(self.tmp, ["ADR-HY-005"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "基线", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-基线.md",
                         approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=6)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertEqual(errors, [])

    # 2. 重复 number
    def test_duplicate_number_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_adr(self.tmp, "ADR-HY-006", "B")
        write_index(self.tmp, ["ADR-HY-005", "ADR-HY-006"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
            self._record(5, "ADR-HY-006", "B", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-006-B.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=7)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("number" in e and "重复" in e for e in errors))

    # 3. 重复 doc_id
    def test_duplicate_doc_id_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_index(self.tmp, ["ADR-HY-005"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
            self._record(6, "ADR-HY-005", "A2", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A2.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=7)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("doc_id" in e and "重复" in e for e in errors))

    # 4. 重复 source_path
    def test_duplicate_source_path_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_index(self.tmp, ["ADR-HY-005"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
            self._record(6, "ADR-HY-006", "B", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=7)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("source_path" in e and "重复" in e for e in errors))

    # 5. active 文件缺失
    def test_active_missing_file_fails(self):
        write_index(self.tmp, ["ADR-HY-005"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=6)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("文件缺失" in e for e in errors))

    # 6. front matter doc_id 不一致
    def test_frontmatter_doc_id_mismatch_fails(self):
        write_adr(self.tmp, "ADR-HY-099", "错号", filename="ADR-HY-099-错号.md")
        write_index(self.tmp, ["ADR-HY-099"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-099-错号.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=6)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("front matter doc_id" in e for e in errors))

    # 7. effective 缺 approved_on
    def test_effective_missing_approved_on_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_index(self.tmp, ["ADR-HY-005"])
        rec = self._record(5, "ADR-HY-005", "A", "active", "effective",
                           "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md")
        rec.pop("approved_on", None)
        rec.pop("effective_on", None)
        rec["approved_on"] = "2026-07-29"
        reg = self._registry([rec], next_num=6)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("批准与生效日期" in e for e in errors))

    # 8. in-review 带 effective_on
    def test_in_review_with_effective_on_fails(self):
        write_adr(self.tmp, "ADR-HY-012", "保留", "in-review")
        write_index(self.tmp, ["ADR-HY-012"])
        reg = self._registry([
            self._record(12, "ADR-HY-012", "保留", "reserved", "in-review",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-012-保留.md",
                         effective_on="2026-07-31"),
        ], next_num=13)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("in-review ADR 不得携带" in e for e in errors))

    # 9. reserved 缺 PR
    def test_reserved_missing_pr_fails(self):
        write_adr(self.tmp, "ADR-HY-012", "保留", "in-review")
        write_index(self.tmp, ["ADR-HY-012"])
        reg = self._registry([
            self._record(12, "ADR-HY-012", "保留", "reserved", "in-review",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-012-保留.md",
                         pr=None),
        ], next_num=13)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("reserved ADR 必须有 PR" in e for e in errors))

    # 10. next_unassigned_number 回退
    def test_next_unassigned_number_regression_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_index(self.tmp, ["ADR-HY-005"])
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=5)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("next_unassigned_number" in e for e in errors))

    # 11. 未登记 ADR 文件
    def test_unregistered_adr_file_fails(self):
        write_adr(self.tmp, "ADR-HY-099", "幽灵", filename="ADR-HY-099-幽灵.md")
        write_index(self.tmp, [])
        reg = self._registry([], next_num=13)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("未登记 ADR 出现" in e for e in errors))

    # 12. 索引与 registry 漂移
    def test_index_drift_fails(self):
        write_adr(self.tmp, "ADR-HY-005", "A")
        write_index(self.tmp, [])  # 索引未列出已登记 ADR
        reg = self._registry([
            self._record(5, "ADR-HY-005", "A", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-005-A.md", approved_on="2026-07-29", effective_on="2026-07-29"),
        ], next_num=6)
        errors = []
        vr.validate_registry(reg, errors, root=self.tmp)
        self.assertTrue(any("未出现在索引中" in e for e in errors))

    # 13. ADR-HY-010/011 状态回退
    def test_locked_active_rollback_fails(self):
        write_adr(self.tmp, "ADR-HY-010", "十", "effective", filename="ADR-HY-010-十.md")
        write_adr(self.tmp, "ADR-HY-011", "十一", "effective", filename="ADR-HY-011-十一.md")
        write_index(self.tmp, ["ADR-HY-010", "ADR-HY-011"])
        reg = self._registry([
            self._record(10, "ADR-HY-010", "十", "reserved", "in-review",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-010-十.md",
                         approved_on="2026-07-31", effective_on="2026-07-31"),
            self._record(11, "ADR-HY-011", "十一", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-011-十一.md",
                         approved_on="2026-08-03", effective_on="2026-08-03"),
        ], next_num=13)
        errors = []
        vr.validate_locks(reg, errors, root=self.tmp, locked_active={"ADR-HY-010"})
        self.assertTrue(any("ADR-HY-010 不得从" in e for e in errors))

    # 14. ADR-HY-012 被错误激活
    def test_locked_reserved_premature_activation_fails(self):
        write_adr(self.tmp, "ADR-HY-012", "十二", "effective", filename="ADR-HY-012-十二.md")
        write_index(self.tmp, ["ADR-HY-012"])
        reg = self._registry([
            self._record(12, "ADR-HY-012", "十二", "active", "effective",
                         "docs/zh-CN/04-系统架构/ADR/ADR-HY-012-十二.md",
                         approved_on="2026-07-31", effective_on="2026-07-31"),
        ], next_num=13)
        errors = []
        vr.validate_locks(reg, errors, root=self.tmp, locked_reserved={"ADR-HY-012"})
        self.assertTrue(any("ADR-HY-012 不得提前激活" in e for e in errors))


if __name__ == "__main__":
    unittest.main()
