#!/usr/bin/env python3
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DOCS = ROOT / "docs"
ZH = DOCS / "zh-CN"
DATE = "2026-08-03"
NEW_DOC_ID = "HY-ARCH-MODEL-DESIGN-001"
NEW_TITLE = "Huayan 模型体系设计"
NEW_PATH = "Huayan模型体系设计.md"

OLD_DOCS = {
    ZH / "04-系统架构/Huayan模型体系总体设计.md": (
        "《Huayan 模型体系设计》0.13",
        "Huayan模型体系设计.md",
    ),
    ZH / "04-系统架构/Huayan模型体系总体设计到详细设计落地总览.md": (
        "《Huayan 模型体系设计》0.13",
        "Huayan模型体系设计.md",
    ),
    ZH / "04-系统架构/Huayan模型体系D1-D9完整性审查报告.md": (
        "《Huayan 模型体系设计完整性内部复审报告》1.0",
        "Huayan模型体系设计完整性审查报告.md",
    ),
}

# These documents intentionally discuss the supersession history and must retain old titles.
PRESERVE_HISTORY = {
    *OLD_DOCS.keys(),
    ZH / "04-系统架构/Huayan模型体系设计.md",
    ZH / "04-系统架构/Huayan模型体系设计思维导图.md",
    ZH / "04-系统架构/Huayan模型体系设计完整性审查报告.md",
    ZH / "04-系统架构/Huayan模型体系设计系统性复审报告.md",
    ZH / "04-系统架构/Huayan模型体系设计五点产品决策审核报告.md",
    ZH / "04-系统架构/Huayan模型体系设计0.13一致性复审报告.md",
    ZH / "04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md",
    ZH / "04-系统架构/README.md",
}


def replace_frontmatter_value(text: str, key: str, value: str) -> str:
    updated, count = re.subn(
        rf"(?m)^{re.escape(key)}:.*$",
        f"{key}: {value}",
        text,
        count=1,
    )
    if count != 1:
        raise RuntimeError(f"metadata key {key!r} missing or duplicated")
    return updated


def set_control_status(text: str, status: str) -> str:
    begin = text.index("<!-- DOC-CONTROL:BEGIN -->")
    end = text.index("<!-- DOC-CONTROL:END -->")
    block = text[begin:end]
    lines = block.splitlines()
    separators = [i for i, line in enumerate(lines) if line.strip() == "|---|---|---|---|"]
    if len(separators) != 2:
        raise RuntimeError("unexpected document-control table structure")
    status_row = separators[0] + 1
    cells = [cell.strip() for cell in lines[status_row].strip().strip("|").split("|")]
    if len(cells) != 4:
        raise RuntimeError("unexpected document-control status row")
    cells[2] = status
    lines[status_row] = "| " + " | ".join(cells) + " |"
    new_block = "\n".join(lines)
    return text[:begin] + new_block + "\n" + text[end:]


def add_trace_links(text: str) -> str:
    if '"#1209"' in text and '"#1210"' in text:
        return text
    inline = re.search(r"(?m)^trace_links:\s*\[(.*?)\]\s*$", text)
    if inline:
        items = inline.group(1).strip()
        additions = []
        if '"#1209"' not in items:
            additions.append('"#1209"')
        if '"#1210"' not in items:
            additions.append('"#1210"')
        merged = ", ".join(part for part in [items, *additions] if part)
        return text[: inline.start()] + f"trace_links: [{merged}]" + text[inline.end() :]

    marker = re.search(r"(?m)^trace_links:\s*$", text)
    if marker:
        insertion = "\n  - \"#1209\"\n  - \"#1210\""
        return text[: marker.end()] + insertion + text[marker.end() :]
    raise RuntimeError("trace_links metadata missing")


def supersede(path: Path, replacement_label: str, replacement_path: str) -> None:
    text = path.read_text(encoding="utf-8")
    text = replace_frontmatter_value(text, "lifecycle_code", "superseded")
    text = replace_frontmatter_value(text, "lifecycle", "已替代")
    text = replace_frontmatter_value(text, "last_reviewed", DATE)
    text = replace_frontmatter_value(text, "review_due", "null")
    text = add_trace_links(text)
    text = set_control_status(text, "已替代")

    title_match = re.search(r"(?m)^# .+$", text)
    if not title_match:
        raise RuntimeError(f"missing H1 in {path}")
    notice = (
        f"\n\n> **已替代：**本文已由 [{replacement_label}]({replacement_path}) 取代，"
        "仅保留用于历史追踪，不得作为当前产品、架构、软件设计或实现依据。"
    )
    if "> **已替代：**" not in text:
        text = text[: title_match.end()] + notice + text[title_match.end() :]

    path.write_text(text, encoding="utf-8")


