# test_scope_target_truth.cmake — Scope 产品边界数据一致性（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_scope_target_truth.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# #1200 P1-6 的事实源数据校验：
#   - runtime-minimal 只声明 Runtime 产品（不得含 Designer）；
#   - designer 只声明 Designer；
#   - desktop-core / full-platform 含二者；
#   - backend-local / gateway-dev 不含二者；
#   - 所有产品都在 HUAYAN_PRODUCT_TARGETS_<p> 中声明了非空 target 映射。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scope-targets.cmake")

function(_expect_product _scope _prod _present _label)
    set(_list "${HUAYAN_SCOPE_PRODUCTS_${_scope}}")
    if(_present)
        if(NOT _prod IN_LIST _list)
            message(FATAL_ERROR "[FAIL] scope '${_scope}' 应含产品 '${_prod}'： ${_label}（实际 ${_list}）")
        endif()
    else()
        if(_prod IN_LIST _list)
            message(FATAL_ERROR "[FAIL] scope '${_scope}' 不应含产品 '${_prod}'： ${_label}（实际 ${_list}）")
        endif()
    endif()
endfunction()

# runtime-minimal 只含 Runtime，不含 Designer
_expect_product("runtime-minimal" "runtime" TRUE "runtime-minimal 应含 runtime")
_expect_product("runtime-minimal" "designer" FALSE "runtime-minimal 不得含 designer")
_expect_product("runtime-minimal" "backend" FALSE "runtime-minimal 不得含 backend")
_expect_product("runtime-minimal" "gateway" FALSE "runtime-minimal 不得含 gateway")

# designer 只含 Designer
_expect_product("designer" "designer" TRUE "designer 应含 designer")
_expect_product("designer" "runtime" FALSE "designer 不得含 runtime")

# desktop-core / full-platform 含二者
_expect_product("desktop-core" "designer" TRUE "desktop-core 含 designer")
_expect_product("desktop-core" "runtime" TRUE "desktop-core 含 runtime")
_expect_product("full-platform" "designer" TRUE "full-platform 含 designer")
_expect_product("full-platform" "runtime" TRUE "full-platform 含 runtime")

# backend-local / gateway-dev 不含 Qt 界面产品
_expect_product("backend-local" "designer" FALSE "backend-local 不得含 designer")
_expect_product("backend-local" "runtime" FALSE "backend-local 不得含 runtime")
_expect_product("gateway-dev" "designer" FALSE "gateway-dev 不得含 designer")
_expect_product("gateway-dev" "runtime" FALSE "gateway-dev 不得含 runtime")

# 所有已知产品都在 target 映射中声明了非空映射
set(_all_products designer runtime backend gateway)
foreach(_p IN LISTS _all_products)
    set(_t "${HUAYAN_PRODUCT_TARGETS_${_p}}")
    if(_t STREQUAL "")
        message(FATAL_ERROR "[FAIL] 产品 '${_p}' 未在 HUAYAN_PRODUCT_TARGETS 声明")
    endif()
endforeach()

message(NOTICE "[OK]   六 Scope 产品边界与 target 映射数据一致")
message(NOTICE "  [OK] test_scope_target_truth 通过")
