#!/usr/bin/env python3
"""生成 Huayan 文档清单与迁移台账，并校验逐项登记覆盖率。"""

from __future__ import annotations

import argparse
import csv
import hashlib
import re
from collections import Counter
from pathlib import Path


TEXT_SUFFIXES = {".md", ".mdx", ".rst", ".txt", ".adoc"}
ASSET_SUFFIXES = {".png", ".jpg", ".jpeg", ".svg", ".gif", ".webp", ".drawio", ".puml", ".mmd"}
ENTRY_DOCUMENTS = {"AGENTS.md", "CHANGELOG.md", "SECURITY.md"}
CONTROL_ROOT = Path(".github/documentation-restructuring")
FIELDNAMES = [
    "source_path",
    "file_type",
    "size_bytes",
    "sha256",
    "source_zone",
    "authority_state",
    "disposition",
    "target_category",
    "target_path",
    "canonical_topic",
    "conflict_group",
    "merge_sources",
    "content_owner",
    "approver",
    "tracking_issue",
    "migration_pr",
    "validation_state",
    "decision_state",
    "reason",
]
REQUIRED_LEDGER_VALUES = {
    "source_path",
    "sha256",
    "source_zone",
    "authority_state",
    "disposition",
    "tracking_issue",
    "validation_state",
    "decision_state",
    "reason",
}
DECISION_STATES = {"pending", "decided", "migrated", "closed"}
P0_IDS = {
    "P0-GOV",
    "P0-ENG",
    "P0-PROD",
    "P0-BIZ",
    "P0-REQ",
    "P0-ARCH-VIEWS",
    "P0-ARCH-CORE",
    "P0-SWD",
    "P0-DEV",
    "P0-SEC",
    "P0-OPS",
    "P0-UX",
    "P0-VV",
    "P0-REL",
    "P0-USER",
    "P0-NAV",
}
P0_STATUS_DISPLAY = {
    "covered": "已覆盖",
    "partial": "部分覆盖",
    "missing": "缺失",
    "blocked": "受阻",
}

OWNER_BY_CATEGORY = {
    "00-文档治理": "documentation-governance-owner",
    "01-工程管理": "engineering-management-owner",
    "02-产品定义": "product-owner",
    "03-需求规格": "requirements-owner",
    "04-系统架构": "architecture-owner",
    "05-软件设计": "software-design-owner",
    "06-体验设计": "ux-owner",
    "07-开发指南": "development-owner",
    "08-安全合规": "security-compliance-owner",
    "09-部署运维": "operations-owner",
    "10-测试验收": "qa-owner",
    "11-版本发布": "release-owner",
    "12-用户文档": "user-documentation-owner",
}


def decision_for(path: Path) -> tuple[str, str]:
    posix = path.as_posix()
    if posix.startswith("docs/zh-CN/"):
        return "retain-or-review", "目标中文体系：核对事实源、状态和文档外壳"
    if posix.startswith(("docs/en-US/", "docs/de-DE/", "docs/ru-RU/")):
        return "translation-review", "受控译文：核对源修订和翻译覆盖等级"
    if posix.startswith("docs/huayan/"):
        return "migrate-review", "迁移输入：按事实主题簇合并、拆分或重写"
    if posix.startswith(
        (
            "docs/00-project/",
            "docs/01-product/",
            "docs/02-roadmap/",
            "docs/03-architecture/",
            "docs/04-development/",
            "docs/05-ai-project-os/",
            "docs/06-design/",
            "docs/07-release/",
            "docs/architecture/",
        )
    ):
        return "legacy-review", "旧体系：不得新增，逐篇裁决后迁移或归档"
    if posix.startswith("docs/"):
        return "unclassified-review", "docs 内其他内容：必须人工确定目标类别"
    if path.name.lower().startswith("readme") or path.name in ENTRY_DOCUMENTS:
        return "entry-review", "仓库或组件入口：核对与中央文档的链接边界"
    return "component-review", "代码旁文档：确认只描述组件局部事实"


