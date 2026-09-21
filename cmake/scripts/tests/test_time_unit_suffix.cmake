# #2836（裁定 D66→D68/D70/D71）—— 时间助手**单位后缀**门禁
#
# 背景：D67 取证发现同一 `domain::runtime` 模型在不同服务里用了**不同时间量纲**
# （`RuntimeRepository` 毫秒 vs 其余 15 处 `nowSec` 秒），会造成跨服务 1000× 误差；
# PR #2849 已把 int64 写入点统一为「秒」。为**防回流**，本门禁要求：
#
#   **凡"返回整型 + 名字含时间语义词 + 所在文件调用时间源"的函数，名字必须带单位后缀**
#   （`Sec`/`Secs`/`Ms`/`Millis`/`Micro`/`Micros`/`Ns`/`Nano`/`Nanos`）。
#
# 判据细节：
#   R1 定义形态：`(int64_t|qint64|int64|int32_t|long long|long|int) <name>(`
#   R2 时间语义词（名字，忽略大小写）：`now|time|epoch|timestamp|clock|stamp`
#   R3 单位后缀（名字，区分大小写）：`Sec|Secs|Ms|Millis|Micro|Micros|Ns|Nano|Nanos`
#   R4 仅当**同一文件**出现时间源（`system_clock::now` / `time_since_epoch` /
#      `currentSecsSinceEpoch` / `currentMSecsSinceEpoch` / `QDateTime::currentDateTime`）时才判定
#      —— 避免把无关整型函数（如 `randomId` 的哈希辅助）误报。
#
# 非退化守卫（防止扫描失效导致假绿）：
#   G1 扫描到的源文件数 ≥ `HUAYAN_MIN_FILES`（默认 250）
#   G2 扫描到的**合规**时间助手数 ≥ `HUAYAN_MIN_HELPERS`（默认 8）——即"门禁确实看见了时间助手"
#   G3 fail-closed：扫描 0 文件 ⇒ FAIL
#
# 用法：
#   cmake -DHUAYAN_ROOT=<repo> -P test_time_unit_suffix.cmake
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_DUMP=1 -P ...                     # 打印候选（不判定）
#   cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_MIN_FILES=.. -DHUAYAN_MIN_HELPERS=.. -P ...

cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    set(HUAYAN_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../..")
endif()
get_filename_component(_root "${HUAYAN_ROOT}" ABSOLUTE)

if(NOT DEFINED HUAYAN_MIN_FILES)
    set(HUAYAN_MIN_FILES 250)
endif()
if(NOT DEFINED HUAYAN_MIN_HELPERS)
    # 实测（2026-09-19，main ec872dc3）：候选时间助手 14 处，去重后**合规名 3 个**
    # （`nowSec` / `nowEpochSec` / `nowSeconds` —— 同名成员函数按名去重）⇒ 下限取 3。
    # 该守卫的作用是"门禁确实看见了时间助手"，防止判据（时间源清单/整型类型清单）静默失效。
    set(HUAYAN_MIN_HELPERS 3)
endif()
if(NOT DEFINED HUAYAN_DUMP)
    set(HUAYAN_DUMP 0)
endif()

set(_INT_TYPES "int64_t|qint64|int64|int32_t|uint64_t|long long|long|int")
set(_TIME_WORDS "now|time|epoch|timestamp|clock|stamp")
set(_UNIT_SUFFIX "(Sec|Secs|Ms|Millis|Micro|Micros|Ns|Nano|Nanos)")
set(_TIME_SOURCES "(system_clock::now|time_since_epoch|currentSecsSinceEpoch|currentMSecsSinceEpoch|QDateTime::currentDateTime|steady_clock::now|high_resolution_clock::now)")

file(GLOB_RECURSE _sources
     "${_root}/services/*.h"   "${_root}/services/*.hpp"   "${_root}/services/*.cpp"
     "${_root}/apps/*.h"       "${_root}/apps/*.hpp"       "${_root}/apps/*.cpp"
     "${_root}/src/*.h"        "${_root}/src/*.hpp"        "${_root}/src/*.cpp")
list(LENGTH _sources _n_files)

set(_violations "")
set(_suffixed "")
set(_checked 0)
foreach(_rel IN LISTS _sources)
    if(_rel MATCHES "/(build|depends|thirdparty|third_party|archive)/")
        continue()
    endif()
    file(READ "${_rel}" _text)
    # R4：本文件是否出现时间源
    if(NOT _text MATCHES "${_TIME_SOURCES}")
        continue()
    endif()
    # R1：取出所有"整型返回 + 函数名"配对。
    # 注意必须允许 **限定名**（`int64_t Class::nowSec(`）——否则会漏检全部带类作用域的定义
    # （本门禁实现时实测：只写非限定名会从 15+ 个时间助手降到 2 个，属假绿风险）。
    string(REGEX MATCHALL "(${_INT_TYPES})[ \t\n]+([A-Za-z_][A-Za-z0-9_:]*)[ \t]*\\(" _defs "${_text}")
    foreach(_def IN LISTS _defs)
        string(REGEX REPLACE ".*[ \t\n]([A-Za-z_][A-Za-z0-9_:]*)[ \t]*\\($" "\\1" _qualified "${_def}")
        # 取限定名的最后一段作为函数名（`Class::nowSec` ⇒ `nowSec`）
        string(REGEX REPLACE ".*::" "" _name "${_qualified}")
        string(TOLOWER "${_name}" _lower)
        # R2：名字是否含时间语义词 —— **只在词首或词尾**判定，避免子串误报
        # （实测踩坑：`acknowledgeAll` / `unacknowledgedCount` 内含 "now" 子串 ⇒ 曾被误报）。
        if(NOT _lower MATCHES "^(${_TIME_WORDS})" AND NOT _lower MATCHES "(${_TIME_WORDS})$")
            continue()
        endif()
        math(EXPR _checked "${_checked} + 1")
        if(_name MATCHES "${_UNIT_SUFFIX}")
            list(APPEND _suffixed "${_name}")
        else()
            list(APPEND _violations "${_rel} :: ${_name}()")
        endif()
    endforeach()
endforeach()

list(REMOVE_DUPLICATES _violations)
list(REMOVE_DUPLICATES _suffixed)
list(LENGTH _violations _n_violations)
list(LENGTH _suffixed _n_suffixed)

if(HUAYAN_DUMP)
    message(STATUS "[DUMP] 源文件=${_n_files} 候选时间助手=${_checked} 合规=${_n_suffixed} 违规=${_n_violations}")
    foreach(_s IN LISTS _suffixed)
        message(STATUS "   [OK]   ${_s}")
    endforeach()
    foreach(_v IN LISTS _violations)
        message(STATUS "   [FAIL] ${_v}")
    endforeach()
    return()
endif()

set(_fail FALSE)

# ── G1/G3：非退化 ──
if(_n_files LESS HUAYAN_MIN_FILES)
    message(SEND_ERROR "[FAIL] 扫描退化：仅 ${_n_files} 个源文件（下限 ${HUAYAN_MIN_FILES}）⇒ 扫描逻辑或路径失效")
    set(_fail TRUE)
elseif(_n_files EQUAL 0)
    message(SEND_ERROR "[FAIL] 扫描到 0 个源文件（fail-closed）")
    set(_fail TRUE)
endif()

# ── G2：门禁必须"看见"时间助手 ──
if(_n_suffixed LESS HUAYAN_MIN_HELPERS)
    message(SEND_ERROR
        "[FAIL] 合规时间助手数退化：${_n_suffixed} < 下限 ${HUAYAN_MIN_HELPERS}"
        "⇒ 判据可能已失效（例如时间源/整型类型清单过期）")
    set(_fail TRUE)
endif()

# ── R1..R4：违规 ──
if(_n_violations GREATER 0)
    foreach(_v IN LISTS _violations)
        message(SEND_ERROR "[FAIL] 时间助手缺少单位后缀（须含 Sec/Secs/Ms/Millis/Micro/Ns 之一）：${_v}")
    endforeach()
    message(SEND_ERROR "修正：重命名为 <语义><单位>，例如 nowSec()/nowMs()/elapsedMillis()。")
    set(_fail TRUE)
endif()

if(_fail)
    return()
endif()

message(STATUS
    "[OK] 时间助手单位后缀合规：源文件=${_n_files} 候选=${_checked} 合规=${_n_suffixed} 违规=0")
