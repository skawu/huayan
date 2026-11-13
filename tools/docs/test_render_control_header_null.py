#!/usr/bin/env python3
"""Regression checks for draft/in-review control-table date rendering.

Run: python -m unittest tools.docs.test_render_control_header_null
"""
from __future__ import annotations

import importlib.util
from pathlib import Path
import unittest


_SCRIPT = Path(__file__).resolve().with_name("render_control_header.py")
_SPEC = importlib.util.spec_from_file_location("huayan_render_control_header", _SCRIPT)
assert _SPEC is not None and _SPEC.loader is not None
_MODULE = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(_MODULE)

RULES = {
    "empty": "—",
    "baseline_all": "Huayan 全生命周期",
    "control_labels": ["文档编号", "修订版本", "文档状态", "适用基线",
                       "内容责任人", "批准人", "生效日期", "最近复审"],
    "roles": {"product-owner": "产品负责人", "project-owner": "项目负责人"},
}
META = {
    "doc_id": "HY-PROD-DEF-001",
    "document_revision": "1.2",
    "lifecycle": "评审中",
    "product_baseline": "all",
    "owner": "product-owner",
    "approver": "project-owner",
    "effective_on": "null",
    "last_reviewed": "null",
}


class ControlDateRenderingTest(unittest.TestCase):
    def test_in_review_null_date_localized(self):
        text = _MODULE.render(META.copy(), RULES)
        self.assertIn("| 产品负责人 | 项目负责人 | — | — |", text)
        self.assertNotIn("| null |", text)

    def test_approved_dates_preserved(self):
        meta = dict(META, effective_on="2026-08-03", last_reviewed="2026-08-03")
        text = _MODULE.render(meta, RULES)
        self.assertIn("| 产品负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |", text)

    def test_blank_or_missing_date_localized(self):
        for value in ("", "null", None):
            with self.subTest(value=value):
                meta = dict(META, last_reviewed=value)
                self.assertIn("| 产品负责人 | 项目负责人 | — | — |",
                              _MODULE.render(meta, RULES))
        meta = META.copy()
        meta.pop("last_reviewed")
        self.assertIn("| 产品负责人 | 项目负责人 | — | — |",
                      _MODULE.render(meta, RULES))

    def test_does_not_change_document_status(self):
        text = _MODULE.render(META.copy(), RULES)
        self.assertIn("| HY-PROD-DEF-001 | 1.2 | 评审中 | Huayan 全生命周期 |", text)


if __name__ == "__main__":
    unittest.main()
