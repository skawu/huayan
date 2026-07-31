"""Scope 清单机械一致性契约测试。

`cmake/scope-targets.cmake` 与 `tools/build/config/scopes/*.json` 是同一份
Scope → 产品清单的两份表达。本测试通过 `huayan_build.scope_manifest` 解析
CMake 清单文件的实际内容，与 JSON Scope 定义逐项比对：

* Scope 名称集合必须完全一致（缺失 / 额外 / 拼写漂移均失败）；
* 每个 Scope 的 products 集合必须完全一致（排序无关）；
* 每个 Scope 必须在 CMake 侧存在对应的 HUAYAN_SCOPE_PRODUCTS_<scope> 定义。

不允许仅检查文件存在；不依赖第三方库。
"""

from __future__ import annotations

from pathlib import Path

from huayan_build import config as config_mod
from huayan_build import scope_manifest

REPO_ROOT = Path(__file__).resolve().parents[3]
SCOPE_TARGETS_CMAKE = REPO_ROOT / "cmake" / "scope-targets.cmake"


def _load_json_scopes() -> dict[str, list[str]]:
    scopes = config_mod.load_all_scopes(config_mod.Repository(REPO_ROOT))
    return {name: list(scope.products) for name, scope in scopes.items()}


def test_manifest_file_parses():
    cmake_list, cmake_products = scope_manifest.load_cmake_manifest(SCOPE_TARGETS_CMAKE)
    assert cmake_list, "HUAYAN_SCOPE_LIST 不能为空"
    assert cmake_products, "HUAYAN_SCOPE_PRODUCTS_* 不能为空"


def test_scope_manifest_fully_consistent():
    """六个 Scope 名称与各自 products 集合两侧完全一致（排序无关）。"""
    problems = scope_manifest.check_scope_manifest_consistency(
        SCOPE_TARGETS_CMAKE, _load_json_scopes()
    )
    assert not problems, "Scope 清单漂移: " + "; ".join(problems)


def test_scope_name_sets_identical():
    cmake_list, cmake_products = scope_manifest.load_cmake_manifest(SCOPE_TARGETS_CMAKE)
    json_products = _load_json_scopes()
    assert set(cmake_list) == set(json_products)
    assert set(cmake_products) == set(cmake_list)
    assert len(cmake_list) == len(set(cmake_list))


def test_scope_products_identical_order_independent():
    _, cmake_products = scope_manifest.load_cmake_manifest(SCOPE_TARGETS_CMAKE)
    json_products = _load_json_scopes()
    for scope in sorted(set(cmake_products) | set(json_products)):
        assert scope in cmake_products, f"CMake 侧缺少 Scope: {scope}"
        assert scope in json_products, f"JSON 侧缺少 Scope: {scope}"
        assert set(cmake_products[scope]) == set(json_products[scope]), (
            f"Scope {scope} products 漂移: "
            f"CMake={sorted(cmake_products[scope])} JSON={sorted(json_products[scope])}"
        )


# ----------------------------------------------------------------------
# 比较器本身的负例测试：防止门禁退化为存在性检查。
# ----------------------------------------------------------------------

_SAMPLE = (
    "set(HUAYAN_SCOPE_LIST\n    alpha\n    beta)\n"
    'set(HUAYAN_SCOPE_PRODUCTS_alpha "p1;p2")\n'
    'set(HUAYAN_SCOPE_PRODUCTS_beta "p3")\n'
)
_SAMPLE_JSON = {"alpha": ["p2", "p1"], "beta": ["p3"]}


def _compare(sample_text: str, json_products: dict[str, list[str]]) -> list[str]:
    cmake_list, cmake_products = scope_manifest.parse_cmake_manifest(sample_text)
    return scope_manifest.compare_manifests(cmake_list, cmake_products, json_products)


def test_comparator_accepts_order_independent_products():
    assert _compare(_SAMPLE, _SAMPLE_JSON) == []


def test_comparator_detects_missing_scope():
    json_products = dict(_SAMPLE_JSON)
    del json_products["beta"]
    assert any("仅 CMake 侧" in p for p in _compare(_SAMPLE, json_products))


def test_comparator_detects_extra_scope():
    json_products = dict(_SAMPLE_JSON)
    json_products["gamma"] = ["p9"]
    assert any("仅 JSON 侧" in p for p in _compare(_SAMPLE, json_products))


def test_comparator_detects_product_drift():
    json_products = dict(_SAMPLE_JSON)
    json_products["alpha"] = ["p1", "p2", "p4"]  # 产品额外
    assert any("products 漂移" in p for p in _compare(_SAMPLE, json_products))
    json_products["alpha"] = ["p1"]  # 产品缺失
    assert any("products 漂移" in p for p in _compare(_SAMPLE, json_products))


def test_comparator_detects_spelling_drift():
    drifted = _SAMPLE.replace("HUAYAN_SCOPE_PRODUCTS_beta", "HUAYAN_SCOPE_PRODUCTS_betaa")
    problems = _compare(drifted, _SAMPLE_JSON)
    assert any("缺少产品映射" in p for p in problems)
    assert any("多余的 Scope" in p for p in problems)


def test_comparator_detects_missing_products_mapping():
    sample = "set(HUAYAN_SCOPE_LIST\n    alpha\n    beta)\n" 'set(HUAYAN_SCOPE_PRODUCTS_alpha "p1")\n'
    problems = _compare(sample, {"alpha": ["p1"], "beta": ["p3"]})
    assert any("缺少产品映射" in p for p in problems)


def test_missing_manifest_file_reports_problem(tmp_path):
    problems = scope_manifest.check_scope_manifest_consistency(
        tmp_path / "does-not-exist.cmake", _SAMPLE_JSON
    )
    assert problems and "缺少 CMake Scope 清单" in problems[0]
