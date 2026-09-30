# test_qml_style_scatter_equivalence.cmake — 散值门禁**双实现一致性守卫**
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_qml_style_scatter_equivalence.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 背景（裁定 D120-a=A）：散值门禁有两份实现——构建体系原生
# `cmake/scripts/HuayanQmlStyleScatter.cmake` 与治理侧
# `tools/project-gates/check_qml_style_scatter.py`。两者**共用同一基线**，故必须语义等价；
# 本守卫是"防止第二实现发散"的强制手段（先例 `HuayanVerify.cmake:11-18` 担心的正是发散）。
#
# 三段证据：
#   ① 合成夹具（边界语义）：覆盖 6 位/7 位串、后接字词字符（`_`/字母）、相邻色值、
#      测试文件豁免、白名单豁免、token 宿主豁免、`build`/`__pycache__` 目录排除、
#      无基线条目（新增）与超基线两类违规 —— 比对两实现的**逐文件计数**与**违规条数**；
#   ② 真实源码树（`apps/**`）：比对两实现的逐文件计数与总量；
#   ③ 门禁本身可运行：构建体系原生实现在真实树上返回 0（当前基线内）。
#
# 说明：②③ 的 Python 侧在**未安装 Python** 的机器上显式 SKIP（构建链不要求 Python，
# 见《统一构建使用指南》"构建链不需要 Python"）；此时**构建体系原生实现仍被 ③ 校验**，
# 即"散值只挡新增"始终生效，只有"跨实现比对"这一层退化为不可用（并会明确打印 SKIP）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _root)

set(_cm_gate "${_root}/cmake/scripts/HuayanQmlStyleScatter.cmake")
if(NOT EXISTS "${_cm_gate}")
    message(FATAL_ERROR "缺少构建体系原生散值门禁：${_cm_gate}")
endif()
set(_py_gate "${_root}/tools/project-gates/check_qml_style_scatter.py")
set(_baseline "${_root}/tools/project-gates/qml_style_scatter_baseline.json")
if(NOT EXISTS "${_baseline}")
    message(FATAL_ERROR "缺少散值基线：${_baseline}")
endif()

find_program(_python NAMES python python3 py)
set(_have_py FALSE)
if(_python AND EXISTS "${_py_gate}")
    set(_have_py TRUE)
endif()

# ── 工具：运行构建体系原生门禁的"计数导出"模式 ────────────────────────────────
# 输出形如 `CMCOUNT <rel> <n>` / `CMTOTAL <n>` / `CMFILES <n>`。
function(_cm_counts _gate_root _out_counts_var _out_total_var _out_files_var)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" "-DHUAYAN_ROOT=${_gate_root}" -DHUAYAN_QSS_MODE=counts -P "${_cm_gate}"
        OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "构建体系原生门禁计数模式执行失败(rc=${_rc})：${_err}")
    endif()
    # 注意：CMake 的 message(NOTICE/STATUS) 在本工具链版本写入 **stderr**，故两路都要合并解析。
    set(_out "${_out}${_err}")
    string(REPLACE "\r\n" "\n" _out "${_out}")
    string(REGEX MATCHALL "CMCOUNT [^\n]+" _lines "${_out}")
    set(_pairs "")
    foreach(_l IN LISTS _lines)
        string(REGEX REPLACE "^CMCOUNT (.*) ([0-9]+)$" "\\1=\\2" _pair "${_l}")
        list(APPEND _pairs "${_pair}")
    endforeach()
    string(REGEX MATCH "CMTOTAL ([0-9]+)" _m "${_out}")
    set(_total "${CMAKE_MATCH_1}")
    string(REGEX MATCH "CMFILES ([0-9]+)" _m "${_out}")
    set(_files "${CMAKE_MATCH_1}")
    set(${_out_counts_var} "${_pairs}" PARENT_SCOPE)
    set(${_out_total_var} "${_total}" PARENT_SCOPE)
    set(${_out_files_var} "${_files}" PARENT_SCOPE)
