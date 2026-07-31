# scope-targets.cmake — Scope → 产品清单（CMake 侧唯一事实源）。
#
# 与 tools/build/config/scopes/*.json 的 `products` 字段逐项对应。构建编排器的
# verify 阶段（tools/build/huayan_build/orchestrator.py::run_verify）会校验本
# 清单存在，CMake 侧的 huayan_scope_products() 直接从这里读取，避免在
# cmake/HuayanTargets.cmake 内再手写一份容易漂移的映射。
#
# 新增或调整 Scope 时，必须同时更新：
#   1. tools/build/config/scopes/<scope>.json 的 products
#   2. 本文件的 HUAYAN_SCOPE_PRODUCTS_<scope>

include_guard(GLOBAL)

set(HUAYAN_SCOPE_TARGETS_MANIFEST_VERSION 1)

set(HUAYAN_SCOPE_LIST
    runtime-minimal
    designer
    desktop-core
    backend-local
    gateway-dev
    full-platform)

set(HUAYAN_SCOPE_PRODUCTS_runtime-minimal "runtime")
set(HUAYAN_SCOPE_PRODUCTS_designer "designer")
set(HUAYAN_SCOPE_PRODUCTS_desktop-core "designer;runtime")
set(HUAYAN_SCOPE_PRODUCTS_backend-local "backend")
set(HUAYAN_SCOPE_PRODUCTS_gateway-dev "gateway")
set(HUAYAN_SCOPE_PRODUCTS_full-platform "designer;runtime;backend;gateway")
