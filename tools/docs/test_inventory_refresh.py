#!/usr/bin/env python3
"""迁移台账安全回写回归测试。"""

from __future__ import annotations

import csv
import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

from inventory import (
    FIELDNAMES,
    INDEX_FIELDNAMES,
    inventory_rows,
    refresh_ledger,
    validate_ledger_coverage,
)


def write_csv(path: Path, rows: list[dict[str, object]], fieldnames: list[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fieldnames, lineterminator="\r\n")
        writer.writeheader()
        writer.writerows(rows)


def read_csv(path: Path) -> list[dict[str, str]]:
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


class LedgerRefreshTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.ledger_dir = self.root / ".github/documentation-restructuring/migration-ledger"
        self.ledger_dir.mkdir(parents=True)
        self.index = self.ledger_dir.parent / "migration-ledger-index.csv"

    def tearDown(self) -> None:
        self.temp.cleanup()

    def source(self, relative: str, text: str = "# Source\n") -> Path:
        path = self.root / relative
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
        return path

    def write_shards(self, shards: dict[str, list[dict[str, object]]]) -> None:
        index_rows: list[dict[str, object]] = []
        for name, rows in shards.items():
            path = self.ledger_dir / name
            write_csv(path, rows, FIELDNAMES)
            zones = {str(item["source_zone"]) for item in rows}
            self.assertEqual(1, len(zones))
            index_rows.append(
                {
                    "file": name,
                    "source_zone": next(iter(zones)),
                    "row_count": len(rows),
                    "sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
                }
            )
        write_csv(self.index, index_rows, INDEX_FIELDNAMES)

    def test_refresh_updates_fingerprint_and_preserves_human_fields(self) -> None:
        source = self.source("docs/zh-CN/README.md")
        rows = inventory_rows(self.root)
        registered = dict(rows[0])
        registered.update(
            {
                "disposition": "retain",
                "target_path": "docs/zh-CN/README.md",
                "content_owner": "manual-owner",
                "tracking_issue": "#965",
                "validation_state": "fact-verified",
                "decision_state": "closed",
                "reason": "人工裁决保持不变",
            }
        )
        self.write_shards({"ledger-target-zh-CN-01.csv": [registered]})

        source.write_text("# Changed source\n", encoding="utf-8")
        current = inventory_rows(self.root)
        summary, errors = refresh_ledger(current, self.ledger_dir)

        self.assertEqual([], errors)
        self.assertEqual(1, summary["updated"])
        self.assertEqual(2, summary["files_changed"])
        refreshed = read_csv(self.ledger_dir / "ledger-target-zh-CN-01.csv")[0]
        self.assertEqual("manual-owner", refreshed["content_owner"])
        self.assertEqual("#965", refreshed["tracking_issue"])
        self.assertEqual("closed", refreshed["decision_state"])
        self.assertEqual("人工裁决保持不变", refreshed["reason"])
        self.assertEqual(str(current[0]["size_bytes"]), refreshed["size_bytes"])
        self.assertEqual(str(current[0]["sha256"]), refreshed["sha256"])
        raw = (self.ledger_dir / "ledger-target-zh-CN-01.csv").read_bytes()
        self.assertTrue(raw.startswith(b"\xef\xbb\xbf"))
        self.assertIn(b"\r\n", raw)
        self.assertEqual([], validate_ledger_coverage(current, self.ledger_dir))

        second, second_errors = refresh_ledger(current, self.ledger_dir)
        self.assertEqual([], second_errors)
        self.assertEqual(0, second["updated"])
        self.assertEqual(0, second["files_changed"])

    def test_dry_run_does_not_write(self) -> None:
        source = self.source("docs/zh-CN/README.md")
        rows = inventory_rows(self.root)
        self.write_shards({"ledger-target-zh-CN-01.csv": rows})
        ledger = self.ledger_dir / "ledger-target-zh-CN-01.csv"
        before_ledger = ledger.read_bytes()
        before_index = self.index.read_bytes()

        source.write_text("# Changed\n", encoding="utf-8")
        summary, errors = refresh_ledger(
            inventory_rows(self.root), self.ledger_dir, dry_run=True
        )

        self.assertEqual([], errors)
        self.assertEqual(1, summary["updated"])
        self.assertEqual(before_ledger, ledger.read_bytes())
        self.assertEqual(before_index, self.index.read_bytes())

    def test_new_asset_requires_explicit_governance_metadata(self) -> None:
        self.source("docs/zh-CN/README.md")
        initial = inventory_rows(self.root)
        self.write_shards({"ledger-target-zh-CN-01.csv": initial})
        self.source("docs/zh-CN/new.md", "# New\n")
        current = inventory_rows(self.root)
        before = (self.ledger_dir / "ledger-target-zh-CN-01.csv").read_bytes()

        _, errors = refresh_ledger(current, self.ledger_dir)

        self.assertTrue(any("tracking-issue" in error for error in errors))
        self.assertTrue(any("new-reason" in error for error in errors))
        self.assertEqual(before, (self.ledger_dir / "ledger-target-zh-CN-01.csv").read_bytes())

    def test_new_asset_is_registered_pending_with_explicit_metadata(self) -> None:
        self.source("docs/zh-CN/README.md")
        initial = inventory_rows(self.root)
        self.write_shards({"ledger-target-zh-CN-01.csv": initial})
        self.source("docs/zh-CN/new.md", "# New\n")
        current = inventory_rows(self.root)

        summary, errors = refresh_ledger(
            current,
            self.ledger_dir,
            tracking_issue="#1044",
            new_reason="新增资产待人工裁决",
        )

        self.assertEqual([], errors)
        self.assertEqual(1, summary["added"])
        rows = read_csv(self.ledger_dir / "ledger-target-zh-CN-01.csv")
        new_row = next(item for item in rows if item["source_path"] == "docs/zh-CN/new.md")
        self.assertEqual("#1044", new_row["tracking_issue"])
        self.assertEqual("新增资产待人工裁决", new_row["reason"])
        self.assertEqual("inventoried", new_row["validation_state"])
        self.assertEqual("pending", new_row["decision_state"])
        self.assertEqual([], validate_ledger_coverage(current, self.ledger_dir))

    def test_stale_asset_is_not_auto_deleted(self) -> None:
        source = self.source("docs/zh-CN/README.md")
        rows = inventory_rows(self.root)
        rows[0]["decision_state"] = "pending"
        self.write_shards({"ledger-target-zh-CN-01.csv": rows})
        source.unlink()

        summary, errors = refresh_ledger(inventory_rows(self.root), self.ledger_dir)

        self.assertEqual([], errors)
        self.assertEqual(0, summary["files_changed"])
        registered = read_csv(self.ledger_dir / "ledger-target-zh-CN-01.csv")
        self.assertEqual("docs/zh-CN/README.md", registered[0]["source_path"])
        coverage = validate_ledger_coverage(inventory_rows(self.root), self.ledger_dir)
        self.assertTrue(any("已失效资产" in error for error in coverage))

    def test_source_zone_change_moves_row_between_existing_shards(self) -> None:
        self.source("docs/zh-CN/README.md")
        self.source("docs/zh-CN/keep.md", "# Keep\n")
        target_rows = inventory_rows(self.root)
        target_row = next(
            item for item in target_rows if item["source_path"] == "docs/zh-CN/README.md"
        )
        keep_row = next(
            item for item in target_rows if item["source_path"] == "docs/zh-CN/keep.md"
        )
        legacy_row = dict(target_row)
        legacy_row["source_path"] = "docs/00-project/closed.md"
        legacy_row["source_zone"] = "legacy-docs"
        legacy_row["authority_state"] = "migration-input"
        legacy_row["decision_state"] = "closed"
        self.write_shards(
            {
                "ledger-target-zh-CN-01.csv": [target_row, keep_row],
                "ledger-legacy-docs-01.csv": [legacy_row],
            }
        )

        moved_row = dict(target_row)
        moved_row["source_zone"] = "legacy-docs"
        moved_row["authority_state"] = "migration-input"
        current = [moved_row, keep_row]
        summary, errors = refresh_ledger(current, self.ledger_dir)

        self.assertEqual([], errors)
        self.assertEqual(1, summary["moved"])
        refreshed_target = read_csv(self.ledger_dir / "ledger-target-zh-CN-01.csv")
        refreshed_legacy = read_csv(self.ledger_dir / "ledger-legacy-docs-01.csv")
        self.assertFalse(
            any(item["source_path"] == "docs/zh-CN/README.md" for item in refreshed_target)
        )
        self.assertTrue(
            any(item["source_path"] == "docs/zh-CN/README.md" for item in refreshed_legacy)
        )
        self.assertTrue(
            any(item["source_path"] == "docs/zh-CN/keep.md" for item in refreshed_target)
        )

    def test_missing_target_zone_shard_fails_closed(self) -> None:
        self.source("docs/zh-CN/README.md")
        rows = inventory_rows(self.root)
        self.write_shards({"ledger-target-zh-CN-01.csv": rows})
        rows[0]["source_zone"] = "missing-zone"

        _, errors = refresh_ledger(rows, self.ledger_dir)

        self.assertTrue(any("没有可承载" in error for error in errors))


if __name__ == "__main__":
    unittest.main()