endfunction()

# ── ① 合成夹具：边界语义等价 ─────────────────────────────────────────────────
set(_fx "${CMAKE_CURRENT_BINARY_DIR}/qss_equivalence_fixture")
file(REMOVE_RECURSE "${_fx}")
file(MAKE_DIRECTORY
     "${_fx}/apps/a/qml"
     "${_fx}/apps/a/qml/tests"
     "${_fx}/apps/a/build"
     "${_fx}/apps/a/qml/__pycache__"
     "${_fx}/apps/common/qml/components/equipment"
     "${_fx}/tools/project-gates")

# 违规 ①：超基线（3 > 1）
file(WRITE "${_fx}/apps/a/qml/Over.qml"
     "import QtQuick\nRectangle { color: \"#111111\"; border.color: \"#222222\"; property string s: \"#333333\" }\n")
# 通过：低于基线（2 < 5）
file(WRITE "${_fx}/apps/a/qml/Ok.qml"
     "import QtQuick\nRectangle { color: \"#444444\"; border.color: \"\" }\nRectangle { color: \"#555555\" }\n")
# 违规 ②：无基线条目（新增文件）
file(WRITE "${_fx}/apps/a/qml/New.qml"
     "import QtQuick\nRectangle { color: \"#666666\"; border.color: \"#777777\" }\n")
# 豁免：测试文件（`tst_` 前缀 / 路径含 `/tests/`）
file(WRITE "${_fx}/apps/a/qml/tst_Test.qml"
     "Rectangle { color: \"#888888\" }\nRectangle { color: \"#999999\" }\n")
file(WRITE "${_fx}/apps/a/qml/tests/Inner.qml"
     "Rectangle { color: \"#AAAAAA\" }\nRectangle { color: \"#BBBBBB\" }\n")
# 豁免：白名单前缀（工业图元本体色）
file(WRITE "${_fx}/apps/common/qml/components/equipment/Eq.qml"
     "Rectangle { color: \"#CCCCCC\" }\nRectangle { color: \"#DDDDDD\" }\n")
# 豁免：token 宿主（按 basename）
file(WRITE "${_fx}/apps/a/qml/HyTokens.qml"
     "readonly property color a: \"#EEEEEE\"\nreadonly property color b: \"#F0F0F0\"\n")
# 排除：目录分量 `build` 与 `__pycache__`
file(WRITE "${_fx}/apps/a/build/Gen.qml" "Rectangle { color: \"#123ABC\" }\n")
file(WRITE "${_fx}/apps/a/qml/__pycache__/Cached.qml" "Rectangle { color: \"#123ABD\" }\n")
# 边界：7 位串计 0、5 位串计 0、正常 6 位计 1（验证 N6 − N6W 推导）
file(WRITE "${_fx}/apps/a/qml/Edge.qml"
     "Rectangle { color: \"#1234567\" }\nRectangle { color: \"#12345\" }\nRectangle { color: \"#ABCDEF\" }\n")
# 边界：后接字词字符（`_` / 字母）计 0，后接空格计 1
file(WRITE "${_fx}/apps/a/qml/Edge2.qml"
     "Rectangle { x: \"#123456_\"; y: \"#123456g\"; z: \"#123456 \" }\n")
# 边界：相邻色值各自计 1
file(WRITE "${_fx}/apps/a/qml/Edge3.qml"
     "Rectangle { a: \"#111111\" \"#222222\" }\n")

# 夹具基线（与 Python 版 `--print-baseline` 载荷同结构）
file(WRITE "${_fx}/tools/project-gates/qml_style_scatter_baseline.json"
     "{\n  \"baseline_total\": 3,\n  \"file_count\": 2,\n  \"files\": {\n    \"apps/a/qml/Over.qml\": 1,\n    \"apps/a/qml/Ok.qml\": 5\n  }\n}\n")