def classification_for(path: Path) -> tuple[str, str, str, str]:
    posix = path.as_posix()
    if posix.startswith("docs/zh-CN/"):
        parts = posix.split("/")
        category = parts[2] if len(parts) > 2 else ""
        return (
            "target-zh-CN",
            "controlled-target",
            category,
            OWNER_BY_CATEGORY.get(category, ""),
        )
    if posix.startswith(("docs/en-US/", "docs/de-DE/", "docs/ru-RU/")):
        return "controlled-translation", "derived-review", "", ""
    if posix.startswith("docs/huayan/"):
        return "huayan-migration-input", "migration-input", "", ""
    if posix.startswith(
        (
            "docs/00-project/",
            "docs/01-product/",
            "docs/02-roadmap/",
            "docs/03-architecture/",
            "docs/04-development/",
            "docs/05-ai-project-os/",
            "docs/06-design/",
            "docs/07-release/",
            "docs/architecture/",
        )
    ):
        return "legacy-docs", "migration-input", "", ""
    if posix.startswith("docs/"):
        return "docs-unclassified", "unclassified", "", ""
    if posix == "AGENTS.md" or posix.startswith(".agents/"):
        return "ai-governance", "controlled-special", "", ""
    return "code-adjacent", "local-fact-review", "", ""


def iter_documents(root: Path):
    """枚举中央文档资产、仓库入口和组件级文档，排除自指纹控制数据。"""
    excluded_parts = {".git", "build", "node_modules", ".cache", "__pycache__"}
    docs_root = root / "docs"
    control_root = root / CONTROL_ROOT
    for path in sorted(root.rglob("*")):
        if not path.is_file() or any(part in excluded_parts for part in path.parts):
            continue
        if control_root == path or control_root in path.parents:
            continue
        suffix = path.suffix.lower()
        under_docs = docs_root in path.parents
        is_entry = path.name.lower().startswith("readme") or path.name in ENTRY_DOCUMENTS
        if under_docs or suffix in TEXT_SUFFIXES or suffix in ASSET_SUFFIXES or is_entry:
            yield path


def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for block in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def inventory_rows(root: Path) -> list[dict[str, object]]:
    rows: list[dict[str, object]] = []
    for path in iter_documents(root):
        rel = path.relative_to(root)
        disposition, reason = decision_for(rel)
        zone, authority, category, owner = classification_for(rel)
        rows.append(
            {
                "source_path": rel.as_posix(),
                "file_type": path.suffix.lower().lstrip(".") or "none",
                "size_bytes": path.stat().st_size,
                "sha256": digest(path),
                "source_zone": zone,
                "authority_state": authority,
                "disposition": disposition,
                "target_category": category,
                "target_path": "",
                "canonical_topic": "",
                "conflict_group": "",
                "merge_sources": "",
                "content_owner": owner,
                "approver": "project-owner" if category else "",
                "tracking_issue": "#932",
                "migration_pr": "",
                "validation_state": "inventoried",
                "decision_state": "pending",
                "reason": reason,
            }
        )
    return rows


