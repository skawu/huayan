#!/usr/bin/env python3
"""Huayan 文档体系 V7.1 基础门禁。"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path


FRONTMATTER_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)
KEY_VALUE_RE = re.compile(r"^([a-z][a-z0-9_]*):\s*(.*)$")
CONTROL_BEGIN = "<!-- DOC-CONTROL:BEGIN -->"
CONTROL_END = "<!-- DOC-CONTROL:END -->"


def load_rules(root: Path) -> dict:
    return json.loads((root / "tools/docs/rules.json").read_text(encoding="utf-8"))


def parse_frontmatter(text: str) -> dict[str, str]:
    match = FRONTMATTER_RE.match(text)
    if not match:
        return {}
    result: dict[str, str] = {}
    for line in match.group(1).splitlines():
        item = KEY_VALUE_RE.match(line)
        if item:
            result[item.group(1)] = item.group(2).strip().strip("\"'")
    return result


def prose_only(text: str) -> str:
    """移除 fenced code，避免把模板示例中的 Markdown 标题当成正文标题。"""
    lines = text.splitlines()
    result: list[str] = []
    fence: str | None = None
    for line in lines:
        stripped = line.lstrip()
        marker = stripped[:3]
        if fence is None and marker in {"```", "~~~"}:
            fence = marker
            continue
        if fence is not None:
            if stripped.startswith(fence):
                fence = None
            continue
        result.append(line)
    return "\n".join(result)


def changed_paths(
    root: Path,
    base: str | None,
    errors: list[str],
) -> list[tuple[str, str]]:
    if not base:
        return []
    proc = subprocess.run(
        [
            "git",
            "diff",
            "--name-status",
            "--find-renames",
            "--find-copies",
            f"{base}...HEAD",
        ],
        cwd=root,
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        check=False,
    )
    if proc.returncode:
        detail = proc.stderr.strip() or "未知 Git 错误"
        errors.append(f"无法读取变更基线 {base}，差异门禁关闭失败：{detail}")
        return []
    result = []
    for line in proc.stdout.splitlines():
        parts = line.split("\t")
        if len(parts) >= 2:
            # A: 新增；R/C: 最后一列是重命名或复制后的目标路径。
            result.append((parts[0], parts[-1].replace("\\", "/")))
    return result


def validate_structure(
    root: Path,
    rules: dict,
    errors: list[str],
    base: str | None,
    strict_legacy: bool,
) -> None:
    for locale, locale_rules in rules["locales"].items():
        locale_root = root / "docs" / locale
        if not locale_root.exists():
            errors.append(f"缺少语言根：docs/{locale}")
            continue
        actual = sorted(
            p.name for p in locale_root.iterdir()
            if p.is_dir() and not p.name.startswith(".")
        )
        allowed = locale_rules["directories"]
        illegal = sorted(set(actual) - set(allowed))
        if illegal:
            errors.append(f"docs/{locale} 存在非法一级目录：{', '.join(illegal)}")
        if locale == "zh-CN":
            missing = sorted(set(allowed) - set(actual))
            if missing:
                errors.append(f"中文十三类骨架不完整：{', '.join(missing)}")

    if strict_legacy:
        for path in root.rglob("*"):
            posix = path.relative_to(root).as_posix()
            if any(fragment in f"/{posix}/" for fragment in rules["forbidden_path_fragments"]):
                errors.append(f"禁止路径：{posix}")
            if any(posix == legacy or posix.startswith(legacy + "/") for legacy in rules["legacy_roots"]):
                errors.append(f"严格模式禁止遗留路径：{posix}")

    for status, path in changed_paths(root, base, errors):
        if status[:1] not in {"A", "R", "C"}:
            continue
        if any(fragment in f"/{path}/" for fragment in rules["forbidden_path_fragments"]):
            errors.append(f"不得新增禁止路径：{path}")
        if any(path == legacy or path.startswith(legacy + "/") for legacy in rules["legacy_roots"]):
            errors.append(f"不得向旧文档体系新增长期内容：{path}")


def validate_target_docs(root: Path, rules: dict, errors: list[str]) -> None:
    seen_ids: dict[tuple[str, str], Path] = {}
    for locale, locale_rules in rules["locales"].items():
        locale_root = root / "docs" / locale
        if not locale_root.exists():
            continue
        for path in sorted(locale_root.rglob("*.md")):
            rel = path.relative_to(root)
            text = path.read_text(encoding="utf-8")
            meta = parse_frontmatter(text)
            if not meta:
                errors.append(f"缺少 YAML 文档头：{rel}")
                continue
            missing = [key for key in rules["required_frontmatter"] if key not in meta]
            if missing:
                errors.append(f"{rel} 缺少元数据：{', '.join(missing)}")
            if meta.get("locale") != locale:
                errors.append(f"{rel} 的 locale 应为 {locale}")
            code = meta.get("lifecycle_code")
            expected = locale_rules["statuses"].get(code)
            if expected is None:
                errors.append(f"{rel} 使用非法 lifecycle_code：{code}")
            elif meta.get("lifecycle") != expected:
                errors.append(
                    f"{rel} 状态未本地化：{code} 应显示“{expected}”，"
                    f"实际为“{meta.get('lifecycle', '')}”"
                )
            if CONTROL_BEGIN not in text or CONTROL_END not in text:
                errors.append(f"{rel} 缺少统一可见文档控制表")
            else:
                control = text.split(CONTROL_BEGIN, 1)[1].split(CONTROL_END, 1)[0]
                for expected_value in (
                    meta.get("doc_id", ""),
                    meta.get("document_revision", ""),
                    meta.get("lifecycle", ""),
                ):
                    if expected_value and expected_value not in control:
                        errors.append(f"{rel} 的控制表与 YAML 不一致：{expected_value}")
            prose = prose_only(text)
            headings = re.findall(r"^# (.+)$", prose, flags=re.MULTILINE)
            if len(headings) != 1:
                errors.append(f"{rel} 必须且只能有一个一级标题")
            for section in locale_rules.get("required_sections", []):
                if not re.search(rf"^## {re.escape(section)}\s*$", prose, re.MULTILINE):
                    errors.append(f"{rel} 缺少统一章节：{section}")
            doc_id = meta.get("doc_id")
            if doc_id:
                key = (locale, doc_id)
                if key in seen_ids:
                    errors.append(f"同一语言 doc_id 重复：{doc_id} -> {seen_ids[key]} / {rel}")
                seen_ids[key] = rel


def validate_governance_controls(root: Path, rules: dict, errors: list[str]) -> None:
    controls = rules.get("governance_controls", {})
    codeowners_path = root / controls.get("codeowners_path", ".github/CODEOWNERS")
    if not codeowners_path.exists():
        errors.append(f"缺少治理所有者规则：{codeowners_path.relative_to(root)}")
    else:
        codeowners = codeowners_path.read_text(encoding="utf-8")
        for protected in controls.get("protected_paths", []):
            matching = [
                line for line in codeowners.splitlines()
                if line.strip() and not line.lstrip().startswith("#")
                and line.split()[0] == protected
            ]
            if not matching or not any("@" in line for line in matching):
                errors.append(f"CODEOWNERS 未指定治理责任人：{protected}")

    template_path = root / controls.get(
        "pr_template_path",
        ".github/PULL_REQUEST_TEMPLATE.md",
    )
    if not template_path.exists():
        errors.append(f"缺少 PR 模板：{template_path.relative_to(root)}")
    else:
        template = template_path.read_text(encoding="utf-8")
        for section in controls.get("required_pr_sections", []):
            if section not in template:
                errors.append(f"PR 模板缺少文档治理字段：{section}")


def validate_manifest(root: Path, errors: list[str]) -> None:
    path = root / "docs/manifest.yaml"
    if not path.exists():
        errors.append("缺少 docs/manifest.yaml")
        return
    text = path.read_text(encoding="utf-8")
    for invariant in ("DOC-INV-01", "DOC-INV-02", "DOC-INV-03", "DOC-INV-04"):
        if invariant not in text:
            errors.append(f"manifest 未登记治理不变量：{invariant}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    parser.add_argument("--changed-base")
    parser.add_argument(
        "--strict-legacy",
        action="store_true",
        help="阶段 F 使用：遗留目录和 V1.0 路径必须已经清零",
    )
    args = parser.parse_args()
    root = Path(args.root).resolve()
    rules = load_rules(root)
    errors: list[str] = []

    validate_structure(root, rules, errors, args.changed_base, args.strict_legacy)
    validate_target_docs(root, rules, errors)
    validate_governance_controls(root, rules, errors)
    validate_manifest(root, errors)

    if errors:
        print("文档门禁失败：")
        for error in errors:
            print(f"- {error}")
        return 1
    print("文档门禁通过：目录、状态本地化、统一文档外壳与治理不变量均符合 V7.1。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
