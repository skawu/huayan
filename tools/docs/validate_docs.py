#!/usr/bin/env python3
"""Huayan 文档体系 V7.1 基础门禁。"""

from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import textwrap
from pathlib import Path

from check_product_identity import check_product_identity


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
                errors.append(f"中文十四类骨架不完整：{', '.join(missing)}")

    for retired in rules.get("retired_roots", []):
        retired_path = root / retired
        if retired_path.exists():
            errors.append(f"已下线目录禁止重新出现：{retired}")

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
        if any(path == retired or path.startswith(retired + "/") for retired in rules.get("retired_roots", [])):
            errors.append(f"不得恢复已下线目录：{path}")
        if any(
            path == frozen or path.startswith(frozen + "/")
            for frozen in rules.get("retired_addition_roots", [])
        ):
            errors.append(f"不得向冻结历史根新增内容：{path}")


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


def validate_adr_registry_gate(root: Path, errors: list[str]) -> None:
    """接入 ADR 注册表校验器（fail-closed）。"""
    script = root / "tools" / "docs" / "validate_adr_registry.py"
    if not script.exists():
        errors.append(f"缺少 ADR 注册表校验器：{script.relative_to(root)}")
        return
    try:
        completed = subprocess.run(
            [sys.executable, str(script), "--check"],
            cwd=str(root),
            capture_output=True,
            text=True,
            timeout=120,
        )
    except (OSError, subprocess.SubprocessError) as exc:
        errors.append(f"ADR 注册表校验器执行失败：{exc}")
        return
    if completed.returncode != 0:
        errors.append("ADR 注册表校验未通过：")
        for line in completed.stdout.splitlines():
            if line.strip():
                errors.append(f"  [ADR] {line}")
        for line in completed.stderr.splitlines():
            if line.strip():
                errors.append(f"  [ADR] {line}")


def _find_forbidden_json_keys(value: object, forbidden: set[str], path: str = "$") -> list[str]:
    found: list[str] = []
    if isinstance(value, dict):
        for key, child in value.items():
            child_path = f"{path}.{key}"
            if key in forbidden:
                found.append(child_path)
            found.extend(_find_forbidden_json_keys(child, forbidden, child_path))
    elif isinstance(value, list):
        for index, child in enumerate(value):
            found.extend(_find_forbidden_json_keys(child, forbidden, f"{path}[{index}]"))
    return found


def _fenced_blocks(text: str) -> list[str]:
    blocks: list[str] = []
    marker: str | None = None
    current: list[str] = []
    for line in text.splitlines():
        stripped = line.lstrip()
        prefix = stripped[:3]
        if marker is None and prefix in {"```", "~~~"}:
            marker = prefix
            current = []
            continue
        if marker is not None and stripped.startswith(marker):
            blocks.append("\n".join(current))
            marker = None
            current = []
            continue
        if marker is not None:
            current.append(line)
    return blocks


SCHEMA_TYPES = {"null", "boolean", "object", "array", "number", "string", "integer"}
SCHEMA_KEYWORDS = {
    "$ref", "type", "properties", "allOf", "anyOf", "oneOf", "$defs", "definitions",
}


def _looks_like_schema_mapping(value: dict) -> bool:
    keys = set(value)
    if "$schema" in keys and keys.intersection(SCHEMA_KEYWORDS):
        return True
    return value.get("type") in SCHEMA_TYPES and isinstance(value.get("properties"), dict)


def _mapping_has_instance_signature(value: dict, signatures: list[list[str]]) -> bool:
    keys = set(value)
    return any(set(group).issubset(keys) for group in signatures)


def _json_value_contains_instance(
    value: object,
    signatures: list[list[str]],
    *,
    root: bool = True,
) -> bool:
    if isinstance(value, dict):
        if _mapping_has_instance_signature(value, signatures):
            return True
        if root and _looks_like_schema_mapping(value):
            return False
        return any(
            _json_value_contains_instance(child, signatures, root=False)
            for child in value.values()
        )
    if isinstance(value, list):
        return any(
            _json_value_contains_instance(child, signatures, root=False)
            for child in value
        )
    return False


