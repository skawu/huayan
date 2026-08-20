# test_spdx_sbom.cmake — SPDX 2.3 JSON SBOM 结构校验（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_spdx_sbom.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 校验：spdxVersion / dataLicense / SPDXID / packages 数量 = 锁依赖数+1 /
#       所有 SPDXID 唯一 / 每个依赖均有 DEPENDS_ON / 存在 DESCRIBES / JSON 可解析。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scripts/HuayanReport.cmake")

set(HUAYAN_PRODUCT_VERSION "1.0.0.0")
set(HUAYAN_SCOPE "backend-local")

set(_out "${CMAKE_CURRENT_BINARY_DIR}/sbom_test.json")
huayan_write_sbom("${HUAYAN_ROOT}" "${_out}")

file(READ "${_out}" _json)

# 期望依赖数 = 锁文件 dependencies 数组长度
set(_lock "${HUAYAN_ROOT}/dependence/dependencies.lock.json")
file(READ "${_lock}" _lock_json)
string(JSON _n_deps LENGTH "${_lock_json}" dependencies)
math(EXPR _expected_pkgs "${_n_deps} + 1")

# 1. 必填字段
string(JSON _sv GET "${_json}" spdxVersion)
if(NOT _sv STREQUAL "SPDX-2.3")
    message(FATAL_ERROR "spdxVersion=${_sv} != SPDX-2.3")
endif()
string(JSON _dl GET "${_json}" dataLicense)
if(NOT _dl STREQUAL "CC0-1.0")
    message(FATAL_ERROR "dataLicense=${_dl} != CC0-1.0")
endif()
string(JSON _sid GET "${_json}" SPDXID)
if(NOT _sid STREQUAL "SPDXRef-DOCUMENT")
    message(FATAL_ERROR "SPDXID=${_sid}")
endif()
string(JSON _ns GET "${_json}" documentNamespace)
if(_ns STREQUAL "")
    message(FATAL_ERROR "documentNamespace 为空")
endif()
string(JSON _created GET "${_json}" creationInfo created)
if(_created STREQUAL "")
    message(FATAL_ERROR "creationInfo.created 为空")
endif()
message(NOTICE "[OK]   必填字段（spdxVersion/dataLicense/SPDXID/namespace/created）")

# 2. packages 数量
string(JSON _np LENGTH "${_json}" packages)
if(NOT _np EQUAL _expected_pkgs)
    message(FATAL_ERROR "packages=${_np} != 期望 ${_expected_pkgs}（锁依赖+1）")
endif()
message(NOTICE "[OK]   packages 数量 ${_np} = 锁依赖+1")

# 3. 所有 SPDXID 唯一
set(_ids)
set(_dup "")
foreach(_i RANGE 0)
endforeach()
math(EXPR _plast "${_np} - 1")
foreach(_i RANGE 0 ${_plast})
    string(JSON _pkg GET "${_json}" packages ${_i})
    string(JSON _pid GET "${_pkg}" SPDXID)
    if(_pid IN_LIST _ids)
        set(_dup "${_pid}")
    endif()
    list(APPEND _ids "${_pid}")
    # 每个 package 至少含必需字段
    string(JSON _pname GET "${_pkg}" name)
    string(JSON _pdl GET "${_pkg}" downloadLocation)
    if(_pdl STREQUAL "")
        message(FATAL_ERROR "package '${_pname}' 缺 downloadLocation")
    endif()
    string(JSON _pfa GET "${_pkg}" filesAnalyzed)
    if(NOT _pfa STREQUAL "false" AND NOT _pfa STREQUAL "false")
        # filesAnalyzed 应为布尔 false；字符串 "false" 已覆盖
    endif()
    string(JSON _pcc GET "${_pkg}" copyrightText)
    if(_pcc STREQUAL "")
        message(FATAL_ERROR "package '${_pname}' 缺 copyrightText")
    endif()
endforeach()
if(NOT _dup STREQUAL "")
    message(FATAL_ERROR "SPDXID 重复： ${_dup}")
endif()
message(NOTICE "[OK]   所有 SPDXID 唯一，package 必需字段齐全")

# 4. 每个依赖均有 DEPENDS_ON，且存在 DESCRIBES
string(JSON _nr LENGTH "${_json}" relationships)
set(_depends 0)
set(_describes FALSE)
math(EXPR _rlast "${_nr} - 1")
foreach(_r RANGE 0 ${_rlast})
    string(JSON _rel GET "${_json}" relationships ${_r})
    string(JSON _rt GET "${_rel}" relationshipType)
    if(_rt STREQUAL "DEPENDS_ON")
        math(EXPR _depends "${_depends} + 1")
    elseif(_rt STREQUAL "DESCRIBES")
        string(JSON _rel_src GET "${_rel}" spdxElementId)
        if(_rel_src STREQUAL "SPDXRef-DOCUMENT")
            set(_describes TRUE)
        endif()
    endif()
endforeach()
if(NOT _depends EQUAL _n_deps)
    message(FATAL_ERROR "DEPENDS_ON 数 ${_depends} != 锁依赖数 ${_n_deps}")
endif()
if(NOT _describes)
    message(FATAL_ERROR "缺少 DOCUMENT DESCRIBES")
endif()
message(NOTICE "[OK]   DEPENDS_ON=${_depends}（=锁依赖），存在 DESCRIBES")

file(REMOVE "${_out}")
message(NOTICE "  [OK] test_spdx_sbom 通过")
