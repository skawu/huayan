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

# ── MQTT 专属测试的注册前提（#931 修复后才显形的归属缺陷；裁定 D119-b=A）────────
# `test_mqtt_boundary`（#1187 Runtime/Adapter MQTT 边界）直接编译并驱动 Runtime 的 MQTT
# 适配器，其前提是 Scope 启用 MQTT；`designer` 的 feature 清单**不含 runtime-core**
# ⇒ 该测试在 designer 下以 `HUAYAN_MQTT_ADAPTER=0` 编译并**中止**（实测 exit=3 = CRT abort，
# 因 abort 丢弃 stdout 缓冲故"失败且零输出"）。
# 故本门禁锁住两件事：① designer 不得含 runtime-core（门控前提本身）；
#                     ② `tests/unit/CMakeLists.txt` 必须以 `if(HUAYAN_BUILD_MQTT)` 包裹其注册。
if("runtime-core" IN_LIST HUAYAN_SCOPE_FEATURES_designer)
    message(FATAL_ERROR
        "[FAIL] designer scope 不应含 runtime-core：否则 MQTT 专属测试的注册门控前提改变")
endif()

file(READ "${HUAYAN_ROOT}/tests/unit/CMakeLists.txt" _unit_cmake)
string(FIND "${_unit_cmake}" "add_executable(test_mqtt_boundary" _mqtt_add)
if(_mqtt_add EQUAL -1)
    message(FATAL_ERROR "[FAIL] tests/unit/CMakeLists.txt 未注册 test_mqtt_boundary")
endif()
string(SUBSTRING "${_unit_cmake}" 0 ${_mqtt_add} _mqtt_prefix)
string(LENGTH "${_mqtt_prefix}" _mqtt_plen)
if(_mqtt_plen GREATER 400)
    math(EXPR _mqtt_pstart "${_mqtt_plen} - 400")
    string(SUBSTRING "${_mqtt_prefix}" ${_mqtt_pstart} -1 _mqtt_near)
else()
    set(_mqtt_near "${_mqtt_prefix}")
endif()
string(FIND "${_mqtt_near}" "if(HUAYAN_BUILD_MQTT)" _mqtt_guard)
if(_mqtt_guard EQUAL -1)
    message(FATAL_ERROR
        "[FAIL] test_mqtt_boundary 必须在 if(HUAYAN_BUILD_MQTT) 内注册"
        "（designer scope 无 runtime-core ⇒ 该测试前提不成立，会以 exit=3 中止）")
endif()
message(NOTICE "[OK]   test_mqtt_boundary 注册受 HUAYAN_BUILD_MQTT 门控（与 Scope 事实源一致）")

message(NOTICE "[OK]   六 Scope 产品边界与 target 映射数据一致")
message(NOTICE "  [OK] test_scope_target_truth 通过")
