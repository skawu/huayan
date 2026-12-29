#!/usr/bin/env python3
"""Validate D1/D2 technology and source/process architecture boundaries."""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


QT_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]Q[A-Za-z0-9_./-]+[>"]', re.MULTILINE)
QT_LINK_RE = re.compile(r'\bQt6::[A-Za-z0-9_]+')
ISSUE_RE = re.compile(r'^#[1-9][0-9]*$')
CMAKE_CXX_STANDARD_RE = re.compile(
    r'set\s*\(\s*CMAKE_CXX_STANDARD\s+([^\s\)]+)',
    re.IGNORECASE,
)
CXX_STANDARD_PROPERTY_RE = re.compile(r'\bCXX_STANDARD\s+([^\s\)]+)', re.IGNORECASE)
CXX_STANDARD_FEATURE_RE = re.compile(r'\bcxx_std_([0-9]+)\b', re.IGNORECASE)
CXX_STANDARD_ORDER = {
    98: 0,
    11: 1,
    14: 2,
    17: 3,
    20: 4,
    23: 5,
    26: 6,
}
FALLBACK_DIRECTORY_NAMES = {"common", "shared", "contracts"}
GOVERNANCE_REQUIRED_LISTS = {
    "current_targets",
    "target_layers",
    "allowed_dependencies",
    "forbidden_dependencies",
    "migration_issues",
}


def load_rules(root: Path) -> dict:
    return json.loads((root / "tools/architecture/boundaries.json").read_text(encoding="utf-8"))


def is_under(path: Path, prefix: str, root: Path) -> bool:
    rel = path.relative_to(root).as_posix()
    normalized = prefix.rstrip("/")
    return rel == normalized or rel.startswith(normalized + "/")


def is_generally_excluded(path: Path, root: Path, rules: dict) -> bool:
    rel_parts = path.relative_to(root).parts
    excluded = set(rules.get("excluded_path_names", []))
    return any(part in excluded for part in rel_parts)


def is_qt_excluded(path: Path, root: Path, rules: dict) -> bool:
    if is_generally_excluded(path, root, rules):
        return True
    return any(is_under(path, prefix, root) for prefix in rules.get("qt_legacy_exceptions", []))


def source_files(folder: Path, root: Path, rules: dict):
    suffixes = set(rules.get("source_suffixes", []))
    if not folder.exists():
        return
    for path in folder.rglob("*"):
        if path.is_file() and (path.suffix.lower() in suffixes or path.name == "CMakeLists.txt"):
            if not is_qt_excluded(path, root, rules):
                yield path


def _active_cmake_lines(text: str) -> str:
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def governed_cmake_files(root: Path, rules: dict):
    seen: set[Path] = set()
    for rel in rules.get("cxx_standard_files", []):
        path = root / rel
        if path.is_file() and path not in seen:
            seen.add(path)
            yield path
    for rel in rules.get("cxx_standard_scan_roots", []):
        folder = root / rel
        if not folder.exists():
            continue
        candidates = list(folder.rglob("CMakeLists.txt")) + list(folder.rglob("*.cmake"))
        for path in sorted(candidates):
            if path in seen or is_generally_excluded(path, root, rules):
                continue
            seen.add(path)
            yield path


def _declared_cxx_standards(text: str) -> set[str]:
    active = _active_cmake_lines(text)
    values = set(CMAKE_CXX_STANDARD_RE.findall(active))
    values.update(CXX_STANDARD_PROPERTY_RE.findall(active))
    values.update(CXX_STANDARD_FEATURE_RE.findall(active))
    return values


def _standard_is_at_least(actual: str, expected: int) -> bool | None:
    if not actual.isdigit():
        return None
    value = int(actual)
    if value not in CXX_STANDARD_ORDER or expected not in CXX_STANDARD_ORDER:
        return None
    return CXX_STANDARD_ORDER[value] >= CXX_STANDARD_ORDER[expected]


def validate_cxx_standard(root: Path, rules: dict, errors: list[str]) -> None:
    expected = int(rules.get("cxx_standard", "20"))
    required = rules.get("cxx_standard_files", [])
    optional = rules.get("cxx_standard_optional_files", [])
    for rel in dict.fromkeys([*required, *optional]):
        path = root / rel
        if not path.exists():
            if rel in required:
                errors.append(f"缺少 C++ 技术基线文件：{rel}")
            continue
        match = CMAKE_CXX_STANDARD_RE.search(
            _active_cmake_lines(path.read_text(encoding="utf-8", errors="ignore"))
        )
        if not match or match.group(1) != str(expected):
            actual = match.group(1) if match else "未设置"
            errors.append(f"{rel} 的 C++ 标准应为 {expected}，实际为 {actual}")

    for path in governed_cmake_files(root, rules):
        for actual in sorted(_declared_cxx_standards(path.read_text(encoding="utf-8", errors="ignore"))):
            valid = _standard_is_at_least(actual, expected)
            if valid is False:
                errors.append(
                    f"C++ 标准降级：{path.relative_to(root)} 声明 {actual}，最低必须为 {expected}"
                )
            elif valid is None:
                errors.append(
                    f"C++ 标准无法静态确认：{path.relative_to(root)} 声明 {actual}，"
                    f"必须显式使用不低于 {expected} 的标准"
                )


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


def validate_reverse_dependencies(root: Path, rules: dict, errors: list[str]) -> None:
    for item in rules.get("reverse_dependency_rules", []):
        source_root = root / item["from"]
        if not source_root.exists():
            continue
        for path in source_root.rglob("CMakeLists.txt"):
            if is_generally_excluded(path, root, rules):
                continue
            text = _active_cmake_lines(path.read_text(encoding="utf-8", errors="ignore"))
            for forbidden in item.get("forbidden_paths", []):
                patterns = [
                    f"../{forbidden}",
                    f"${{CMAKE_SOURCE_DIR}}/{forbidden}",
                    f"${{PROJECT_SOURCE_DIR}}/{forbidden}",
                ]
                if any(pattern in text for pattern in patterns):
                    errors.append(
                        f"反向目录依赖：{path.relative_to(root)} 不得引用 {forbidden}/"
                    )


def _valid_nonempty_string(value: object) -> bool:
    return isinstance(value, str) and bool(value.strip())


def _valid_unique_nonempty_string_list(value: object) -> bool:
    return (
        isinstance(value, list)
        and bool(value)
        and all(_valid_nonempty_string(item) for item in value)
        and len(value) == len(set(value))
    )


def validate_source_directory_governance(root: Path, rules: dict, errors: list[str]) -> None:
    entries = rules.get("source_directory_governance")
    if not isinstance(entries, list) or not entries:
        errors.append("缺少 source_directory_governance 过渡目录治理表")
        return

    governed: dict[str, dict] = {}
    for index, entry in enumerate(entries):
        label = f"source_directory_governance[{index}]"
        if not isinstance(entry, dict):
            errors.append(f"{label} 必须为对象")
            continue

        path_value = entry.get("path")
        if not _valid_nonempty_string(path_value):
            errors.append(f"{label} 缺少 path")
            continue

        raw_rel = str(path_value)
        rel_path = Path(raw_rel)
        canonical_rel = rel_path.as_posix()
        if (
            raw_rel != raw_rel.strip()
            or raw_rel != canonical_rel
            or rel_path.is_absolute()
            or ".." in rel_path.parts
            or not canonical_rel.startswith("src/")
        ):
            errors.append(f"过渡目录 path 必须为规范 POSIX src/ 相对路径：{raw_rel!r}")
            continue
        rel = canonical_rel

        if rel in governed:
            errors.append(f"过渡目录重复登记：{rel}")
            continue
        governed[rel] = entry

        if not (root / rel).is_dir():
            errors.append(f"治理表登记的过渡目录不存在：{rel}")
        status = entry.get("status")
        if not _valid_nonempty_string(status) or not str(status).startswith("transition"):
            errors.append(f"{rel} 的 status 必须为 transition 类状态")
        if not _valid_nonempty_string(entry.get("owner")):
            errors.append(f"{rel} 缺少唯一 owner")
        if not _valid_nonempty_string(entry.get("exit_condition")):
            errors.append(f"{rel} 缺少退出条件")

        for field in sorted(GOVERNANCE_REQUIRED_LISTS):
            if not _valid_unique_nonempty_string_list(entry.get(field)):
                errors.append(f"{rel} 的 {field} 必须为非空且无重复的字符串列表")

        issues = entry.get("migration_issues", [])
        if isinstance(issues, list):
            for issue in issues:
                if not isinstance(issue, str) or not ISSUE_RE.fullmatch(issue):
                    errors.append(f"{rel} 的迁移 Issue 格式非法：{issue!r}")

        allowed = entry.get("allowed_dependencies")
        forbidden = entry.get("forbidden_dependencies")
        if isinstance(allowed, list) and isinstance(forbidden, list):
            overlap = sorted(set(allowed) & set(forbidden))
            if overlap:
                errors.append(
                    f"{rel} 的允许/禁止依赖存在重叠：{', '.join(overlap)}"
                )

    for exception in rules.get("qt_legacy_exceptions", []):
        if exception not in governed:
            errors.append(f"Qt legacy exception 未登记 Owner/退出条件：{exception}")

    src_root = root / "src"
    if src_root.is_dir():
        for path in src_root.rglob("*"):
            if not path.is_dir() or is_generally_excluded(path, root, rules):
                continue
            if path.name not in FALLBACK_DIRECTORY_NAMES:
                continue
            rel = path.relative_to(root).as_posix()
            if rel not in governed:
                errors.append(
                    f"新增无 Owner 的兜底目录：{rel}；common/shared/contracts 必须先登记治理事实"
                )



def _schema_property_names(node: object):
    """Inspect declared property keys, not descriptions or arbitrary user model values."""
    if isinstance(node, dict):
        properties = node.get("properties")
        if isinstance(properties, dict):
            for name in properties:
                yield name
        for value in node.values():
            yield from _schema_property_names(value)
    elif isinstance(node, list):
        for value in node:
            yield from _schema_property_names(value)


def validate_commercial_open_core(root: Path, rules: dict, errors: list[str]) -> None:
    """COM-01=A: protect Apache core contracts from marketplace/payment ownership.

    This is a narrow structural regression check. It cannot prove that a runtime
    works offline, that a component is safe, or that commercial licenses are valid.
    """
    policy = rules.get("commercial_open_core")
    if policy is None:
        if (root / "LICENSE").is_file() or (root / "AGENTS.md").is_file():
            errors.append("COM-01 开源核心规则缺失，不能静默关闭防回归检查")
        return
    if not isinstance(policy, dict):
        errors.append("COM-01 开源核心规则须为对象")
        return

    license_rel = policy.get("license_file", "LICENSE")
    if not isinstance(license_rel, str) or license_rel != "LICENSE":
        errors.append("COM-01 LICENSE 文件路径必须固定为根目录 LICENSE")
        return
    license_path = root / license_rel
    if not license_path.is_file():
        errors.append("COM-01 Apache-2.0 LICENSE 缺失")
    else:
        license_text = license_path.read_text(encoding="utf-8")
        if not license_text.startswith("Apache License\nVersion 2.0, January 2004\n"):
            errors.append("COM-01 开源核心许可证已偏离 Apache License 2.0 正文开头")

    contracts = policy.get("core_machine_contracts")
    if not isinstance(contracts, list) or not contracts or not all(
        isinstance(p, str) and p.startswith("schemas/") and ".." not in Path(p).parts
        for p in contracts
    ):
        errors.append("COM-01 必须显式列出受检核心机器契约")
        return
    required_contracts = {
        "schemas/project-document.schema.json",
        "schemas/runtime/runtime-session.schema.json",
    }
    if not required_contracts.issubset(contracts):
        errors.append("COM-01 核心 Schema 审查范围不得移除已登记的 ProjectDocument/RuntimeSession")
        return

    # Commercial entitlements and checkout/payment secrets belong outside
    # ProjectDocument / RuntimeSnapshot metadata, not to industrial model state.
    commerce_fields = re.compile(
        r"^(?:checkout|payment|purchase|"
        r"marketplace(?:checkout|payment|order|session|token|secret|apikey|privatekey)|"
        r"entitlement(?:token|secret|privatekey|balance|ledger|seatcount)|"
        r"activation(?:secret|token)|licen[cs]e(?:privatekey|token)|"
        r"runtimeseat(?:count|quota)|order(?:id|payment|receipt))",
        re.IGNORECASE,
    )
    # Draft RuntimePackage manifests/snapshots may enter the canonical codebase
    # later; inspect them automatically once present without blocking today.
    optional_runtime_contracts = (
        "schemas/runtime/runtime-package-manifest.schema.json",
        "schemas/runtime/runtime-snapshot.schema.json",
    )
    additional_contracts = [rel for rel in optional_runtime_contracts
                            if (root / rel).is_file()]
    for relative in [*contracts, *additional_contracts]:
        path = root / relative
        if not path.is_file():
            errors.append(f"COM-01 核心机器契约缺失：{relative}")
            continue
        try:
            schema = json.loads(path.read_text(encoding="utf-8"))
        except (ValueError, UnicodeError) as exc:
            errors.append(f"COM-01 核心机器契约无法解析：{relative}：{exc}")
            continue
        fields = sorted({field for field in _schema_property_names(schema)
                         if commerce_fields.match(field)})
        if fields:
            errors.append(
                f"COM-01 商业交易/激活凭据不得写入核心工程契约：{relative} "
                + ", ".join(fields)
            )

    # Only check direct CMake dependencies in the independently runnable core.
    # This does not prohibit optional market UI or a separate commercial add-on.
    runtime_cmake_roots = policy.get("runtime_cmake_roots", [])
    if not isinstance(runtime_cmake_roots, list):
        errors.append("COM-01 runtime_cmake_roots 必须为列表")
        return
    for relative in runtime_cmake_roots:
        if (not isinstance(relative, str) or ".." in Path(relative).parts
                or not relative.startswith(("apps/runtime", "src/runtime",
                                                "services/hy-service-runtime-engine"))):
            errors.append(f"COM-01 非法运行核心 CMake 扫描路径：{relative!r}")
            continue
        folder = root / relative
        if not folder.is_dir():
            continue
        for cmake in folder.rglob("CMakeLists.txt"):
            if is_generally_excluded(cmake, root, rules):
                continue
            source = _active_cmake_lines(cmake.read_text(encoding="utf-8"))
            # Runtime services also use huayan_hy_service_executable(... LINK ...),
            # not only target_link_libraries(...).
            invocations = re.findall(
                r"\b(target_link_libraries|huayan_hy_service_executable)\s*\(([^)]*)\)",
                source, re.I | re.S,
            )
            for command, args in invocations:
                if command.lower() == "huayan_hy_service_executable":
                    # Only LINK is a dependency. A marketplace-like source
                    # filename or test description must not trip a link check.
                    link_arg = re.search(
                        r"\bLINK\b\s*(.*?)(?=\b(?:SOURCES|CONFIG|INCLUDES|DEFINITIONS|"
                        r"RESOURCES|DEPENDS|INSTALL|OUTPUT_NAME)\b|$)",
                        args, re.I | re.S,
                    )
                    if link_arg is None:
                        continue
                    link = link_arg.group(1)
                else:
                    link = args
                if re.search(
                    r"\b(?:Huayan)?(?:Marketplace|Checkout|Payment)(?:Client|Service|Sdk)?\b"
                    r"|\b(?:hy|huayan)[-_](?:service[-_])?(?:marketplace|checkout|payment)(?:[-_a-z0-9]*)\b",
                    link, re.I,
                ):
                    errors.append(
                        f"COM-01 Runtime 核心存在直接商业服务链接：{cmake.relative_to(root)}"
                    )


def validate(root: Path, rules: dict) -> list[str]:
    errors: list[str] = []
    validate_cxx_standard(root, rules, errors)
    validate_qt_boundaries(root, rules, errors)
    validate_reverse_dependencies(root, rules, errors)
    validate_source_directory_governance(root, rules, errors)
    validate_commercial_open_core(root, rules, errors)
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
    print(
        "架构边界门禁通过：C++20、后台无 Qt、源码/进程依赖方向、过渡目录与 COM-01 开源核心结构边界。"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
