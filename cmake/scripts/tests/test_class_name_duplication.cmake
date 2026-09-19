# test_class_name_duplication.cmake — 同名类定义门禁（#2751 P1-3）
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_class_name_duplication.cmake
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_DUMP=1 -P cmake/scripts/tests/test_class_name_duplication.cmake
#     （DUMP 模式打印当前冲突集，用于刷新基线；退出码恒为 0）
# 退出码 0 = 通过；非 0 = 失败（fail-closed）。
#
# 事实依据（#2751 P1-3）：全仓存在"同名不同物"的类定义，其中 `ActionExecutor` 为
#   **全局类**（`src/uibridge/actionexecutor.h`）与**命名空间内类**
#   （`huayan::control::ActionExecutor`）同名 ⇒ 在 QML 注册（上下文属性）与
#   `main.cpp` 装配处存在误用风险。本轮把该例收敛为 `huayan::control::DeviceActionExecutor`，
#   并把"冲突集不得增长"固化为本门禁。
#
# 判据（与基线文件 class-name-duplication-baseline.txt 精确比对）：
#   R1 新增同名：出现基线之外、且定义数 >= 2 的类名 ⇒ FAIL；
#   R2 数量增长：已登记类名的定义数大于基线值 ⇒ FAIL；
#   R3 种类升级：已登记类名的种类升级为 `global-ns`（全局定义与命名空间内定义同名）⇒ FAIL；
#   R4 扫描退化：扫描文件数 / 解析到的定义数低于下限 ⇒ FAIL（防"恒真假绿"）。
#   基线中已消失或定义数下降的条目 ⇒ NOTICE（请刷新基线，不判失败）。
#
# 为什么不是"全仓唯一"：实测定义级同名共 21 组，绝大多数是**合法**情形
#   （不同命名空间的同名类型、各 translation unit 的局部类型、per-service
#   `main.cpp` 本地结构），因此判据取"**冲突集不得增长**"，
#   与 `false-green-baseline.txt`（"存量已登记项；不允许增长"）同范式。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

set(_HUAYAN_BASELINE
    "${HUAYAN_ROOT}/cmake/scripts/tests/class-name-duplication-baseline.txt")
if(DEFINED HUAYAN_BASELINE)
    set(_HUAYAN_BASELINE "${HUAYAN_BASELINE}")
endif()

set(_HUAYAN_ROOTS apps src services tests)
set(_HUAYAN_SUFFIXES .h .hh .hpp .hxx .c .cc .cpp .cxx)
set(_HUAYAN_SKIP_NAMES build depends thirdpart third_party .git)
# 非退化下限（实测值见基线生成记录；低于下限说明扫描失效 ⇒ FAIL）
# 允许用 -DHUAYAN_MIN_FILES= / -DHUAYAN_MIN_DEFS= 覆盖（供哨兵夹具的负向证明使用）。
if(NOT DEFINED HUAYAN_MIN_FILES)
    set(HUAYAN_MIN_FILES 300)
endif()
if(NOT DEFINED HUAYAN_MIN_DEFS)
    set(HUAYAN_MIN_DEFS 300)
endif()
set(_HUAYAN_MIN_FILES "${HUAYAN_MIN_FILES}")
set(_HUAYAN_MIN_DEFS "${HUAYAN_MIN_DEFS}")

# ── 1. 收集待扫描文件 ─────────────────────────────────────────────
set(_files "")
foreach(_root IN LISTS _HUAYAN_ROOTS)
    if(NOT IS_DIRECTORY "${HUAYAN_ROOT}/${_root}")
        message(SEND_ERROR "[FAIL] 扫描根缺失：${HUAYAN_ROOT}/${_root}")
        continue()
    endif()
    file(GLOB_RECURSE _cand RELATIVE "${HUAYAN_ROOT}" "${HUAYAN_ROOT}/${_root}/*")
    foreach(_f IN LISTS _cand)
        string(REPLACE "\\" "/" _f "${_f}")
        get_filename_component(_ext "${_f}" EXT)
        if(NOT _ext IN_LIST _HUAYAN_SUFFIXES)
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
        list(APPEND _files "${_f}")
    endforeach()
