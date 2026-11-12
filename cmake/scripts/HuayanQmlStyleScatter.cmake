# HuayanQmlStyleScatter.cmake — QML 无样式散值门禁（**构建体系原生实现**，CMake Script Mode）
#
# 契约来源：`tools/ai-governance/check_qml_style_scatter.py`（HR-06 `设计系统.md:98` 的实现；
# 裁定 D105-b=A / D114-c=A）——本文件是其**等价移植**，与 Python 版**共用同一基线
# `tools/ai-governance/qml_style_scatter_baseline.json`，只挡新增 / 只挡超基线。
#
# 为何可以在构建体系内实现（豁免既有"治理资产不在构建链重复实现"取向的**理由差异**，
# 裁定 D120-a=A；对照 `cmake/scripts/HuayanVerify.cmake:11-18` 的编码门禁先例）：
#   * 编码门禁**无法等价表达**——其规则依赖 Unicode 字符类正则，CMake `string(REGEX)` 按
#     字节匹配（先例原文："强行改写只会产生一份低保真且与治理侧发散的第二实现"）；
#   * 本门禁的规则是**纯 ASCII 可精确表达**的：`#[0-9A-Fa-f]{6}\b`（6 位十六进制 + 词边界）。
#     CMake regex 不支持 `{n}` 量词与 `\b`，故按下列**无损推导**等价实现：
#       ① 长度维度：`N6 = MATCHALL("#" + 6×[0-9A-Fa-f])` 会把 n≥6 的十六进制串各计 1 次，
#          `N7 = MATCHALL("#" + 7×[0-9A-Fa-f])` 只在 n≥7 时各计 1 次 ⇒ **恰为 6 位** = N6 − N7；
#       ② 词边界维度：Python 的 `\b` 要求第 6 位之后是**非字词字符**（`[0-9A-Za-z_]` 之外）。
#          `N6W = MATCHALL(N6 模式 + [0-9A-Za-z_])` 恰好覆盖"n=6 但后接字词字符"与"n≥7"两类，
#          而后者在 N7 中同样各计 1 次 ⇒ **精确计数 = N6 − N6W**。
#       自证样例见 `cmake/scripts/tests/test_qml_style_scatter_equivalence.cmake`（含 7 位串、
#       `#123456_`、相邻色值等边界），并由等价守卫**在同一真实源码树上**比对两实现逐文件计数。
#   * 本实现**不引入 Python 依赖**（构建链仍无需 Python，符合 `统一构建使用指南.md:113`）。
#
# 用法：
#   检查（默认）：cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/HuayanQmlStyleScatter.cmake
#   计数导出    ：同上并加 -DHUAYAN_QSS_MODE=counts   （供等价守卫逐文件比对）
# 退出码：0 = 通过；非 0 = 存在违规（QSS001）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _qss_root)

# ── 规则常量（与 Python 版逐条对齐）────────────────────────────────────────────
set(_qss_c "[0-9A-Fa-f]")
set(_QSS_RE6 "#${_qss_c}${_qss_c}${_qss_c}${_qss_c}${_qss_c}${_qss_c}")
set(_QSS_RE6W "${_QSS_RE6}[0-9A-Za-z_]")

# 7 个 token/theme 源：其内的色值即"事实源本身"，不属散值。
set(_QSS_TOKEN_FILES
    HyTokens.qml
    HyTheme.qml
    HySharedDesignTokens.qml
    HyThemeTokens.qml
    HyDesignTokens.qml
    HyPrototypeTheme.qml)

# 白名单：图元本体色 / 场景装饰（按裁定 D104-b 的建议边界）。
set(_QSS_WHITELIST_PREFIXES
    "apps/common/qml/components/equipment/"
    "apps/common/qml/components/process/"
    "apps/common/qml/components/video/"
    "apps/common/qml/components/industrial/"
    "apps/runtime/templates/")

# 与 Python `_qml_files()` 一致：仅 `apps/**`，排除 `.git` / `build` / `__pycache__` 目录分量。
set(_QSS_EXCLUDED_DIRS ".git" "build" "__pycache__")

# ── 工具：豁免判定（token 宿主 / 测试文件 / 白名单）────────────────────────────
function(_qss_is_exempt _rel _out)
    get_filename_component(_base "${_rel}" NAME)
    if(_base IN_LIST _QSS_TOKEN_FILES)
        set(${_out} TRUE PARENT_SCOPE)
        return()
    endif()
    # 测试文件豁免（裁定 D114-c=A）：其色字面值是期望值（契约），既不计入基线也不得被 token 化。
    if(_base MATCHES "^tst_" OR _rel MATCHES "(^|/)tests/")
        set(${_out} TRUE PARENT_SCOPE)
        return()
    endif()
    foreach(_prefix IN LISTS _QSS_WHITELIST_PREFIXES)
        if(_rel MATCHES "^${_prefix}")
            set(${_out} TRUE PARENT_SCOPE)
            return()
        endif()
    endforeach()
    set(${_out} FALSE PARENT_SCOPE)
endfunction()

# ── 工具：精确计数（= Python `HEX_RE.findall()` 的长度）──────────────────────
function(_qss_count_hex _path _out)
    file(READ "${_path}" _text)
    string(REGEX MATCHALL "${_QSS_RE6}" _m6 "${_text}")
    list(LENGTH _m6 _n6)
    string(REGEX MATCHALL "${_QSS_RE6W}" _m6w "${_text}")
    list(LENGTH _m6w _n6w)
    math(EXPR _n "${_n6} - ${_n6w}")
    set(${_out} "${_n}" PARENT_SCOPE)
