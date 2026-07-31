"""Scope 清单一致性校验。

`cmake/scope-targets.cmake`（CMake 侧）与 `tools/build/config/scopes/*.json`
（编排器侧）是同一份 Scope → 产品清单的两份表达。本模块提供机械一致性
比较：解析 CMake 清单实际内容，与 JSON Scope 定义逐项比对，供
``verify`` 命令与 `tools/build/tests/test_scope_manifest.py` 共用，
防止两份清单静默漂移。

仅使用标准库，不引入第三方依赖。
"""

from __future__ import annotations

import re
from pathlib import Path

_SCOPE_LIST_RE = re.compile(r"set\(HUAYAN_SCOPE_LIST\s+(?P<body>[^)]*)\)", re.DOTALL)
_SCOPE_PRODUCTS_RE = re.compile(
    r"set\(HUAYAN_SCOPE_PRODUCTS_(?P<scope>[A-Za-z0-9_-]+)\s+\"(?P<products>[^\"]*)\"\s*\)"
)


class ScopeManifestError(ValueError):
    """CMake Scope 清单本身不可解析或结构非法。"""


def parse_cmake_manifest(text: str) -> tuple[list[str], dict[str, list[str]]]:
    """从 scope-targets.cmake 文本解析 (Scope 列表, Scope → products 映射)。"""
    list_match = _SCOPE_LIST_RE.search(text)
    if not list_match:
        raise ScopeManifestError("未找到 set(HUAYAN_SCOPE_LIST ...) 定义")
    scope_list = [tok for tok in list_match.group("body").split() if tok]

    products: dict[str, list[str]] = {}
    for m in _SCOPE_PRODUCTS_RE.finditer(text):
        scope = m.group("scope")
        if scope in products:
            raise ScopeManifestError(f"重复定义 Scope 产品映射: {scope}")
        products[scope] = [p for p in m.group("products").split(";") if p]
    return scope_list, products


def load_cmake_manifest(path: Path) -> tuple[list[str], dict[str, list[str]]]:
    if not path.is_file():
        raise ScopeManifestError(f"缺少 CMake Scope 清单: {path}")
    return parse_cmake_manifest(path.read_text(encoding="utf-8"))


def compare_manifests(
    cmake_list: list[str],
    cmake_products: dict[str, list[str]],
    json_products: dict[str, list[str]],
) -> list[str]:
    """比较两侧清单，返回问题列表（为空即一致）。

    检查项：
    * HUAYAN_SCOPE_LIST 无重复；
    * Scope 名称集合两侧完全一致（缺失/额外/拼写漂移都会体现为差集）；
    * HUAYAN_SCOPE_PRODUCTS_* 定义与 HUAYAN_SCOPE_LIST 一致；
    * 每个 Scope 的 products 集合一致（排序无关，重复项视为问题）。
    """
    problems: list[str] = []
    cmake_names = set(cmake_list)
    json_names = set(json_products)

    if len(cmake_list) != len(cmake_names):
        problems.append(f"HUAYAN_SCOPE_LIST 存在重复项: {cmake_list}")
    only_cmake = sorted(cmake_names - json_names)
    only_json = sorted(json_names - cmake_names)
    if only_cmake:
        problems.append(f"仅 CMake 侧存在的 Scope: {only_cmake}")
    if only_json:
        problems.append(f"仅 JSON 侧存在的 Scope: {only_json}")

    missing_map = sorted(cmake_names - set(cmake_products))
    extra_map = sorted(set(cmake_products) - cmake_names)
    if missing_map:
        problems.append(f"HUAYAN_SCOPE_LIST 中缺少产品映射的 Scope: {missing_map}")
    if extra_map:
        problems.append(f"HUAYAN_SCOPE_PRODUCTS_* 中多余的 Scope: {extra_map}")

    for scope in sorted(cmake_names & json_names):
        cmake_side = cmake_products.get(scope)
        if cmake_side is None:
            continue  # 已在 missing_map 中报告
        json_side = json_products[scope]
        if len(cmake_side) != len(set(cmake_side)):
            problems.append(f"CMake 侧 Scope {scope} products 存在重复: {cmake_side}")
        if len(json_side) != len(set(json_side)):
            problems.append(f"JSON 侧 Scope {scope} products 存在重复: {json_side}")
        if set(cmake_side) != set(json_side):
            problems.append(
                f"Scope {scope} products 漂移: CMake={sorted(cmake_side)} JSON={sorted(json_side)}"
            )
    return problems


def check_scope_manifest_consistency(
    manifest_path: Path, json_products: dict[str, list[str]]
) -> list[str]:
    """一站式校验入口：解析 CMake 清单并与 JSON Scope 产品映射比较。"""
    try:
        cmake_list, cmake_products = load_cmake_manifest(manifest_path)
    except ScopeManifestError as exc:
        return [str(exc)]
    return compare_manifests(cmake_list, cmake_products, json_products)
