# Product version authority regression for #2727.
#
# #2745 P1-8 版本口径（裁定 D90-a=A：产品版本权威值与 CHANGELOG 版本线对齐）：
# 本门禁原先**硬断言**当前产品版本为占位值 `0.0.0.0`（即"开发中占位"口径）。
# D90-a=A 选择让 `HUAYAN_PRODUCT_VERSION` 跟随 CHANGELOG 当前版本线 ⇒ 断言改为三重校验：
#   V1 当前值必须是 **4 段数字**（格式合法，杜绝空串/非数字/段数不符）；
#   V2 若存在 `CHANGELOG.md` ⇒ 其**顶部版本标题**必须与当前值**一致**（文档/构建一致性，
#      即"版本唯一权威"与对外变更日志不得漂移）；
#   V3 权威链回归（fixture：`project(... VERSION 0.1.2.3)` ⇒ 经 `huayan_product_version()` 读出），
#      与原测试等价，保证"值来自 CMake 而非硬编码"这条机制不被破坏。
# 收益：发布新版本时**无需再编辑本门禁**（只改 `CMakeLists.txt` + `CHANGELOG.md`，二者由 V2 强制同步）。
cmake_minimum_required(VERSION 3.22)

include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")

huayan_product_version(_current)
if(NOT _current MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "current product version must be 4-component numeric: '${_current}'")
endif()

if(EXISTS "${HUAYAN_ROOT}/CHANGELOG.md")
    file(READ "${HUAYAN_ROOT}/CHANGELOG.md" _changelog)
    string(REGEX MATCH "## v([0-9]+\\.[0-9]+\\.[0-9]+\\.[0-9]+)" _heading "${_changelog}")
    if(NOT _heading)
        message(FATAL_ERROR "CHANGELOG.md: no '## vX.Y.Z.W' version heading found")
    endif()
    set(_changelog_version "${CMAKE_MATCH_1}")
    if(NOT _current STREQUAL _changelog_version)
        message(FATAL_ERROR
            "product version mismatch: CMakeLists.txt='${_current}' vs CHANGELOG.md='${_changelog_version}'")
    endif()
endif()

set(_fixture "${CMAKE_CURRENT_BINARY_DIR}/product-version-fixture")
file(MAKE_DIRECTORY "${_fixture}")
file(WRITE "${_fixture}/CMakeLists.txt"
     "project(HuayanSCADA VERSION 0.1.2.3 LANGUAGES CXX)\n")
set(HUAYAN_ROOT "${_fixture}")
huayan_product_version(_configured)
if(NOT _configured STREQUAL "0.1.2.3")
    message(FATAL_ERROR "configured product version mismatch: '${_configured}'")
endif()

message(STATUS "product-version authority regression passed: current=${_current}; configured=${_configured}")
