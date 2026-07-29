#!/usr/bin/env python3
"""Validate D1/D2 technology and source/process architecture boundaries."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


QT_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]Q[A-Za-z0-9_./-]+[>"]', re.MULTILINE)
QT_LINK_RE = re.compile(r'\bQt6::[A-Za-z0-9_]+')
CXX_STANDARD_RE = re.compile(r'set\s*\(\s*CMAKE_CXX_STANDARD\s+([0-9]+)\s*\)', re.IGNORECASE)


def load_rules(root: Path) -> dict:
    return json.loads((root / "tools/architecture/boundaries.json").read_text(encoding="utf-8"))


def is_under(path: Path, prefix: str, root: Path) -> bool:
    rel = path.relative_to(root).as_posix()
    normalized = prefix.rstrip("/")
    return rel == normalized or rel.startswith(normalized + "/")


def is_excluded(path: Path, root: Path, rules: dict) -> bool:
    rel_parts = path.relative_to(root).parts
    if any(part in set(rules.get("excluded_path_names", [])) for part in rel_parts):
        return True
    return any(is_under(path, prefix, root) for prefix in rules.get("qt_legacy_exceptions", []))


def source_files(folder: Path, root: Path, rules: dict):
    suffixes = set(rules.get("source_suffixes", []))
    if not folder.exists():
        return
    for path in folder.rglob("*"):
        if path.is_file() and (path.suffix.lower() in suffixes or path.name == "CMakeLists.txt"):
            if not is_excluded(path, root, rules):
                yield path


def validate_cxx_standard(root: Path, rules: dict, errors: list[str]) -> None:
    expected = str(rules.get("cxx_standard", "20"))
    for rel in rules.get("cxx_standard_files", []):
        path = root / rel
        if not path.exists():
            errors.append(f"缺少 C++ 技术基线文件：{rel}")
            continue
        match = CXX_STANDARD_RE.search(path.read_text(encoding="utf-8", errors="ignore"))
        if not match or match.group(1) != expected:
            actual = match.group(1) if match else "未设置"
            errors.append(f"{rel} 的 C++ 标准应为 {expected}，实际为 {actual}")


def validate_qt_boundaries(root: Path, rules: dict, errors: list[str]) -> None:
    seen: set[Path] = set()
    for rel in rules.get("qt_forbidden_roots", []):
        for path in source_files(root / rel, root, rules) or []:
            if path in seen:
                continue
            seen.add(path)
            text = path.read_text(encoding="utf-8", errors="ignore")
            if QT_INCLUDE_RE.search(text):
                errors.append(f"后台或内层出现 Qt 头文件：{path.relative_to(root)}")
            if (path.name == "CMakeLists.txt" or path.suffix.lower() == ".cmake") and QT_LINK_RE.search(text):
                errors.append(f"后台或内层出现 Qt6 链接：{path.relative_to(root)}")


def _active_cmake_lines(text: str) -> str:
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def validate_reverse_dependencies(root: Path, rules: dict, errors: list[str]) -> None:
    for item in rules.get("reverse_dependency_rules", []):
        source_root = root / item["from"]
        if not source_root.exists():
            continue
        for path in source_root.rglob("CMakeLists.txt"):
            if is_excluded(path, root, rules):
                continue
            text = _active_cmake_lines(path.read_text(encoding="utf-8", errors="ignore"))
            for forbidden in item.get("forbidden_paths", []):
                patterns = [
                    f"/{forbidden}/", f"../{forbidden}",
                    f"${{CMAKE_SOURCE_DIR}}/{forbidden}", f"${{PROJECT_SOURCE_DIR}}/{forbidden}",
                ]
                if any(pattern in text for pattern in patterns):
                    errors.append(
                        f"反向目录依赖：{path.relative_to(root)} 不得引用 {forbidden}/"
                    )


def validate(root: Path, rules: dict) -> list[str]:
    errors: list[str] = []
    validate_cxx_standard(root, rules, errors)
    validate_qt_boundaries(root, rules, errors)
    validate_reverse_dependencies(root, rules, errors)
    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    errors = validate(root, load_rules(root))
    if errors:
        print("架构边界门禁失败：")
        for error in errors:
            print(f"- {error}")
        return 1
    print("架构边界门禁通过：C++20、后台无 Qt 与源码/进程依赖方向符合 D1/D2。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
