# test_qml_module_dup_types.cmake — QML 组件"同文件多类型名注册"禁新增门禁（#2751 P0-2，裁定 D28=B）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_qml_module_dup_types.cmake
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_DUMP=1 -P …   # 打印当前存量集（用于刷新基线）
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 事实依据（#2751 P0-2）：`apps/runtime/qml/components/common/qmldir` 有 **9 组**同一个
#   `.qml` 被注册为**两个组件类型名**（`Hy*` 与 `Industrial*` 两族并存），违反 Qt 惯例
#   "组件名与文件名一致"，且调用方就此分叉。
#
# 裁定（**D28 = B：保留双名 + 禁新增**）：
#   - 存量 9 组**保留**（不破坏任何现有 QML 调用方），登记为技术债；
#   - **禁止新增**：任何基线之外的"同文件多类型"注册，或已登记项注册数上升 ⇒ FAIL。
#
# 判据：
#   R1 新出现"同文件多类型"注册（不在基线）⇒ FAIL；
#   R2 已登记项的注册数上升 ⇒ FAIL；
#   R3 扫描退化（qmldir 文件数 / 解析到的 qmldir 条目数低于下限）⇒ FAIL（防恒真假绿）。
#   基线条目消失或下降 ⇒ NOTICE（请刷新基线，不判失败）；基线缺失或零条目 ⇒ fail-closed。
#
# 注：`file(STRINGS)` 只提取可打印 ASCII 串 ⇒ 含中文注释的行会被拆碎，
#   故这里用严格 REGEX 过滤（qmldir 条目行本身为纯 ASCII）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_BASELINE "${HUAYAN_ROOT}/cmake/scripts/tests/qml-dup-type-baseline.txt")
if(DEFINED HUAYAN_BASELINE)
    set(_HUAYAN_BASELINE "${HUAYAN_BASELINE}")
endif()

if(NOT DEFINED HUAYAN_MIN_QMLDIRS)
    set(HUAYAN_MIN_QMLDIRS 25)
endif()
if(NOT DEFINED HUAYAN_MIN_ENTRIES)
    set(HUAYAN_MIN_ENTRIES 120)
endif()
set(_HUAYAN_MIN_QMLDIRS "${HUAYAN_MIN_QMLDIRS}")
set(_HUAYAN_MIN_ENTRIES "${HUAYAN_MIN_ENTRIES}")

set(_HUAYAN_ROOTS apps src services tests)
set(_HUAYAN_SKIP_NAMES build depends thirdpart third_party .git)

# ── 1. 收集 qmldir ────────────────────────────────────────────────
set(_dirs "")
foreach(_root IN LISTS _HUAYAN_ROOTS)
    if(NOT IS_DIRECTORY "${HUAYAN_ROOT}/${_root}")
        message(SEND_ERROR "[FAIL] 扫描根缺失：${HUAYAN_ROOT}/${_root}")
        continue()
    endif()
    file(GLOB_RECURSE _cand RELATIVE "${HUAYAN_ROOT}" "${HUAYAN_ROOT}/${_root}/*")
    foreach(_f IN LISTS _cand)
        string(REPLACE "\\" "/" _f "${_f}")
        get_filename_component(_name "${_f}" NAME)
        if(NOT _name STREQUAL "qmldir")
            continue()
        endif()
        set(_skip FALSE)
        foreach(_s IN LISTS _HUAYAN_SKIP_NAMES)
            if(_f MATCHES "(^|/)${_s}/")
                set(_skip TRUE)
            endif()
        endforeach()
        if(_skip)
            continue()
        endif()
        list(APPEND _dirs "${_f}")
    endforeach()
endforeach()
list(SORT _dirs)
list(LENGTH _dirs _n_dirs)

# ── 2. 解析条目并统计 (qmldir, .qml 文件) 的注册次数 ───────────────
set(_entries "")   # 形如 "<qml文件>|<qmldir>"
foreach(_f IN LISTS _dirs)
    file(STRINGS "${HUAYAN_ROOT}/${_f}" _lines REGEX "\\.qml[ \t]*$")
    foreach(_l IN LISTS _lines)
        string(REGEX MATCH "([A-Za-z0-9_./-]+\\.qml)[ \t]*$" _m "${_l}")
        if("${CMAKE_MATCH_1}" STREQUAL "")
            continue()
        endif()
        list(APPEND _entries "${CMAKE_MATCH_1}|${_f}")
    endforeach()
endforeach()
list(LENGTH _entries _n_entries)

