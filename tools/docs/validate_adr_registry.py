#!/usr/bin/env python3
"""ADR 注册表校验器。

用途：
- 校验 `.github/architecture/adr-registry.json` 的结构、唯一性、状态一致性与
  ADR 索引漂移。
- 不允许未登记 ADR 进入正式 ADR 目录。
- 不允许 ADR-HY-010/011 状态回退。ADR-HY-012 已在 PR #1166（Issue #1155）随全部 required checks
  通过后收口为 active/effective，已从保留锁定中解除。

校验失败即非零退出（fail-closed）。只用于文档治理，不得接入产品构建或运行时。

用法：
    python tools/docs/validate_adr_registry.py --check
    python tools/docs/validate_adr_registry.py --write-index
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
REGISTRY_PATH = ROOT / ".github" / "architecture" / "adr-registry.json"
ADR_DIR = ROOT / "docs" / "zh-CN" / "04-系统架构" / "ADR"
INDEX_PATH = ADR_DIR / "README.md"

# 已经被 main 合并并生效，不得回退。
LOCKED_ACTIVE = {"ADR-HY-010", "ADR-HY-011"}
# ADR-HY-012 原处保留/评审中；PR #1166（Issue #1155）全部 required checks 通过后已
# 收口为 active/effective，故从保留锁定中移除。如后续新增保留编号，在此登记。
LOCKED_RESERVED = set()

ADR_FILENAME_RE = re.compile(r"^(ADR-HY-\d{3})-.*\.md$")
FRONTMATTER_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)
KEY_VALUE_RE = re.compile(r"^([a-z_][a-z0-9_]*):\s*(.*)$")

RECORD_KEY = "records"


def parse_frontmatter(text: str) -> dict:
    match = FRONTMATTER_RE.match(text)
    if not match:
        return {}
    result: dict = {}
    for line in match.group(1).splitlines():
        item = KEY_VALUE_RE.match(line)
        if item:
            result[item.group(1)] = item.group(2).strip().strip("\"'")
    return result


def error(errors: list, message: str) -> None:
    errors.append(message)


def _val(entry: dict, key: str):
    value = entry.get(key)
    if value in (None, ""):
        return None
    return value


def validate_structure(registry: dict, errors: list) -> None:
    if not isinstance(registry, dict):
        error(errors, "注册表根必须是 JSON 对象")
        return
    if RECORD_KEY not in registry or not isinstance(registry[RECORD_KEY], list):
        error(errors, f"注册表缺少 {RECORD_KEY} 数组")
        return
    if "next_unassigned_number" not in registry:
        error(errors, "注册表缺少 next_unassigned_number")
        return
    next_num = registry["next_unassigned_number"]
    if not isinstance(next_num, int):
        error(errors, "next_unassigned_number 必须是整数")
        return
    allocated = [d for d in registry[RECORD_KEY] if isinstance(d, dict) and "number" in d]
    if allocated and next_num <= max(d["number"] for d in allocated):
        error(
            errors,
            f"next_unassigned_number({next_num}) 必须大于所有已分配编号("
            f"{max(d['number'] for d in allocated)})",
        )
    numbers, doc_ids, source_paths = [], [], []
    for entry in registry[RECORD_KEY]:
        if not isinstance(entry, dict):
            error(errors, "records 中存在非对象条目")
            continue
        for field in ("number", "doc_id", "title", "allocation_state", "document_lifecycle", "source_path"):
            if field not in entry:
                error(errors, f"条目缺少字段 {field}：{entry.get('doc_id', '?')}")
        if "number" in entry:
            numbers.append(entry["number"])
        if "doc_id" in entry:
            doc_ids.append(entry["doc_id"])
        if "source_path" in entry:
            source_paths.append(entry["source_path"])

    for label, values in (("number", numbers), ("doc_id", doc_ids), ("source_path", source_paths)):
        duplicates = sorted({v for v in values if values.count(v) > 1})
        if duplicates:
            error(errors, f"{label} 存在重复值：{', '.join(str(d) for d in duplicates)}")


def validate_status(entry: dict, errors: list, root: Path) -> None:
    doc_id = entry.get("doc_id", "?")
    state = entry.get("allocation_state")
    lifecycle = entry.get("document_lifecycle")
    allowed_states = {"active", "reserved"}
    allowed_lifecycles = {
        "active": {"effective"},
        "reserved": {"in-review", "withdrawn"},
    }
    if state not in allowed_states:
        error(errors, f"{doc_id} 非法 allocation_state：{state}")
        return
    if lifecycle not in allowed_lifecycles.get(state, set()):
        error(errors, f"{doc_id} 状态组合非法：{state}/{lifecycle}")
        return

    md_path = root / entry["source_path"]
    has_file = md_path.exists()

    if state == "active":
        if not has_file:
            error(errors, f"active ADR 文件缺失：{doc_id} -> {entry['source_path']}")
        if not _val(entry, "approved_on") or not _val(entry, "effective_on"):
            error(errors, f"active/effective ADR 必须有批准与生效日期：{doc_id}")
        # 早期 ADR 在注册表机制建立前已生效，允许保留历史 reserved_on 与缺省 pull_request。
    elif state == "reserved":
        if not _val(entry, "issue"):
            error(errors, f"reserved ADR 必须有 Issue：{doc_id}")
        if not _val(entry, "pull_request"):
            error(errors, f"reserved ADR 必须有 PR：{doc_id}")
        if not _val(entry, "reserved_on"):
            error(errors, f"reserved ADR 必须有 reserved_on：{doc_id}")
        if lifecycle == "in-review":
            if _val(entry, "approved_on") or _val(entry, "effective_on"):
                error(errors, f"in-review ADR 不得携带批准或生效日期：{doc_id}")
            if has_file:
                meta = parse_frontmatter(md_path.read_text(encoding="utf-8"))
                if meta.get("lifecycle_code") == "effective":
                    error(errors, f"in-review ADR 的源文件不得标记为 effective：{doc_id}")


def validate_frontmatter_consistency(entry: dict, errors: list, root: Path) -> None:
    doc_id = entry.get("doc_id", "?")
    filename = Path(entry["source_path"]).name
    match = ADR_FILENAME_RE.match(filename)
    if not match:
        error(errors, f"文件名不符合 ADR 命名约定：{filename}")
        return
    if match.group(1) != doc_id:
        error(errors, f"文件名编号({match.group(1)})与 doc_id({doc_id})不一致")
    md_path = root / entry["source_path"]
    if not md_path.exists():
        return
    meta = parse_frontmatter(md_path.read_text(encoding="utf-8"))
    if meta.get("doc_id") and meta.get("doc_id") != doc_id:
        error(
            errors,
            f"front matter doc_id({meta.get('doc_id')})与 registry doc_id({doc_id})不一致",
        )


def validate_index(registry: dict, errors: list, root: Path) -> None:
    index_path = root / "docs" / "zh-CN" / "04-系统架构" / "ADR" / "README.md"
    adr_dir = index_path.parent
    if not index_path.exists():
        error(errors, f"缺少 ADR 索引：{index_path.relative_to(root)}")
        return
    index_text = index_path.read_text(encoding="utf-8")
    registered = {e["doc_id"] for e in registry[RECORD_KEY] if isinstance(e, dict)}
    for entry in registry[RECORD_KEY]:
        doc_id = entry.get("doc_id")
        if not doc_id:
            continue
        if doc_id not in index_text:
            error(errors, f"已登记 ADR 未出现在索引中：{doc_id}")

    for md_path in adr_dir.glob("*.md"):
        if md_path.name == "README.md":
            continue
        match = ADR_FILENAME_RE.match(md_path.name)
        if not match:
            continue
        if match.group(1) not in registered:
            error(errors, f"未登记 ADR 出现在正式目录：{md_path.name}")


def validate_locks(registry: dict, errors: list, root: Path | None = None,
                   locked_active=None, locked_reserved=None) -> None:
    # 锁定约束默认只针对真实仓库注册表；测试可显式注入锁定集合以覆盖此行为。
    explicit = locked_active is not None or locked_reserved is not None
    if root is not None and root != ROOT and not explicit:
        return
    if locked_active is None:
        locked_active = LOCKED_ACTIVE
    if locked_reserved is None:
        locked_reserved = LOCKED_RESERVED
    by_doc = {
        e["doc_id"]: e
        for e in registry[RECORD_KEY]
        if isinstance(e, dict) and "doc_id" in e
    }
    for doc_id in LOCKED_ACTIVE:
        entry = by_doc.get(doc_id)
        if not entry:
            error(errors, f"锁定的已生效 ADR 缺失：{doc_id}")
            continue
        if entry.get("allocation_state") != "active" or entry.get("document_lifecycle") != "effective":
            error(errors, f"{doc_id} 不得从 active/effective 回退")
    for doc_id in LOCKED_RESERVED:
        entry = by_doc.get(doc_id)
        if not entry:
            continue
        if entry.get("allocation_state") == "active":
            error(errors, f"{doc_id} 不得提前激活")


def validate_registry(registry: dict, errors: list, root: Path | None = None) -> None:
    root = root or ROOT
    validate_structure(registry, errors)
    if errors:
        return
    for entry in registry[RECORD_KEY]:
        validate_status(entry, errors, root)
        validate_frontmatter_consistency(entry, errors, root)
    validate_index(registry, errors, root)
    validate_locks(registry, errors, root)


def render_index(registry: dict) -> str:
    decisions = sorted(
        (e for e in registry[RECORD_KEY] if isinstance(e, dict) and "number" in e),
        key=lambda e: e["number"],
    )
    effective = [e for e in decisions if e["allocation_state"] == "active"]
    reserved = [e for e in decisions if e["allocation_state"] == "reserved"]
    max_num = max(e["number"] for e in decisions)
    next_num = registry["next_unassigned_number"]

    eff_rows = "\n".join(
        f"| [{e['doc_id']}]({Path(e['source_path']).name}) | {e['title']} | "
        f"{_val(e, 'issue') or ''} / {_val(e, 'pull_request') or ''} |"
        for e in effective
    )
    res_rows = "\n".join(
        f"| {e['doc_id']} | {e['title']} | "
        f"{_val(e, 'issue') or ''} / {_val(e, 'pull_request') or ''} |"
        for e in reserved
    )

    return (
        "---\n"
        "doc_id: HY-DOC-ADR-INDEX\n"
        "title: Huayan 架构决策记录索引\n"
        "locale: zh-CN\n"
        "document_type: index\n"
        "source_role: canonical\n"
        "normative_level: informative\n"
        "generation_mode: generated\n"
        "lifecycle_code: effective\n"
        "lifecycle: 已生效\n"
        "implementation_scope: current\n"
        "document_revision: \"1.0\"\n"
        "product_baseline: all\n"
        "owner: architecture-owner\n"
        "approver: project-owner\n"
        "approved_on: 2026-08-04\n"
        "effective_on: 2026-08-04\n"
        "last_reviewed: 2026-08-04\n"
        "review_due: 2027-02-03\n"
        "classification: internal\n"
        "retention_class: product-lifecycle\n"
        "trace_links: [\"#1167\"]\n"
        "---\n"
        "\n"
        "# Huayan 架构决策记录索引\n"
        "\n"
        "<!-- DOC-CONTROL:BEGIN -->\n"
        "| 文档编号 | 修订版本 | 文档状态 | 适用基线 |\n"
        "|---|---|---|---|\n"
        "| HY-DOC-ADR-INDEX | 1.0 | 已生效 | Huayan 全生命周期 |\n"
        "\n"
        "| 内容责任人 | 批准人 | 生效日期 | 最近复审 |\n"
        "|---|---|---|---|\n"
        "| 架构负责人 | 项目负责人 | 2026-08-04 | 2026-08-04 |\n"
        "<!-- DOC-CONTROL:END -->\n"
        "\n"
        "## 目的\n"
        "\n"
        "汇总已生效与已保留的架构决策记录（ADR），并维护编号、占用状态与责任追踪的统一入口。\n"
        "\n"
        "## 适用范围\n"
        "\n"
        "覆盖 Huayan 架构决策记录的导航、编号分配状态与生效/保留分类。\n"
        "\n"
        "## 目标读者\n"
        "\n"
        "架构、软件设计、开发、测试、交付与运维人员。\n"
        "\n"
        "## 已生效架构决策\n"
        "\n"
        "| ADR | 标题 | 关联 Issue / PR |\n"
        "|---|---|---|\n"
        f"{eff_rows}\n"
        "\n"
        "## 已保留编号\n"
        "\n"
        "| ADR | 标题 | 关联 Issue / PR |\n"
        "|---|---|---|\n"
        f"{res_rows}\n"
        "\n"
        "## 约束与限制\n"
        "\n"
        "本索引由 `tools/docs/validate_adr_registry.py --write-index` 从 "
        "`.github/architecture/adr-registry.json` 生成，不得手工编辑正文表格。\n"
        "只有已生效 ADR 才属于当前架构约束；已保留编号不得展开为已生效事实。\n"
        "\n"
        "## 相关文档与追踪\n"
        "\n"
        "- [架构决策记录管理规范](../00-文档治理/架构决策记录管理规范.md)\n"
        "- [ADR 注册表](../../../.github/architecture/adr-registry.json)\n"
        "- GitHub Issue #1167\n"
        "\n"
        "## 修订记录\n"
        "\n"
        "| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |\n"
        "|---|---|---|---|---|\n"
        "| 1.0 | 2026-08-04 | 由注册表生成初始索引 | 架构负责人 | 项目负责人 |\n"
        "\n"
        f"当前最大已分配编号：{max_num}，下一未分配编号：{next_num}。\n"
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=str(ROOT))
    parser.add_argument("--check", action="store_true", help="只读校验注册表与索引一致性")
    parser.add_argument("--write-index", action="store_true", help="校验并重建 ADR 索引 README")
    args = parser.parse_args()

    if not REGISTRY_PATH.exists():
        print(f"缺少注册表：{REGISTRY_PATH.relative_to(ROOT)}")
        return 1
    try:
        registry = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"注册表无法解析：{exc}")
        return 1

    errors: list = []
    validate_registry(registry, errors)

    if args.write_index and not errors:
        INDEX_PATH.write_text(render_index(registry), encoding="utf-8")
        print(f"已重建 ADR 索引：{INDEX_PATH.relative_to(ROOT)}")

    if errors:
        print("ADR 注册表校验失败：")
        for e in errors:
            print(f"- {e}")
        return 1
    print("ADR 注册表校验通过：结构、唯一性、状态、front matter 与索引一致。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