endforeach()
list(LENGTH _files _n_files)

# ── 2. 解析"定义级"类/结构体名（跳过导出宏等全大写 token；忽略前向声明）──
set(_defs "")
foreach(_f IN LISTS _files)
    file(STRINGS "${HUAYAN_ROOT}/${_f}" _lines)
    set(_lineno 0)
    set(_has_ns FALSE)
    foreach(_l IN LISTS _lines)
        math(EXPR _lineno "${_lineno}+1")
        if(_l MATCHES "^[ \t]*namespace[ \t]+[A-Za-z_]")
            set(_has_ns TRUE)
        endif()
        if(NOT _l MATCHES "^[ \t]*(class|struct)[ \t]+")
            continue() # 排除 `enum class`、`friend class`
        endif()
        string(REGEX REPLACE "^[ \t]*(class|struct)[ \t]+" "" _rest "${_l}")
        # 前向声明：`class X;`（无 `:`/`{`/`final`）不计入定义
        if(NOT _rest MATCHES "(:|\\{|[ \t]final)")
            continue()
        endif()
        string(REGEX REPLACE "[:{].*$" "" _head "${_rest}")
        while(_head MATCHES "^[A-Z0-9_]+[ \t]+")
            string(REGEX REPLACE "^[A-Z0-9_]+[ \t]+" "" _head "${_head}")
        endwhile()
        if(NOT _head MATCHES "^([A-Za-z_][A-Za-z0-9_]*)")
            continue()
        endif()
        set(_name "${CMAKE_MATCH_1}")
        if(_name MATCHES "^_")
            continue() # 实现细节类型（`_modbus` 等）不计入
        endif()
        if(_has_ns)
            set(_kind "ns")
        else()
            set(_kind "global")
        endif()
        list(APPEND _defs "${_name}|${_f}|${_lineno}|${_kind}")
    endforeach()
endforeach()
list(LENGTH _defs _n_defs)

# ── 3. 聚合：每个类名的定义数与种类 ───────────────────────────────
set(_cur_names "")
foreach(_d IN LISTS _defs)
    string(REPLACE "|" ";" _p "${_d}")
    list(GET _p 0 _nm)
    list(GET _p 3 _k)
    if(DEFINED _CNT_${_nm})
        math(EXPR _CNT_${_nm} "${_CNT_${_nm}}+1")
    else()
        set(_CNT_${_nm} 1)
        list(APPEND _cur_names "${_nm}")
    endif()
    set(_KIND_${_nm}_${_k} TRUE)
endforeach()

set(_current "")
foreach(_nm IN LISTS _cur_names)
    if(_CNT_${_nm} LESS 2)
        continue()
    endif()
    if(DEFINED _KIND_${_nm}_ns AND DEFINED _KIND_${_nm}_global)
        set(_agg "global-ns")
    elseif(DEFINED _KIND_${_nm}_global)
        set(_agg "global")
    else()
        set(_agg "ns")
    endif()
    list(APPEND _current "${_nm}|${_CNT_${_nm}}|${_agg}")
endforeach()
list(SORT _current)

if(DEFINED HUAYAN_DUMP)
    foreach(_c IN LISTS _current)
        string(REPLACE "|" " " _c "${_c}")
        message(NOTICE "${_c}")
    endforeach()
    message(NOTICE "[dump] files=${_n_files} defs=${_n_defs} collisions=${_current}")
    return()
endif()

# ── 4. 读取基线 ───────────────────────────────────────────────────
# 注意：`file(STRINGS)` 只提取**可打印 ASCII 串**——含中文（非 ASCII）的注释行会被
# 拆成多个片段。因此这里用严格 REGEX 只放行 `<类名> <定义数> [种类]` 形式的行
# （条目行必须保持纯 ASCII），注释片段自然被滤除。基线缺失 = fail-closed。
if(NOT EXISTS "${_HUAYAN_BASELINE}")
    message(FATAL_ERROR "[FAIL] 基线文件缺失（fail-closed）：${_HUAYAN_BASELINE}")
