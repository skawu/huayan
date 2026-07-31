#!/usr/bin/env python3
"""Validate Huayan ADR allocation registry and render its human index.

The registry is the machine source for ADR numbers and allocation state. ADR
Markdown files remain the normative source for effective decision content.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[2]
REGISTRY_PATH = REPO_ROOT / ".github" / "architecture" / "adr-registry.json"
ADR_DIR = REPO_ROOT / "docs" / "zh-CN" / "04-系统架构" / "ADR"
INDEX_PATH = ADR_DIR / "README.md"
INDEX_BEGIN = "<!-- ADR-REGISTRY:BEGIN -->"
INDEX_END = "<!-- ADR-REGISTRY:END -->"
ADR_ID_RE = re.compile(r"^ADR-HY-(\d{3})$")
ADR_FILE_RE = re.compile(r"^ADR-HY-(\d{3})-.+\.md$")
ALLOCATION_STATES = {"reserved", "active", "closed"}
DOCUMENT_LIFECYCLES = {
    "draft",
    "in-review",
    "approved",
    "effective",
    "superseded",
    "withdrawn",
}
LIFECYCLE_ZH = {
    "draft": "草稿",
    "in-review": "评审中",
    "approved": "已批准",
    "effective": "已生效",
    "superseded": "已替代",
    "withdrawn": "已撤销",
}


class RegistryError(Exception):
    """Raised when the ADR registry violates a governance invariant."""


def load_registry() -> dict[str, Any]:
    try:
        return json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise RegistryError(f"ADR registry does not exist: {REGISTRY_PATH}") from exc
    except json.JSONDecodeError as exc:
        raise RegistryError(f"ADR registry is invalid JSON: {exc}") from exc


def parse_frontmatter(path: Path) -> dict[str, str]:
    text = path.read_text(encoding="utf-8")
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        raise RegistryError(f"ADR is missing YAML frontmatter: {path}")

    metadata: dict[str, str] = {}
    for line in lines[1:]:
        if line.strip() == "---":
            return metadata
        if not line or line[0].isspace() or ":" not in line:
            continue
        key, value = line.split(":", 1)
        metadata[key.strip()] = value.strip().strip('"').strip("'")

    raise RegistryError(f"ADR frontmatter is not closed: {path}")


def validate_registry(registry: dict[str, Any]) -> list[dict[str, Any]]:
    errors: list[str] = []
    records = registry.get("records")
    if not isinstance(records, list):
        raise RegistryError("registry.records must be an array")

    numbers: set[int] = set()
    doc_ids: set[str] = set()
    paths: set[str] = set()
    records_by_doc_id: dict[str, dict[str, Any]] = {}

    for index, record in enumerate(records):
        prefix = f"records[{index}]"
        if not isinstance(record, dict):
            errors.append(f"{prefix} must be an object")
            continue

        number = record.get("number")
        doc_id = record.get("doc_id")
        title = record.get("title")
        allocation_state = record.get("allocation_state")
        lifecycle = record.get("document_lifecycle")
        source_path = record.get("source_path")

        if not isinstance(number, int) or number <= 0:
            errors.append(f"{prefix}.number must be a positive integer")
            continue
        if number in numbers:
            errors.append(f"ADR number is duplicated: {number:03d}")
        numbers.add(number)

        expected_doc_id = f"ADR-HY-{number:03d}"
        if doc_id != expected_doc_id:
            errors.append(f"{prefix}.doc_id must be {expected_doc_id}, got {doc_id!r}")
        if not isinstance(doc_id, str) or not ADR_ID_RE.fullmatch(doc_id):
            errors.append(f"{prefix}.doc_id is invalid: {doc_id!r}")
        elif doc_id in doc_ids:
            errors.append(f"ADR doc_id is duplicated: {doc_id}")
        else:
            doc_ids.add(doc_id)
            records_by_doc_id[doc_id] = record

        if not isinstance(title, str) or not title.strip():
            errors.append(f"{prefix}.title must be a non-empty string")
        if allocation_state not in ALLOCATION_STATES:
            errors.append(
                f"{prefix}.allocation_state must be one of {sorted(ALLOCATION_STATES)}"
            )
        if lifecycle not in DOCUMENT_LIFECYCLES:
            errors.append(
                f"{prefix}.document_lifecycle must be one of "
                f"{sorted(DOCUMENT_LIFECYCLES)}"
            )
        if not isinstance(source_path, str) or not source_path:
            errors.append(f"{prefix}.source_path must be a non-empty repository path")
            continue
        if source_path in paths:
            errors.append(f"ADR source_path is duplicated: {source_path}")
        paths.add(source_path)

        filename_match = ADR_FILE_RE.fullmatch(Path(source_path).name)
        if not filename_match or int(filename_match.group(1)) != number:
            errors.append(
                f"{prefix}.source_path filename must start with {expected_doc_id}-"
            )

        source_file = REPO_ROOT / source_path
        if allocation_state == "active" and not source_file.is_file():
            errors.append(f"active ADR file does not exist: {source_path}")
        if source_file.is_file():
            try:
                metadata = parse_frontmatter(source_file)
            except RegistryError as exc:
                errors.append(str(exc))
            else:
                if metadata.get("doc_id") != doc_id:
                    errors.append(
                        f"ADR metadata doc_id mismatch for {source_path}: "
                        f"{metadata.get('doc_id')!r} != {doc_id!r}"
                    )
                if metadata.get("title") != title:
                    errors.append(
                        f"ADR metadata title mismatch for {source_path}: "
                        f"{metadata.get('title')!r} != {title!r}"
                    )
                if metadata.get("lifecycle_code") != lifecycle:
                    errors.append(
                        f"ADR lifecycle mismatch for {source_path}: "
                        f"{metadata.get('lifecycle_code')!r} != {lifecycle!r}"
                    )

    if numbers:
        next_number = registry.get("next_unassigned_number")
        if not isinstance(next_number, int) or next_number <= max(numbers):
            errors.append(
                "next_unassigned_number must be an integer greater than every "
                "allocated ADR number"
            )

    for path in ADR_DIR.glob("ADR-HY-*.md"):
        match = ADR_FILE_RE.fullmatch(path.name)
        if not match:
            errors.append(f"ADR filename is invalid: {path.relative_to(REPO_ROOT)}")
            continue
        doc_id = f"ADR-HY-{int(match.group(1)):03d}"
        record = records_by_doc_id.get(doc_id)
        if record is None:
            errors.append(f"ADR file is not registered: {path.relative_to(REPO_ROOT)}")
        elif Path(record["source_path"]) != path.relative_to(REPO_ROOT):
            errors.append(
                f"ADR registered path mismatch for {doc_id}: "
                f"{record['source_path']} != {path.relative_to(REPO_ROOT)}"
            )

    if errors:
        raise RegistryError("\n".join(f"- {error}" for error in errors))

    return sorted(records, key=lambda item: item["number"])


def render_registry_section(records: list[dict[str, Any]]) -> str:
    effective = [
        record
        for record in records
        if record["allocation_state"] == "active"
        and record["document_lifecycle"] == "effective"
    ]
    reserved = [record for record in records if record["allocation_state"] == "reserved"]
    closed = [record for record in records if record["allocation_state"] == "closed"]

    lines = [INDEX_BEGIN, "", "## 已生效架构决策", ""]
    lines.extend(
        [
            "| 编号 | 决策 | 状态 | 责任追踪 |",
            "|---|---|---|---|",
        ]
    )
    for record in effective:
        filename = Path(record["source_path"]).name
        tracking = " / ".join(
            value
            for value in (record.get("issue"), record.get("pull_request"))
            if value
        )
        lines.append(
            f"| [{record['doc_id']}]({filename}) | {record['title']} | "
            f"{LIFECYCLE_ZH[record['document_lifecycle']]} | {tracking or '—'} |"
        )

    lines.extend(
        [
            "",
            "## 已保留编号",
            "",
            "已保留编号表示编号已经分配，不表示决策已批准或已生效。评审中 ADR 不进入“已生效架构决策”入口。",
            "",
            "| 编号 | 目标决策 | 分配状态 | 文档状态 | 责任追踪 |",
            "|---|---|---|---|---|",
        ]
    )
    for record in reserved:
        tracking = " / ".join(
            value
            for value in (record.get("issue"), record.get("pull_request"))
            if value
        )
        lines.append(
            f"| {record['doc_id']} | {record['title']} | 已保留 | "
            f"{LIFECYCLE_ZH[record['document_lifecycle']]} | {tracking or '—'} |"
        )

    if closed:
        lines.extend(
            [
                "",
                "## 已关闭编号",
                "",
                "| 编号 | 决策 | 文档状态 | 责任追踪 |",
                "|---|---|---|---|",
            ]
        )
        for record in closed:
            tracking = " / ".join(
                value
                for value in (record.get("issue"), record.get("pull_request"))
                if value
            )
            lines.append(
                f"| {record['doc_id']} | {record['title']} | "
                f"{LIFECYCLE_ZH[record['document_lifecycle']]} | {tracking or '—'} |"
            )

    lines.extend(["", INDEX_END])
    return "\n".join(lines)


def update_or_check_index(records: list[dict[str, Any]], write: bool) -> None:
    try:
        text = INDEX_PATH.read_text(encoding="utf-8")
    except FileNotFoundError as exc:
        raise RegistryError(f"ADR index does not exist: {INDEX_PATH}") from exc

    if INDEX_BEGIN not in text or INDEX_END not in text:
        raise RegistryError("ADR index is missing generated registry markers")

    before, remainder = text.split(INDEX_BEGIN, 1)
    _, after = remainder.split(INDEX_END, 1)
    expected = render_registry_section(records)
    rendered = before.rstrip() + "\n\n" + expected + "\n" + after.lstrip("\n")

    if write:
        INDEX_PATH.write_text(rendered, encoding="utf-8")
        return
    if text != rendered:
        raise RegistryError(
            "ADR index is stale; run: python tools/docs/validate_adr_registry.py --write-index"
        )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--write-index",
        action="store_true",
        help="rewrite the generated section in the ADR index",
    )
    args = parser.parse_args()

    try:
        registry = load_registry()
        records = validate_registry(registry)
        update_or_check_index(records, write=args.write_index)
    except RegistryError as exc:
        print(f"ADR registry validation failed:\n{exc}", file=sys.stderr)
        return 1

    print(f"ADR registry validation passed: {len(records)} records")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
