#!/usr/bin/env python3
"""生成 Huayan 文档清单与迁移台账。

脚本只使用 Python 标准库，保证本地、离线环境和 CI 使用同一入口。
"""

from __future__ import annotations

import argparse
import csv
import hashlib
from pathlib import Path


TEXT_SUFFIXES = {".md", ".mdx", ".rst", ".txt", ".adoc"}
ASSET_SUFFIXES = {".png", ".jpg", ".jpeg", ".svg", ".gif", ".webp", ".drawio", ".puml", ".mmd"}
ENTRY_DOCUMENTS = {"AGENTS.md", "CHANGELOG.md", "SECURITY.md"}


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
    if path.name.lower().startswith("readme") or path.name in {"AGENTS.md", "CHANGELOG.md", "SECURITY.md"}:
        return "entry-review", "仓库或组件入口：核对与中央文档的链接边界"
    return "component-review", "代码旁文档：确认只描述组件局部事实"


def iter_documents(root: Path):
    """枚举全部中央文档资产，以及仓库和组件级文档入口。

    docs/ 下的机器契约、办公文档、录屏等都属于迁移对象，不能依赖
    后缀白名单；仓库其他区域只纳入明确的文本、图像和入口文档。
    """
    excluded_parts = {".git", "build", "node_modules", ".cache", "__pycache__"}
    docs_root = root / "docs"
    for path in sorted(root.rglob("*")):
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


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    parser.add_argument("--output", default="build/docs/migration-ledger.csv")
    args = parser.parse_args()

    root = Path(args.root).resolve()
    output = (root / args.output).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)

    rows = []
    for path in iter_documents(root):
        rel = path.relative_to(root)
        decision, reason = decision_for(rel)
        rows.append(
            {
                "source_path": rel.as_posix(),
                "file_type": path.suffix.lower().lstrip(".") or "none",
                "size_bytes": path.stat().st_size,
                "sha256": digest(path),
                "decision": decision,
                "target_path": "",
                "canonical_topic": "",
                "owner": "",
                "issue": "#932",
                "reason": reason,
            }
        )

    with output.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]) if rows else [
            "source_path", "file_type", "size_bytes", "sha256", "decision",
            "target_path", "canonical_topic", "owner", "issue", "reason"
        ])
        writer.writeheader()
        writer.writerows(rows)

    print(f"文档清单：{len(rows)} 项 -> {output.relative_to(root)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