endfunction()

# ── 扫描 ─────────────────────────────────────────────────────────────────────
file(GLOB_RECURSE _qss_files LIST_DIRECTORIES FALSE "${_qss_root}/apps/*.qml")
list(SORT _qss_files)

set(_qss_counts "")
foreach(_f IN LISTS _qss_files)
    file(RELATIVE_PATH _rel "${_qss_root}" "${_f}")
    file(TO_CMAKE_PATH "${_rel}" _rel)

    # 排除目录分量（与 Python os.walk 的 dirnames 过滤等价）。
    set(_skip FALSE)
    foreach(_d IN LISTS _QSS_EXCLUDED_DIRS)
        if(_rel MATCHES "(^|/)${_d}/")
            set(_skip TRUE)
        endif()
    endforeach()
    if(_skip)
        continue()
    endif()

    _qss_is_exempt("${_rel}" _exempt)
    if(_exempt)
        continue()
    endif()

    _qss_count_hex("${_f}" _n)
    if(_n GREATER 0)
        list(APPEND _qss_counts "${_rel}=${_n}")
    endif()
endforeach()

list(LENGTH _qss_counts _qss_file_count)
math(EXPR _qss_total_actual 0)
foreach(_pair IN LISTS _qss_counts)
    string(REGEX REPLACE "^.*=" "" _v "${_pair}")
    math(EXPR _qss_total_actual "${_qss_total_actual} + ${_v}")
endforeach()

# ── 计数导出模式（等价守卫用；不判定）────────────────────────────────────────
if(DEFINED HUAYAN_QSS_MODE AND HUAYAN_QSS_MODE STREQUAL "counts")
    foreach(_pair IN LISTS _qss_counts)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _rel "${_pair}")
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _v "${_pair}")
        message(NOTICE "CMCOUNT ${_rel} ${_v}")
    endforeach()
    message(NOTICE "CMTOTAL ${_qss_total_actual}")
    message(NOTICE "CMFILES ${_qss_file_count}")
    return()
endif()

# ── 基线（只读，不自动改写；`--print-baseline` 由 Python 版负责）──────────────
set(_qss_baseline_file "${_qss_root}/tools/ai-governance/qml_style_scatter_baseline.json")
set(_qss_allowed "")
set(_qss_allowed_total 0)
if(EXISTS "${_qss_baseline_file}")
    file(READ "${_qss_baseline_file}" _bjson)
    string(JSON _blen ERROR_VARIABLE _berr LENGTH "${_bjson}" files)
    if(_berr)
        # 与 Python 版 `dict(baseline.get("files") or {})` 一致：无 `files` 成员 ⇒ 视为空基线
        # （JSON 本身语法错误时 Python 会抛异常；此处由 `string(JSON ... LENGTH)` 的语法错误
        #  在下方无 `files` 路径时同样以空基线处理，行为对"只挡新增"是**更严**的一侧）。
        message(WARNING "基线缺少 'files' 成员，按空基线处理：${_qss_baseline_file}（${_berr}）")
        set(_blen 0)
    endif()
    if(_blen GREATER 0)
        math(EXPR _blast "${_blen} - 1")
        foreach(_i RANGE 0 ${_blast})
            string(JSON _key MEMBER "${_bjson}" files ${_i})
            string(JSON _val GET "${_bjson}" files "${_key}")
            list(APPEND _qss_allowed "${_key}=${_val}")
            math(EXPR _qss_allowed_total "${_qss_allowed_total} + ${_val}")
        endforeach()
    endif()
endif()

# ── 判定：只挡新增（无基线条目）与超基线 ──────────────────────────────────────
set(_qss_violations "")
foreach(_pair IN LISTS _qss_counts)
    string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _rel "${_pair}")
    string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _n "${_pair}")
    set(_limit "")
    foreach(_apair IN LISTS _qss_allowed)
        string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\1" _arel "${_apair}")
        if(_arel STREQUAL "${_rel}")
            string(REGEX REPLACE "^(.*)=([0-9]+)$" "\\2" _limit "${_apair}")
        endif()
    endforeach()
    if(_limit STREQUAL "")
        list(APPEND _qss_violations
             "${_rel}: ${_n} hardcoded hex value(s) in a file with no baseline entry")
    elseif(_n GREATER _limit)
        list(APPEND _qss_violations
             "${_rel}: ${_n} hardcoded hex value(s) > baseline ${_limit}")
    endif()
endforeach()

list(LENGTH _qss_violations _qss_nv)
list(LENGTH _QSS_WHITELIST_PREFIXES _qss_whitelist_count)
foreach(_v IN LISTS _qss_violations)
    message(NOTICE "[ERROR] QSS001 ${_v}")
endforeach()
message(NOTICE
    "summary: product-ui hex=${_qss_total_actual} (baseline ${_qss_allowed_total}) \
files=${_qss_file_count} exempt_whitelist=${_qss_whitelist_count} violations=${_qss_nv}")

if(_qss_nv GREATER 0)
    message(FATAL_ERROR
        "散值门禁失败：${_qss_nv} 处（QSS001）。产品 UI 不得新增硬编码色值；\
请改用 token 宿主（`HyTokens`/`HyTheme`/`HySharedDesignTokens`/`HyThemeTokens`/`HyDesignTokens`）。\
若确需调整基线，用 Python 版 `--print-baseline` 经人工审阅后落盘。")
endif()
message(NOTICE "  [OK] QML 散值门禁通过（只挡新增；基线只读）")
