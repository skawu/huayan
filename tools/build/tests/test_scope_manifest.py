"""Scope 清单机械一致性契约测试。

`cmake/scope-targets.cmake` 与 `tools/build/config/scopes/*.json` 是同一份
Scope → 产品清单的两份表达。本测试解析 CMake 清单文件的实际内容，与 JSON
Scope 定义逐项比对：

* Scope 名称集合必须完全一致（缺失 / 额外 / 拼写漂移均失败）；
* 每个 Scope 的 products 集合必须完全一致（排序无关）；
* 每个 Scope 必须在 CMake 侧存在对应的 HUAYAN_SCOPE_PRODUCTS_<scope> 定义。

不允许仅检查文件存在；不依赖第三方库。
"""

from __future__ import annotations

import re
from pathlib import Path

from huayan_build import config as config_mod

REPO_ROOT = Path(__file__).resolve().parents[3]
SCOPE_TARGETS_CMAKE = REPO_ROOT / "cmake" / "scope-targets.cmake"

_SCOPE_LIST_RE = re.compile(r"set\(HUAYAN_SCOPE_LIST\s+(?P<body>[^)]*)\)", re.DOTALL)
_SCOPE_PRODUCTS_RE = re.compile(
    r"set\(HUAYAN_SCOPE_PRODUCTS_(?P<scope>[A-Za-z0-9_-]+)\s+\"(?P<products>[^\"]*)\"\s*\)"
)


def _parse_cmake_manifest(text: str) -> tuple[list[str], dict[str, list[str]]]:
    """从 scope-targets.cmake 文本中解析 Scope 列表与产品映射。"""
    list_match = _SCOPE_LIST_RE.search(text)
    assert list_match, "scope-targets.cmake 未找到 set(HUAYAN_SCOPE_LIST ...)"
    scope_list = [tok for tok in list_match.group("body").split() if tok]

    products: dict[str, list[str]] = {}
    for m in _SCOPE_PRODUCTS_RE.finditer(text):
        scope = m.group("scope")
        assert scope not in products, f"scope-targets.cmake 重复定义 Scope 产品: {scope}"
        products[scope] = [p for p in m.group("products").split(";") if p]
    return scope_list, products


def _load_cmake_manifest() -> tuple[list[str], dict[str, list[str]]]:
    assert SCOPE_TARGETS_CMAKE.is_file(), f"缺少 CMake Scope 清单: {SCOPE_TARGETS_CMAKE}"
    return _parse_cmake_manifest(SCOPE_TARGETS_CMAKE.read_text(encoding="utf-8"))


def _load_json_scopes() -> dict[str, list[str]]:
    scopes = config_mod.load_all_scopes(config_mod.Repository(REPO_ROOT))
    return {name: list(scope.products) for name, scope in scopes.items()}


def test_scope_name_sets_identical():
    """六个 Scope 名称集合两侧完全一致。"""
    cmake_list, cmake_products = _load_cmake_manifest()
    json_products = _load_json_scopes()

    cmake_names = set(cmake_list)
    json_names = set(json_products)

    assert len(cmake_list) == len(cmake_names), (
        f"HUAYAN_SCOPE_LIST 存在重复项: {cmake_list}"
    )
    assert cmake_names == json_names, (
        "Scope 名称集合漂移: "
        f"仅在 CMake 侧: {sorted(cmake_names - json_names)}; "
        f"仅在 JSON 侧: {sorted(json_names - cmake_names)}"
    )
    # 每个列出的 Scope 都必须有产品映射定义，反之亦然。
    assert set(cmake_products) == cmake_names, (
        "HUAYAN_SCOPE_PRODUCTS_* 定义与 HUAYAN_SCOPE_LIST 不一致: "
        f"缺产品映射: {sorted(cmake_names - set(cmake_products))}; "
        f"多余产品映射: {sorted(set(cmake_products) - cmake_names)}"
    )


def test_scope_products_identical_order_independent():
    """每个 Scope 的 products 集合两侧完全一致（排序无关）。"""
    _, cmake_products = _load_cmake_manifest()
    json_products = _load_json_scopes()

    for scope in sorted(set(cmake_products) | set(json_products)):
        cmake_side = cmake_products.get(scope)
        json_side = json_products.get(scope)
        assert cmake_side is not None, f"CMake 侧缺少 Scope: {scope}"
        assert json_side is not None, f"JSON 侧缺少 Scope: {scope}"
        assert len(cmake_side) == len(set(cmake_side)), (
            f"CMake 侧 Scope {scope} products 存在重复: {cmake_side}"
        )
        assert len(json_side) == len(set(json_side)), (
            f"JSON 侧 Scope {scope} products 存在重复: {json_side}"
        )
        assert set(cmake_side) == set(json_side), (
            f"Scope {scope} products 漂移: "
            f"CMake={sorted(cmake_side)} JSON={sorted(json_side)}"
        )


def test_parser_detects_drift_variants():
    """解析器本身必须能识别缺失/额外/拼写漂移（防止门禁退化为存在性检查）。"""
    sample = (
        "set(HUAYAN_SCOPE_LIST\n    alpha\n    beta)\n"
        'set(HUAYAN_SCOPE_PRODUCTS_alpha "p1;p2")\n'
        'set(HUAYAN_SCOPE_PRODUCTS_beta "p3")\n'
    )
    scope_list, products = _parse_cmake_manifest(sample)
    assert scope_list == ["alpha", "beta"]
    assert products == {"alpha": ["p1", "p2"], "beta": ["p3"]}

    # 拼写漂移：beta -> betaa 时集合比较必须能发现。
    drifted = sample.replace("HUAYAN_SCOPE_PRODUCTS_beta", "HUAYAN_SCOPE_PRODUCTS_betaa")
    _, drift_products = _parse_cmake_manifest(drifted)
    assert set(drift_products) != set(scope_list)
