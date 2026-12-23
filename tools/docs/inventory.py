#!/usr/bin/env python3
"""生成 Huayan 文档清单与迁移台账，并校验逐项登记覆盖率。"""

from __future__ import annotations

import argparse
import csv
import hashlib
import io
import os
import re
import subprocess
from collections import Counter, defaultdict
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
INDEX_FIELDNAMES = ["file", "source_zone", "row_count", "sha256"]
IMMUTABLE_LEDGER_FIELDS = (
    "file_type",
    "size_bytes",
    "sha256",
    "source_zone",
    "authority_state",
)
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
P0_SOURCE_PLAN = "HY-DOC-GOV-001@7.1"
P0_REQUIRED = {
    "P0-GOV": ["文档治理标准", "信息架构", "分类存放规则", "事实源登记表", "术语表"],
    "P0-ENG": ["生命周期裁剪", "配置管理", "质量保证", "风险管理"],
    "P0-PROD": ["产品定义", "产品边界", "角色", "能力地图"],
    "P0-BIZ": ["场景架构总览", "业务架构总览"],
    "P0-REQ": ["利益相关方需求", "系统需求", "软件需求", "质量属性需求", "安全需求"],
    "P0-ARCH-VIEWS": ["架构说明总览", "系统上下文", "逻辑视图", "运行视图", "数据视图", "集成视图", "部署视图"],
    "P0-ARCH-CORE": ["模型驱动核心架构", "Designer架构", "Runtime架构", "服务目录"],
    "P0-SWD": ["工程文档模型", "模型资产", "Designer核心详细设计", "Runtime核心详细设计"],
    "P0-DEV": ["开发者快速开始", "本地构建测试", "源码边界"],
    "P0-SEC": ["安全适用性", "安全开发生命周期", "威胁模型", "依赖与许可证基线"],
    "P0-OPS": ["部署总览", "安装", "配置", "升级回滚", "故障诊断"],
    "P0-UX": ["体验原则", "设计系统", "Designer交互设计入口", "Runtime交互设计入口"],
    "P0-VV": ["验证确认策略", "系统测试规格", "用户验收规格", "L0-L6追踪矩阵"],
    "P0-REL": ["版本策略", "兼容策略", "支持策略", "发布门禁"],
    "P0-USER": ["用户文档总览", "Designer用户指南", "Runtime操作指南"],
    "P0-NAV": ["docs总入口", "各角色阅读路径"],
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
    # Gitlinks represent separate versioned repositories. Their READMEs and
    # build files must not change the Huayan ledger when a developer
    # initializes or updates a locked third-party submodule.
    gitlinks: set[Path] = set()
    if (root / ".git").exists():
        entries = subprocess.check_output(["git", "-C", str(root), "ls-files", "--stage", "-z"])
        for entry in entries.split(b"\0"):
            if entry.startswith(b"160000 "):
                gitlinks.add(root / os.fsdecode(entry.split(b"\t", 1)[1]))
    paths: list[Path] = []
    for directory, subdirs, files in os.walk(root):
        parent = Path(directory)
        subdirs[:] = [name for name in subdirs if name not in excluded_parts
                      and parent / name not in gitlinks and parent / name != control_root]
        paths.extend(parent / name for name in files)
    for path in sorted(paths):
        if not path.is_file() or any(part in excluded_parts for part in path.parts):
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


def _read_csv(path: Path, fieldnames: list[str]) -> tuple[list[dict[str, str]], list[str]]:
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        missing = [field for field in fieldnames if field not in (reader.fieldnames or [])]
        if missing:
            return [], [f"{path.name} 缺少字段：{', '.join(missing)}"]
        return list(reader), []


def _render_csv(rows: list[dict[str, object]], fieldnames: list[str]) -> bytes:
    buffer = io.StringIO(newline="")
    writer = csv.DictWriter(buffer, fieldnames=fieldnames, lineterminator="\r\n")
    writer.writeheader()
    writer.writerows(rows)
    return buffer.getvalue().encode("utf-8-sig")


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def refresh_ledger(
    rows: list[dict[str, object]],
    ledger_path: Path,
    *,
    tracking_issue: str | None = None,
    new_reason: str | None = None,
    dry_run: bool = False,
) -> tuple[dict[str, int], list[str]]:
    """安全刷新迁移台账的机器盘点字段并同步分片索引。

    人工裁决字段保持不变。新增资产只有在显式提供 tracking_issue 与
    new_reason 时才会登记，并保持 pending/inventoried 状态。
    """

    summary = {"updated": 0, "moved": 0, "added": 0, "files_changed": 0}
    errors: list[str] = []
    if not ledger_path.exists():
        return summary, [f"缺少已提交迁移台账：{ledger_path}"]

    files = sorted(ledger_path.glob("ledger-*.csv")) if ledger_path.is_dir() else [ledger_path]
    if not files:
        return summary, [f"迁移台账目录没有 ledger-*.csv 分片：{ledger_path}"]

    rows_by_file: dict[str, list[dict[str, str]]] = {}
    original_bytes: dict[str, bytes] = {}
    path_locations: dict[str, str] = {}
    shard_zones: dict[str, str] = {}

    for file in files:
        file_rows, read_errors = _read_csv(file, FIELDNAMES)
        errors.extend(read_errors)
        if read_errors:
            continue
        rows_by_file[file.name] = file_rows
        original_bytes[file.name] = file.read_bytes()
        zones = {item.get("source_zone", "") for item in file_rows}
        if len(zones) != 1:
            errors.append(f"迁移台账分片来源区域不唯一：{file.name}")
        else:
            shard_zones[file.name] = next(iter(zones))
        for item in file_rows:
            source_path = item.get("source_path", "")
            if source_path in path_locations:
                errors.append(f"迁移台账 source_path 重复：{source_path}")
            else:
                path_locations[source_path] = file.name

    if errors:
        return summary, errors

    current_by_path = {str(row["source_path"]): row for row in rows}
    missing_paths = sorted(set(current_by_path) - set(path_locations))
    if missing_paths:
        if not tracking_issue or not re.fullmatch(r"#[1-9][0-9]*", tracking_issue):
            errors.append("登记新增资产必须显式提供合法 --tracking-issue（格式 #数字）")
        if not new_reason or not new_reason.strip():
            errors.append("登记新增资产必须显式提供非空 --new-reason")
    if errors:
        return summary, errors

    refreshed_by_file: dict[str, list[dict[str, str]]] = {}
    additions_by_zone: dict[str, list[dict[str, str]]] = defaultdict(list)

    for file_name, file_rows in rows_by_file.items():
        refreshed_rows: list[dict[str, str]] = []
        for registered in file_rows:
            source_path = registered["source_path"]
            current = current_by_path.get(source_path)
            if current is None:
                refreshed_rows.append(dict(registered))
                continue

            updated = dict(registered)
            changed = False
            for field in IMMUTABLE_LEDGER_FIELDS:
                value = str(current[field])
                if updated.get(field, "") != value:
                    updated[field] = value
                    changed = True
            if changed:
                summary["updated"] += 1

            target_zone = updated["source_zone"]
            if target_zone != shard_zones[file_name]:
                additions_by_zone[target_zone].append(updated)
                summary["moved"] += 1
            else:
                refreshed_rows.append(updated)
        refreshed_by_file[file_name] = refreshed_rows

    for source_path in missing_paths:
        current = current_by_path[source_path]
        new_row = {field: str(current.get(field, "")) for field in FIELDNAMES}
        new_row["tracking_issue"] = tracking_issue or ""
        new_row["reason"] = (new_reason or "").strip()
        new_row["validation_state"] = "inventoried"
        new_row["decision_state"] = "pending"
        additions_by_zone[new_row["source_zone"]].append(new_row)
        summary["added"] += 1

    zone_shards: dict[str, list[str]] = defaultdict(list)
    for file_name, zone in shard_zones.items():
        zone_shards[zone].append(file_name)
    for zone, additions in additions_by_zone.items():
        candidates = sorted(zone_shards.get(zone, []))
        if not candidates:
            errors.append(f"没有可承载 source_zone={zone} 的迁移台账分片")
            continue
        target_file = candidates[-1]
        refreshed_by_file[target_file].extend(
            sorted(additions, key=lambda item: item["source_path"])
        )

    if errors:
        return summary, errors

    all_paths = [
        item["source_path"]
        for file_rows in refreshed_by_file.values()
        for item in file_rows
    ]
    duplicates = sorted(path for path, count in Counter(all_paths).items() if count > 1)
    if duplicates:
        return summary, [f"刷新后迁移台账 source_path 重复：{path}" for path in duplicates]

    rendered_by_file = {
        file_name: _render_csv(file_rows, FIELDNAMES)
        for file_name, file_rows in refreshed_by_file.items()
    }
    changed_files = [
        file_name
        for file_name, data in rendered_by_file.items()
        if original_bytes[file_name] != data
    ]

    index_path: Path | None = None
    index_data: bytes | None = None
    if ledger_path.is_dir():
        index_path = ledger_path.parent / "migration-ledger-index.csv"
        if not index_path.exists():
            return summary, [f"缺少迁移台账分片索引：{index_path}"]
        index_rows, index_errors = _read_csv(index_path, INDEX_FIELDNAMES)
        if index_errors:
            return summary, index_errors
        index_names = [item["file"] for item in index_rows]
        if len(index_names) != len(set(index_names)):
            return summary, ["迁移台账分片索引 file 重复"]
        if set(index_names) != set(refreshed_by_file):
            return summary, ["迁移台账分片索引与实际文件集合不一致"]

        refreshed_index: list[dict[str, object]] = []
        for item in index_rows:
            file_name = item["file"]
            file_rows = refreshed_by_file[file_name]
            zones = {row["source_zone"] for row in file_rows}
            if len(zones) != 1:
                return summary, [f"刷新后迁移台账分片来源区域不唯一：{file_name}"]
            refreshed_index.append(
                {
                    "file": file_name,
                    "source_zone": next(iter(zones)),
                    "row_count": len(file_rows),
                    "sha256": _sha256_bytes(rendered_by_file[file_name]),
                }
            )
        index_data = _render_csv(refreshed_index, INDEX_FIELDNAMES)
        if index_path.read_bytes() != index_data:
            changed_files.append(index_path.name)

    summary["files_changed"] = len(changed_files)
    if dry_run:
        return summary, []

    for file in files:
        data = rendered_by_file[file.name]
        if file.read_bytes() != data:
            file.write_bytes(data)
    if index_path is not None and index_data is not None and index_path.read_bytes() != index_data:
        index_path.write_bytes(index_data)
    return summary, []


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
    current_by_path = {str(row["source_path"]): row for row in rows}
    ledger_by_path = {
        item["source_path"]: item
        for file_rows in rows_by_file.values()
        for item in file_rows
    }
    current_paths = set(current_by_path)
    registered_paths = set(ledger_by_path)
    for path in sorted(current_paths - registered_paths):
        errors.append(f"文档资产未登记到迁移台账：{path}")
    for path in sorted(registered_paths - current_paths):
        state = ledger_by_path[path].get("decision_state", "")
        if state not in {"migrated", "closed"}:
            errors.append(f"迁移台账存在未闭环的已失效资产：{path}")

    for path in sorted(current_paths & registered_paths):
        current = current_by_path[path]
        registered = ledger_by_path[path]
        for field in IMMUTABLE_LEDGER_FIELDS:
            if str(registered.get(field, "")) != str(current[field]):
                errors.append(
                    f"迁移台账盘点字段漂移：{path} {field} "
                    f"登记={registered.get(field, '')!r} 当前={current[field]!r}"
                )

    if ledger_path.is_dir():
        index_path = ledger_path.parent / "migration-ledger-index.csv"
        if not index_path.exists():
            errors.append(f"缺少迁移台账分片索引：{index_path}")
        else:
            with index_path.open(encoding="utf-8-sig", newline="") as stream:
                raw_index_rows = list(csv.DictReader(stream))
            index_names = [item.get("file", "") for item in raw_index_rows]
            duplicate_index_names = sorted(
                name for name, count in Counter(index_names).items() if count > 1
            )
            errors.extend(
                f"迁移台账分片索引 file 重复：{name}"
                for name in duplicate_index_names
            )
            index_rows = {item.get("file", ""): item for item in raw_index_rows}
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
                zones = {row.get("source_zone", "") for row in file_rows}
                if len(zones) != 1 or item.get("source_zone") not in zones:
                    errors.append(f"迁移台账分片索引来源区域不一致：{name}")
    return errors


def _inline_list(body: str, field: str) -> tuple[list[str] | None, str | None]:
    match = re.search(rf"(?m)^    {field}: \[(.*)\]$", body)
    if not match:
        return None, f"缺少或未使用行内列表字段：{field}"
    raw = match.group(1).strip()
    if not raw:
        return [], None
    values = [item.strip().strip('"').strip("'") for item in raw.split(",")]
    if any(not item for item in values):
        return None, f"列表字段含空项：{field}"
    if len(values) != len(set(values)):
        return None, f"列表字段含重复项：{field}"
    return values, None


def validate_p0_coverage(path: Path) -> list[str]:
    if not path.exists():
        return [f"缺少 P0 必备文档覆盖矩阵：{path}"]
    text = path.read_text(encoding="utf-8")
    errors: list[str] = []
    source_plan = re.search(r'(?m)^source_plan: "?([^"\n]+)"?$', text)
    if not source_plan or source_plan.group(1) != P0_SOURCE_PLAN:
        errors.append(f"P0 覆盖矩阵 source_plan 必须为 {P0_SOURCE_PLAN}")

    matches = list(
        re.finditer(
            r"(?ms)^  - id: (?P<id>P0-[A-Z-]+)\n(?P<body>.*?)(?=^  - id: |\Z)",
            text,
        )
    )
    item_ids = [match.group("id") for match in matches]
    actual_ids = set(item_ids)
    errors.extend(
        f"P0 覆盖矩阵条目重复：{item}"
        for item, count in sorted(Counter(item_ids).items())
        if count > 1
    )
    errors.extend(
        f"P0 覆盖矩阵缺少条目：{item}"
        for item in sorted(P0_IDS - actual_ids)
    )
    errors.extend(
        f"P0 覆盖矩阵存在未知条目：{item}"
        for item in sorted(actual_ids - P0_IDS)
    )
    for match in matches:
        item_id = match.group("id")
        body = match.group("body")
        values: dict[str, str] = {}
        for field in ("name", "target_category", "owner", "status", "display_status", "batch"):
            item = re.search(rf"(?m)^    {field}: (.+)$", body)
            if not item:
                errors.append(f"P0 覆盖矩阵 {item_id} 缺少字段：{field}")
            else:
                values[field] = item.group(1).strip()
                if not values[field]:
                    errors.append(f"P0 覆盖矩阵 {item_id} 字段为空：{field}")

        lists: dict[str, list[str]] = {}
        for field in ("required", "evidence", "missing"):
            parsed, error = _inline_list(body, field)
            if error:
                errors.append(f"P0 覆盖矩阵 {item_id} {error}")
            elif parsed is not None:
                lists[field] = parsed

        required = lists.get("required")
        expected_required = P0_REQUIRED.get(item_id)
        if required is not None and expected_required is not None and required != expected_required:
            errors.append(f"P0 覆盖矩阵 {item_id} required 与 V7.1 来源计划不一致")

        missing = lists.get("missing")
        evidence = lists.get("evidence")
        if required is not None and missing is not None:
            unknown_missing = sorted(set(missing) - set(required))
            if unknown_missing:
                errors.append(
                    f"P0 覆盖矩阵 {item_id} missing 不属于 required："
                    + ", ".join(unknown_missing)
                )

        status = values.get("status")
        if status and status not in P0_STATUS_DISPLAY:
            errors.append(f"P0 覆盖矩阵 {item_id} 状态码非法：{status}")
        elif status and values.get("display_status") != P0_STATUS_DISPLAY[status]:
            errors.append(
                f"P0 覆盖矩阵 {item_id} 状态未本地化："
                f"{status} 应显示“{P0_STATUS_DISPLAY[status]}”"
            )

        if status == "covered" and (
            missing is None or missing or evidence is None or not evidence
        ):
            errors.append(f"P0 覆盖矩阵 {item_id} covered 必须有证据且无缺口")
        elif status == "partial" and (
            missing is None or not missing or evidence is None or not evidence
        ):
            errors.append(f"P0 覆盖矩阵 {item_id} partial 必须同时有证据和缺口")
        elif status == "missing" and required is not None and (
            evidence is None or evidence or missing is None or missing != required
        ):
            errors.append(f"P0 覆盖矩阵 {item_id} missing 必须无证据且缺口等于 required")
        elif status == "blocked":
            has_dependencies = bool(re.search(r"(?m)^    dependencies: \[.+\]$", body))
            if missing is None or not missing:
                errors.append(f"P0 覆盖矩阵 {item_id} blocked 必须列出缺口")
            if (evidence is None or not evidence) and not has_dependencies:
                errors.append(f"P0 覆盖矩阵 {item_id} blocked 必须列出证据或依赖")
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
    parser.add_argument(
        "--refresh-ledger",
        nargs="?",
        const=".github/documentation-restructuring/migration-ledger",
        help="安全刷新台账机器盘点字段；可选指定台账路径",
    )
    parser.add_argument("--tracking-issue", help="登记新增资产时使用的 GitHub Issue（#数字）")
    parser.add_argument("--new-reason", help="登记新增资产时使用的治理原因")
    parser.add_argument("--dry-run", action="store_true", help="只报告台账变更，不写文件")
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

    if args.refresh_ledger:
        ledger_path = (root / args.refresh_ledger).resolve()
        summary, errors = refresh_ledger(
            rows,
            ledger_path,
            tracking_issue=args.tracking_issue,
            new_reason=args.new_reason,
            dry_run=args.dry_run,
        )
        print(
            "迁移台账刷新计划："
            f"更新 {summary['updated']} 项，跨分片移动 {summary['moved']} 项，"
            f"新增 {summary['added']} 项，涉及 {summary['files_changed']} 个文件。"
        )
        if errors:
            print("迁移台账刷新失败：")
            for error in errors:
                print(f"- {error}")
            return 1
        if args.dry_run:
            print("dry-run：未写入迁移台账。")
            return 0
        coverage_errors = validate_ledger_coverage(rows, ledger_path)
        if coverage_errors:
            print("迁移台账刷新后校验失败：")
            for error in coverage_errors:
                print(f"- {error}")
            return 1
        print("迁移台账刷新完成并通过覆盖校验。")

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