def _yaml_root_keys(text: str) -> set[str]:
    keys: set[str] = set()
    for line in textwrap.dedent(text).splitlines():
        if not line or line.isspace() or line.lstrip().startswith("#"):
            continue
        if line[:1].isspace():
            continue
        match = re.match(r"^[\"']?([^:\"']+?)[\"']?\s*:", line)
        if match:
            keys.add(match.group(1).strip())
    return keys


def _has_serialized_key(text: str, key: str) -> bool:
    if f'"{key}"' in text or f"'{key}'" in text:
        return True
    return re.search(rf"(?m)^\s*{re.escape(key)}\s*:", text) is not None


def _contains_project_document_instance(text: str, signatures: list[list[str]]) -> bool:
    try:
        parsed = json.loads(text)
    except json.JSONDecodeError:
        parsed = None
    if parsed is not None:
        return _json_value_contains_instance(parsed, signatures)

    root_keys = _yaml_root_keys(text)
    if root_keys:
        if any(set(group).issubset(root_keys) for group in signatures):
            return True
        if "$schema" in root_keys and root_keys.intersection(SCHEMA_KEYWORDS):
            return False
        if {"type", "properties"}.issubset(root_keys):
            return False

    return any(
        all(_has_serialized_key(text, key) for key in group)
        for group in signatures
    )


def validate_project_document_redline(root: Path, rules: dict, errors: list[str]) -> None:
    policy = rules.get("project_document_redline", {})
    if not policy:
        errors.append("缺少 ProjectDocument 文档红线配置")
        return

    schema_path = root / policy.get("schema_path", "schemas/project-document.schema.json")
    if not schema_path.exists():
        errors.append(f"缺少 ProjectDocument 唯一机器事实源：{schema_path.relative_to(root)}")
    else:
        try:
            schema = json.loads(schema_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            errors.append(f"ProjectDocument Schema 无法解析：{exc}")
        else:
            forbidden = set(policy.get("forbidden_schema_keys", ["examples"]))
            for location in _find_forbidden_json_keys(schema, forbidden):
                errors.append(f"ProjectDocument Schema 禁止出现示例键：{location}")

    signatures = policy.get("instance_signatures", [])
    forbidden_names = set(policy.get("forbidden_path_names", ["fixture", "fixtures"]))
    suffixes = set(policy.get("formal_doc_suffixes", [".md", ".json", ".yaml", ".yml"]))

    formal_roots = [
        root / "docs" / locale
        for locale in rules.get("locales", {})
    ]
    formal_roots.extend(
        root / rel
        for rel in policy.get("additional_formal_doc_roots", [])
    )
    seen_roots: set[Path] = set()
    for formal_root in formal_roots:
        formal_root = formal_root.resolve()
        if formal_root in seen_roots or not formal_root.exists():
            continue
        seen_roots.add(formal_root)
        for path in sorted(formal_root.rglob("*")):
            if not path.is_file() or path.suffix.lower() not in suffixes:
                continue
            rel = path.relative_to(root)
            if any(part.lower() in forbidden_names for part in rel.parts):
                errors.append(f"正式文档目录禁止存放测试夹具：{rel}")
            text = path.read_text(encoding="utf-8")
            samples = _fenced_blocks(text) if path.suffix.lower() == ".md" else [text]
            if any(_contains_project_document_instance(sample, signatures) for sample in samples):
                errors.append(f"正式文档禁止包含 ProjectDocument 完整或局部实例：{rel}")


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
    validate_project_document_redline(root, rules, errors)
    validate_adr_registry_gate(root, errors)
    check_product_identity(root, errors)

    if errors:
        print("文档门禁失败：")
        for error in errors:
            print(f"- {error}")
        return 1
    print("文档门禁通过：目录、状态本地化、统一文档外壳、治理不变量、产品身份与 ProjectDocument 无实例红线均符合 V7.1。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