# 夹具内 CMake 原生实现（计数 + 判定）
_cm_counts("${_fx}" _fx_cm_counts _fx_cm_total _fx_cm_files)
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DHUAYAN_ROOT=${_fx}" -P "${_cm_gate}"
    OUTPUT_VARIABLE _fx_cm_out ERROR_VARIABLE _fx_cm_err RESULT_VARIABLE _fx_cm_rc)
set(_fx_cm_out "${_fx_cm_out}${_fx_cm_err}")
string(REPLACE "\r\n" "\n" _fx_cm_out "${_fx_cm_out}")
string(REGEX MATCHALL "\\[ERROR\\] QSS001 [^\n]+" _fx_cm_violations "${_fx_cm_out}")
list(LENGTH _fx_cm_violations _fx_cm_nv)

# 夹具内 Python 实现（仅当 Python 可用）：需把脚本与夹具基线放到同类路径下
# （Python 版基线路径固定为"脚本同目录"，故复制脚本到夹具内）。
if(_have_py)
    file(COPY "${_py_gate}" DESTINATION "${_fx}/tools/project-gates")
    execute_process(
        COMMAND "${_python}" "${_fx}/tools/project-gates/check_qml_style_scatter.py" --root "${_fx}" --print-baseline
        OUTPUT_VARIABLE _fx_py_json ERROR_VARIABLE _fx_py_err RESULT_VARIABLE _fx_py_rc)
    if(NOT _fx_py_rc EQUAL 0)
        message(FATAL_ERROR "Python 版散值门禁（夹具 --print-baseline）执行失败：${_fx_py_err}")
    endif()
    execute_process(
        COMMAND "${_python}" "${_fx}/tools/project-gates/check_qml_style_scatter.py" --root "${_fx}"
        OUTPUT_VARIABLE _fx_py_out ERROR_VARIABLE _fx_py_err2 RESULT_VARIABLE _fx_py_rc2)
    string(REPLACE "\r\n" "\n" _fx_py_out "${_fx_py_out}")
    string(REGEX MATCHALL "\\[ERROR\\] QSS001 [^\n]+" _fx_py_violations "${_fx_py_out}")
    list(LENGTH _fx_py_violations _fx_py_nv)

    # 逐文件计数比对（双方均按路径排序：CM 侧 GLOB+SORT，Python 侧 dict(sorted(...))）
    string(JSON _fx_py_len LENGTH "${_fx_py_json}" files)
    set(_fx_py_counts "")
    if(_fx_py_len GREATER 0)
        math(EXPR _fx_py_last "${_fx_py_len} - 1")
        foreach(_i RANGE 0 ${_fx_py_last})
            string(JSON _k MEMBER "${_fx_py_json}" files ${_i})
            string(JSON _v GET "${_fx_py_json}" files "${_k}")
            list(APPEND _fx_py_counts "${_k}=${_v}")
        endforeach()
    endif()
    if(NOT "${_fx_cm_counts}" STREQUAL "${_fx_py_counts}")
        message(FATAL_ERROR
            "双实现在**合成夹具**上计数发散（构建体系原生 vs 治理侧 Python）：\n  CM: ${_fx_cm_counts}\n  PY: ${_fx_py_counts}")
    endif()
    if(NOT _fx_cm_nv EQUAL _fx_py_nv)
        message(FATAL_ERROR
            "双实现在**合成夹具**上违规条数发散：CM=${_fx_cm_nv}, PY=${_fx_py_nv}\n  CM: ${_fx_cm_violations}\n  PY: ${_fx_py_violations}")
    endif()
    # 夹具必须**确实**触发两类违规（超基线 + 无基线条目）⇒ 断言守卫非真空。
    if(_fx_cm_nv LESS 2)
        message(FATAL_ERROR
            "合成夹具未触发预期违规（应 ≥2：超基线 + 无基线条目），守卫自身失效：${_fx_cm_violations}")
    endif()
    if(_fx_cm_rc EQUAL 0)
        message(FATAL_ERROR "构建体系原生门禁在夹具上应返回非 0（存在违规），实际返回 0")
    endif()
    message(NOTICE "[OK]   合成夹具等价：逐文件计数与违规条数一致（violations=${_fx_cm_nv}）")
