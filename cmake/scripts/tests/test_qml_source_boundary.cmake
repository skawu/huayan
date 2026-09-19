# test_qml_source_boundary.cmake — Qt/QML 源码目录边界门禁（#2748 / ADR-HY-006）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_qml_source_boundary.cmake
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 事实依据（ADR-HY-006）：
#   - `src/` 只承载可复用的标准 C++ 平台能力，禁止进程入口与产品 UI；
#   - Qt/QML 只允许出现在已批准的应用面（`apps/**`）或显式命名的 Qt adapter 面；
#   - `src/SceneGraph` 明文"不得继续作为现存目录或目标层登记"。
#
# 本用例把该边界变为**机械可检出**：`src/**` 下出现任何 `.qml` 即失败。
# 如需合法新增，必须先经 ADR 与 Atomic Task，然后在此登记到 _HUAYAN_ALLOWED_SRC_QML
# （并附 ADR / Owner Gate 指针），不得直接放行。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_SRC_ROOT "${HUAYAN_ROOT}/src")
if(NOT IS_DIRECTORY "${_HUAYAN_SRC_ROOT}")
    message(FATAL_ERROR "[FAIL] 未找到 src 根：${_HUAYAN_SRC_ROOT}")
endif()

# 经 ADR / Owner Gate 授权的例外（当前为空）。
set(_HUAYAN_ALLOWED_SRC_QML "")

file(GLOB_RECURSE _qml_files RELATIVE "${HUAYAN_ROOT}" "${_HUAYAN_SRC_ROOT}/*.qml")

set(_violations "")
foreach(_f IN LISTS _qml_files)
    string(REPLACE "\\" "/" _f "${_f}")
    if(NOT _f IN_LIST _HUAYAN_ALLOWED_SRC_QML)
        list(APPEND _violations "${_f}")
    endif()
endforeach()

if(_violations)
    list(LENGTH _violations _n)
    foreach(_f IN LISTS _violations)
        message(SEND_ERROR
            "[FAIL] Qt/QML boundary: '${_f}' 位于 Qt-forbidden src 根（ADR-HY-006）。"
            " QML 只能落在 apps/** 或已授权的 Qt adapter 面；如需例外必须另行通过 ADR 与 Atomic Task。")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_n} 个越界 .qml（Qt/QML 源码目录边界）")
endif()

message(NOTICE "[OK]   src 根下无越界 .qml（ADR-HY-006 Qt/QML 边界）")
message(NOTICE "  [OK] test_qml_source_boundary 通过")