def validate_ledger_coverage(
    rows: list[dict[str, object]],
    ledger_path: Path,
) -> list[str]:
    if not ledger_path.exists():
        return [f"缺少已提交迁移台账：{ledger_path}"]
    files = sorted(ledger_path.glob("ledger-*.csv")) if ledger_path.is_dir() else [ledger_path]
    if not files:
        return [f"迁移台账目录没有 ledger-*.csv 分片：{ledger_path}"]
    ledger_paths: list[str] = []
    rows_by_file: dict[str, list[dict[str, str]]] = {}
    errors: list[str] = []
    for file in files:
        with file.open(encoding="utf-8-sig", newline="") as stream:
            reader = csv.DictReader(stream)
            missing_fields = [field for field in FIELDNAMES if field not in (reader.fieldnames or [])]
            if missing_fields:
                return [f"迁移台账分片 {file.name} 缺少字段：{', '.join(missing_fields)}"]
            file_rows = list(reader)
            rows_by_file[file.name] = file_rows
            for line_number, item in enumerate(file_rows, 2):
                ledger_paths.append(item["source_path"])
                for field in REQUIRED_LEDGER_VALUES:
                    if not item[field].strip():
                        errors.append(f"迁移台账 {file.name}:{line_number} 缺少值：{field}")
                if item["decision_state"] not in DECISION_STATES:
                    errors.append(
                        f"迁移台账 {file.name}:{line_number} decision_state 非法："
                        f"{item['decision_state']}"
                    )
                if not re.fullmatch(r"[0-9a-f]{64}", item["sha256"]):
                    errors.append(f"迁移台账 {file.name}:{line_number} sha256 非法")

    duplicates = sorted(path for path, count in Counter(ledger_paths).items() if count > 1)
    errors.extend(f"迁移台账 source_path 重复：{path}" for path in duplicates)
    current_paths = {str(row["source_path"]) for row in rows}
    registered_paths = set(ledger_paths)
    for path in sorted(current_paths - registered_paths):
        errors.append(f"文档资产未登记到迁移台账：{path}")

    if ledger_path.is_dir():
        index_path = ledger_path.parent / "migration-ledger-index.csv"
        if not index_path.exists():
            errors.append(f"缺少迁移台账分片索引：{index_path}")
        else:
            with index_path.open(encoding="utf-8-sig", newline="") as stream:
                index_rows = {item["file"]: item for item in csv.DictReader(stream)}
            if set(index_rows) != set(rows_by_file):
                errors.append("迁移台账分片索引与实际文件集合不一致")
            for name, file_rows in rows_by_file.items():
                item = index_rows.get(name)
                if not item:
                    continue
                file = ledger_path / name
                if item.get("row_count") != str(len(file_rows)):
                    errors.append(f"迁移台账分片索引行数不一致：{name}")
                if item.get("sha256") != digest(file):
                    errors.append(f"迁移台账分片索引摘要不一致：{name}")
    return errors


def validate_p0_coverage(path: Path) -> list[str]:
    if not path.exists():
        return [f"缺少 P0 必备文档覆盖矩阵：{path}"]
    text = path.read_text(encoding="utf-8")
    matches = list(
        re.finditer(
            r"(?ms)^  - id: (?P<id>P0-[A-Z-]+)\n(?P<body>.*?)(?=^  - id: |\Z)",
            text,
        )
    )
    actual_ids = {match.group("id") for match in matches}
    errors = [
        f"P0 覆盖矩阵缺少条目：{item}"
        for item in sorted(P0_IDS - actual_ids)
    ]
    errors.extend(
        f"P0 覆盖矩阵存在未知条目：{item}"
        for item in sorted(actual_ids - P0_IDS)
    )
    for match in matches:
        item_id = match.group("id")
        body = match.group("body")
        values: dict[str, str] = {}
        for field in ("target_category", "owner", "status", "display_status", "batch"):
            item = re.search(rf"(?m)^    {field}: (.+)$", body)
            if not item:
                errors.append(f"P0 覆盖矩阵 {item_id} 缺少字段：{field}")
            else:
                values[field] = item.group(1).strip()
        status = values.get("status")
        if status and status not in P0_STATUS_DISPLAY:
            errors.append(f"P0 覆盖矩阵 {item_id} 状态码非法：{status}")
        elif status and values.get("display_status") != P0_STATUS_DISPLAY[status]:
            errors.append(
                f"P0 覆盖矩阵 {item_id} 状态未本地化："
                f"{status} 应显示“{P0_STATUS_DISPLAY[status]}”"
            )
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    parser.add_argument("--output", default="build/docs/migration-ledger.csv")
    parser.add_argument(
        "--check-ledger",
        nargs="?",
        const=".github/documentation-restructuring/migration-ledger",
        help="校验当前资产已被提交台账覆盖；可选指定台账路径",
    )
    args = parser.parse_args()

    root = Path(args.root).resolve()
    output = (root / args.output).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    rows = inventory_rows(root)

    with output.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDNAMES)
        writer.writeheader()
        writer.writerows(rows)

    try:
        display_output = output.relative_to(root)
    except ValueError:
        display_output = output
    print(f"文档清单：{len(rows)} 项 -> {display_output}")

    if args.check_ledger:
        ledger_path = (root / args.check_ledger).resolve()
        errors = validate_ledger_coverage(rows, ledger_path)
        errors.extend(
            validate_p0_coverage(
                root / ".github/documentation-restructuring/p0-coverage.yaml"
            )
        )
        if errors:
            print("迁移台账覆盖校验失败：")
            for error in errors:
                print(f"- {error}")
            return 1
        print("迁移台账覆盖校验通过：当前文档资产已全部登记。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