else()
    message(NOTICE "[SKIP] 未安装 Python：跳过夹具跨实现比对（构建体系原生门禁仍被执行）")
endif()

# ── ② 真实源码树：逐文件计数等价 ─────────────────────────────────────────────
_cm_counts("${_root}" _real_cm_counts _real_cm_total _real_cm_files)
file(READ "${_baseline}" _base_json)
string(JSON _base_total GET "${_base_json}" baseline_total)
if(NOT _real_cm_total EQUAL _base_total)
    message(FATAL_ERROR
        "真实树散值总量与基线不一致：CM=${_real_cm_total}, baseline=${_base_total}"
        "（若为**收敛**所致，请经人工审阅后用 Python 版 --print-baseline 落盘新基线）")
endif()
if(_have_py)
    execute_process(
        COMMAND "${_python}" "${_py_gate}" --root "${_root}" --print-baseline
        OUTPUT_VARIABLE _real_py_json ERROR_VARIABLE _real_py_err RESULT_VARIABLE _real_py_rc)
    if(NOT _real_py_rc EQUAL 0)
        message(FATAL_ERROR "Python 版散值门禁（--print-baseline）执行失败：${_real_py_err}")
    endif()
    string(JSON _real_py_len LENGTH "${_real_py_json}" files)
    set(_real_py_counts "")
    if(_real_py_len GREATER 0)
        math(EXPR _real_py_last "${_real_py_len} - 1")
        foreach(_i RANGE 0 ${_real_py_last})
            string(JSON _k MEMBER "${_real_py_json}" files ${_i})
            string(JSON _v GET "${_real_py_json}" files "${_k}")
            list(APPEND _real_py_counts "${_k}=${_v}")
        endforeach()
    endif()
    list(LENGTH _real_cm_counts _real_cm_n)
    list(LENGTH _real_py_counts _real_py_n)
    if(NOT "${_real_cm_counts}" STREQUAL "${_real_py_counts}")
        message(FATAL_ERROR
            "双实现在**真实源码树**上计数发散（文件数 CM=${_real_cm_n}, PY=${_real_py_n}）——"
            "必须修复后再提交；若为规则有意变更，须同步更新两份实现与其注释")
    endif()
    message(NOTICE "[OK]   真实树等价：逐文件计数一致（files=${_real_cm_n}, total=${_real_cm_total}）")
else()
    message(NOTICE "[SKIP] 未安装 Python：跳过真实树跨实现比对（构建体系原生门禁仍被执行）")
endif()

# ── ③ 门禁可运行：真实树上"只挡新增"判定返回 0 ───────────────────────────────
execute_process(
    COMMAND "${CMAKE_COMMAND}" "-DHUAYAN_ROOT=${_root}" -P "${_cm_gate}"
    OUTPUT_VARIABLE _real_out ERROR_VARIABLE _real_err RESULT_VARIABLE _real_rc)
if(NOT _real_rc EQUAL 0)
    message(FATAL_ERROR "构建体系原生散值门禁在真实树上失败(rc=${_real_rc})：${_real_err}")
endif()
set(_real_out "${_real_out}${_real_err}")
string(REPLACE "\r\n" "\n" _real_out "${_real_out}")
if(NOT _real_out MATCHES "summary: product-ui hex=")
    message(FATAL_ERROR "散值门禁未输出 summary 行（门禁输出契约改变）")
endif()

file(REMOVE_RECURSE "${_fx}")
message(NOTICE "  [OK] test_qml_style_scatter_equivalence 通过")