def update_current_references() -> list[Path]:
    changed: list[Path] = []
    replacements = (
        ("Huayan模型体系总体设计.md", NEW_PATH),
        ("《Huayan 模型体系总体设计》", f"《{NEW_TITLE}》"),
        ("Huayan 模型体系总体设计", NEW_TITLE),
    )

    for path in ZH.rglob("*.md"):
        if path in PRESERVE_HISTORY:
            continue
        text = path.read_text(encoding="utf-8")
        original = text
        for old, new in replacements:
            text = text.replace(old, new)
        text = text.replace(
            "source_doc_id: HY-ARCH-MODEL-001",
            f"source_doc_id: {NEW_DOC_ID}",
        )
        if text != original:
            text = replace_frontmatter_value(text, "last_reviewed", DATE)
            text = add_trace_links(text)
            path.write_text(text, encoding="utf-8")
            changed.append(path)
    return changed


def update_manifest() -> None:
    path = DOCS / "manifest.yaml"
    text = path.read_text(encoding="utf-8")
    text = text.replace('manifest_revision: "1.0"', 'manifest_revision: "1.1"', 1)
    if 'documentation_expression_validation_issue: "#1209"' not in text:
        anchor = 'documentation_validation_issue: "#1151"\n'
        if anchor not in text:
            raise RuntimeError("manifest validation issue anchor missing")
        text = text.replace(
            anchor,
            anchor + 'documentation_expression_validation_issue: "#1209"\n',
            1,
        )
    old_block = """  - topic: architecture-model-system
    doc_id: HY-ARCH-MODEL-001
    source_path: docs/zh-CN/04-系统架构/Huayan模型体系总体设计.md
    lifecycle_code: effective
    canonical: true
"""
    new_block = """  - topic: architecture-model-system
    doc_id: HY-ARCH-MODEL-DESIGN-001
    source_path: docs/zh-CN/04-系统架构/Huayan模型体系设计.md
    lifecycle_code: effective
    canonical: true
    trace_links:
      - "#1203"
      - "#1208"
      - "#1209"
      - "#1210"
"""
    if old_block not in text:
        raise RuntimeError("old manifest model-system block missing")
    text = text.replace(old_block, new_block, 1)
    path.write_text(text, encoding="utf-8")


def update_architecture_readme() -> None:
    path = ZH / "04-系统架构/README.md"
    text = path.read_text(encoding="utf-8")
    adr10 = "- [ADR-HY-010：IEC 61499 控制扩展边界与 4diac FORTE 采用策略](ADR/ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md)\n"
    adr11 = "- [ADR-HY-011：业务逻辑引擎定位与架构边界](ADR/ADR-HY-011-业务逻辑引擎定位与架构边界.md)\n"
    for line in (adr10, adr11):
        if text.count(line) != 1:
            raise RuntimeError(f"architecture ADR entry missing or duplicated: {line}")
        text = text.replace(line, "", 1)
    anchor = "- [ADR-HY-009：采用《Huayan 模型体系设计》作为统一模型基线](ADR/ADR-HY-009-模型体系总体设计基线.md)\n"
    if anchor not in text:
        raise RuntimeError("effective ADR anchor missing")
    text = text.replace(anchor, anchor + adr10 + adr11, 1)
    text = text.replace("## 评审中架构决策\n\n", "", 1)
    text = add_trace_links(text)
    text = replace_frontmatter_value(text, "last_reviewed", DATE)
    path.write_text(text, encoding="utf-8")


def validate() -> None:
    current = ZH / "04-系统架构/Huayan模型体系设计.md"
    if "lifecycle_code: effective" not in current.read_text(encoding="utf-8"):
        raise RuntimeError("current model design is not effective")

    for path in OLD_DOCS:
        text = path.read_text(encoding="utf-8")
        required = [
            "lifecycle_code: superseded",
            "lifecycle: 已替代",
            "| 已替代 |",
            "> **已替代：**",
        ]
        missing = [item for item in required if item not in text]
        if missing:
            raise RuntimeError(f"{path} missing supersession evidence: {missing}")

    manifest = (DOCS / "manifest.yaml").read_text(encoding="utf-8")
    if "doc_id: HY-ARCH-MODEL-DESIGN-001" not in manifest:
        raise RuntimeError("manifest does not register the current model design")
    if "source_path: docs/zh-CN/04-系统架构/Huayan模型体系总体设计.md" in manifest:
        raise RuntimeError("manifest still registers the old overall design")

    forbidden_current = []
    for path in ZH.rglob("*.md"):
        if path in PRESERVE_HISTORY:
            continue
        text = path.read_text(encoding="utf-8")
        if "Huayan模型体系总体设计.md" in text or "《Huayan 模型体系总体设计》" in text:
            forbidden_current.append(path)
        if "source_doc_id: HY-ARCH-MODEL-001" in text:
            forbidden_current.append(path)
    if forbidden_current:
        raise RuntimeError(f"current documents still reference old model baseline: {forbidden_current}")

    arch = (ZH / "04-系统架构/README.md").read_text(encoding="utf-8")
    if "## 评审中架构决策" in arch:
        raise RuntimeError("empty in-review ADR section remains")


def main() -> None:
    for path, replacement in OLD_DOCS.items():
        supersede(path, *replacement)
    changed = update_current_references()
    update_manifest()
    update_architecture_readme()
    validate()
    print(f"updated {len(changed)} current documents and superseded {len(OLD_DOCS)} historical documents")


if __name__ == "__main__":
    main()