set(_key_names "")
foreach(_e IN LISTS _entries)
    string(REPLACE "|" ";" _p "${_e}")
    list(GET _p 0 _qml)
    list(GET _p 1 _dir)
    set(_k "${_dir}::${_qml}")
    if(DEFINED _CNT_${_k})
        math(EXPR _CNT_${_k} "${_CNT_${_k}}+1")
    else()
        set(_CNT_${_k} 1)
        list(APPEND _key_names "${_k}")
    endif()
endforeach()

set(_current "")
foreach(_k IN LISTS _key_names)
    if(_CNT_${_k} LESS 2)
        continue()
    endif()
    list(APPEND _current "${_k}|${_CNT_${_k}}")
endforeach()
list(SORT _current)

if(DEFINED HUAYAN_DUMP)
    foreach(_c IN LISTS _current)
        string(REPLACE "|" " " _c "${_c}")
        string(REPLACE "::" " " _c "${_c}")
        message(NOTICE "${_c}")
    endforeach()
    message(NOTICE "[dump] qmldirs=${_n_dirs} entries=${_n_entries} dups=${_current}")
    return()
endif()

# ── 3. 基线（fail-closed）─────────────────────────────────────────
if(NOT EXISTS "${_HUAYAN_BASELINE}")
    message(FATAL_ERROR "[FAIL] 基线文件缺失（fail-closed）：${_HUAYAN_BASELINE}")
endif()
set(_base_keys "")
file(STRINGS "${_HUAYAN_BASELINE}" _bl
     REGEX "^[A-Za-z0-9_./-]+/[A-Za-z0-9_./-]+[ \t]+[A-Za-z0-9_.-]+\\.qml[ \t]+[0-9]+[ \t]*$")
foreach(_l IN LISTS _bl)
    string(REGEX MATCH "^([A-Za-z0-9_./-]+/[A-Za-z0-9_./-]+)[ \t]+([A-Za-z0-9_.-]+\\.qml)[ \t]+([0-9]+)[ \t]*$"
           _m "${_l}")
    set(_k "${CMAKE_MATCH_1}::${CMAKE_MATCH_2}")
    set("_BASE_CNT_${_k}" "${CMAKE_MATCH_3}")
    list(APPEND _base_keys "${_k}")
endforeach()
list(LENGTH _base_keys _n_base)
if(_n_base EQUAL 0)
    message(FATAL_ERROR "[FAIL] 基线未解析到任何条目（fail-closed）：${_HUAYAN_BASELINE}")
endif()

# ── 4. 判据 R1~R3 ─────────────────────────────────────────────────
set(_violations "")
foreach(_c IN LISTS _current)
    string(REPLACE "|" ";" _p "${_c}")
    list(GET _p 0 _k)
    list(GET _p 1 _cnt)
    if(NOT _k IN_LIST _base_keys)
        list(APPEND _violations "R1 新增同文件多类型注册：'${_k}' 注册数=${_cnt}（D28=B：存量保留、禁止新增）")
        continue()
    endif()
    if(_cnt GREATER _BASE_CNT_${_k})
        list(APPEND _violations "R2 注册数上升：'${_k}' 当前=${_cnt} 基线=${_BASE_CNT_${_k}}")
    endif()
endforeach()

foreach(_bk IN LISTS _base_keys)
    if(NOT DEFINED _CNT_${_bk} OR _CNT_${_bk} LESS 2)
        message(NOTICE "  [stale] 基线条目已不再构成多类型注册：'${_bk}'（请从基线删除该行）")
    elseif(_CNT_${_bk} LESS _BASE_CNT_${_bk})
        message(NOTICE "  [stale] '${_bk}' 注册数下降为 ${_CNT_${_bk}}（基线 ${_BASE_CNT_${_bk}}，请同步刷新）")
    endif()
endforeach()

if(_n_dirs LESS _HUAYAN_MIN_QMLDIRS OR _n_entries LESS _HUAYAN_MIN_ENTRIES)
    message(SEND_ERROR
        "[FAIL] 扫描退化（防恒真假绿）：qmldirs=${_n_dirs}（下限 ${_HUAYAN_MIN_QMLDIRS}）"
        " entries=${_n_entries}（下限 ${_HUAYAN_MIN_ENTRIES}）")
endif()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] QML 组件双命名门禁：${_v}")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_nv} 项同文件多类型注册（#2751 P0-2 / D28=B）")
endif()

list(LENGTH _current _nc)
message(NOTICE "[OK]   同文件多类型注册与基线一致（${_nc} 组；qmldirs=${_n_dirs} entries=${_n_entries}）")
message(NOTICE "  [OK] test_qml_module_dup_types 通过")