endif()
set(_base_names "")
file(STRINGS "${_HUAYAN_BASELINE}" _bl
     REGEX "^[A-Za-z_][A-Za-z0-9_]*[ \t]+[0-9]+([ \t]+(ns|global|global-ns))?[ \t]*$")
foreach(_l IN LISTS _bl)
    string(REGEX MATCH
           "^([A-Za-z_][A-Za-z0-9_]*)[ \t]+([0-9]+)([ \t]+(ns|global|global-ns))?[ \t]*$"
           _m "${_l}")
    set(_bn "${CMAKE_MATCH_1}")
    set(_bc "${CMAKE_MATCH_2}")
    set(_bk "ns")
    if(NOT "${CMAKE_MATCH_4}" STREQUAL "")
        set(_bk "${CMAKE_MATCH_4}")
    endif()
    set("_BASE_CNT_${_bn}" "${_bc}")
    set("_BASE_KIND_${_bn}" "${_bk}")
    list(APPEND _base_names "${_bn}")
endforeach()
list(LENGTH _base_names _n_base)
if(_n_base EQUAL 0)
    message(FATAL_ERROR "[FAIL] 基线未解析到任何条目（fail-closed）：${_HUAYAN_BASELINE}")
endif()

# ── 5. 判据 R1~R4 ─────────────────────────────────────────────────
set(_violations "")
foreach(_c IN LISTS _current)
    string(REPLACE "|" ";" _p "${_c}")
    list(GET _p 0 _nm)
    list(GET _p 1 _cnt)
    list(GET _p 2 _agg)
    if(NOT _nm IN_LIST _base_names)
        list(APPEND _violations
            "R1 新增同名类定义：'${_nm}' 定义数=${_cnt}，基线未登记（请消除同名或先经裁定登记）")
        continue()
    endif()
    if(_cnt GREATER _BASE_CNT_${_nm})
        list(APPEND _violations
            "R2 同名类定义增长：'${_nm}' 当前=${_cnt} 基线=${_BASE_CNT_${_nm}}")
    endif()
    if(_agg STREQUAL "global-ns" AND NOT _BASE_KIND_${_nm} STREQUAL "global-ns")
        list(APPEND _violations
            "R3 种类升级为全局vs命名空间：'${_nm}' 当前=${_agg} 基线=${_BASE_KIND_${_nm}}")
    endif()
endforeach()

# 基线陈旧提示（不判失败）
foreach(_bn IN LISTS _base_names)
    if(NOT DEFINED _CNT_${_bn} OR _CNT_${_bn} LESS 2)
        message(NOTICE "  [stale] 基线条目已不再构成同名：'${_bn}'（请从基线删除该行）")
    elseif(_CNT_${_bn} LESS _BASE_CNT_${_bn})
        message(NOTICE "  [stale] '${_bn}' 定义数下降为 ${_CNT_${_bn}}（基线 ${_BASE_CNT_${_bn}}，请同步刷新）")
    endif()
endforeach()

if(_n_files LESS _HUAYAN_MIN_FILES OR _n_defs LESS _HUAYAN_MIN_DEFS)
    message(SEND_ERROR
        "[FAIL] 扫描退化（防恒真假绿）：files=${_n_files}（下限 ${_HUAYAN_MIN_FILES}）"
        " defs=${_n_defs}（下限 ${_HUAYAN_MIN_DEFS}）")
endif()

if(_violations)
    list(LENGTH _violations _nv)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] 同名类门禁：${_v}")
    endforeach()
    message(FATAL_ERROR "[FAIL] 检出 ${_nv} 项同名类冲突（#2751 P1-3）")
endif()

list(LENGTH _current _nc)
message(NOTICE "[OK]   同名类冲突集与基线一致（${_nc} 组；files=${_n_files} defs=${_n_defs}）")
message(NOTICE "  [OK] test_class_name_duplication 通过")
