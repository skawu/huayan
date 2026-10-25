# #2825 ④：QML 模块 URI 命名收敛门禁（防回流）。
#
# 背景：退役前缀 `Huayan.SCADA` 曾是仓内**唯一**带 `SCADA` 前缀的 QML 模块 URI，且机械取证显示
# 它**注册 4 处、仓内消费者 0 处**（死 URI）。经 Owner 裁定（D23=C / D24）收敛为
# **`Huayan.TagService`**，与既有 `Huayan.<域>` 惯例（`Huayan.DesignSystem` / `Huayan.Online` /
# `Huayan.Shared.Components.*`）一致。本门禁防止旧名回流。
#
# 判定规则：
#   1. **扫描非空**：扫描到的文件数必须 ≥ 门槛，否则 FAIL（禁止"空扫描即通过"的假绿，见 #2719）；
#   2. **负向**：`apps/**` 与 `src/**` 的源内不得再出现字符串 `Huayan.SCADA`（`//` 行注释尾剥离后判定；
#      已知局限：C 块注释不剥离，与 `test_no_false_green.cmake` 一致）；
#   3. **正向**：Designer 与 Runtime 两个入口必须"保留 canonical TagService 的收敛意图与消费接线"，
#      满足**任一**信号即合规（防止"仅删旧名、忘记新名"造成能力静默消失）：
#        (a) 注册了 `qmlRegisterType<...>("Huayan.TagService")`（未来若改用 QML 类型注册仍认）；
#        (b) 源内出现字符串 `Huayan.TagService`（收敛意图保留，如 #2825 收敛注释）；
#        (c) 通过 `setContextProperty("tagManager", ...)` 将 ITagService 暴露给 QML（当前真实接线）。
#      注：架构实情（designer/runtime main.cpp 注释与设计）TagService 经上下文属性 `tagManager`
#      消费 ITagService，**不**注册为 QML 模块类型，故正向判定以"引用/接线"为准，而非强制 QML 类型注册。
#
# 用法：cmake -DHUAYAN_ROOT=<仓库根> -P test_qml_module_uri.cmake

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "HUAYAN_ROOT 未定义（应为仓库根）")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" REALPATH)

set(_legacy "Huayan.SCADA")
set(_canonical "Huayan.TagService")

# ── 收集扫描面（apps/** 与 src/** 的 C/C++/QML/CMake 源）─────────────────────
set(_sources "")
foreach(_root IN ITEMS "tests" "apps" "src")
    if(IS_DIRECTORY "${HUAYAN_ROOT}/${_root}")
        file(GLOB_RECURSE _hit
            "${HUAYAN_ROOT}/${_root}/*.c"   "${HUAYAN_ROOT}/${_root}/*.cc"
            "${HUAYAN_ROOT}/${_root}/*.cpp" "${HUAYAN_ROOT}/${_root}/*.cxx"
            "${HUAYAN_ROOT}/${_root}/*.h"   "${HUAYAN_ROOT}/${_root}/*.hpp"
            "${HUAYAN_ROOT}/${_root}/*.qml" "${HUAYAN_ROOT}/${_root}/*.cmake"
            "${HUAYAN_ROOT}/${_root}/*.txt")
        list(APPEND _sources ${_hit})
    endif()
endforeach()
list(LENGTH _sources _scanned)
if(_scanned LESS 200)
    message(FATAL_ERROR
        "[FAIL] 扫描面过小（${_scanned} 个文件）——扫描范围错误，不把'空扫描'当成通过")
endif()

# ── 负向：旧 URI 不得回流 ────────────────────────────────────────────────────
set(_violations "")
foreach(_file IN LISTS _sources)
    file(RELATIVE_PATH _rel "${HUAYAN_ROOT}" "${_file}")
    string(REPLACE "\\" "/" _rel "${_rel}")
    file(STRINGS "${_file}" _lines)
    foreach(_line IN LISTS _lines)
        string(REGEX REPLACE "//.*$" "" _code "${_line}")
        string(FIND "${_code}" "${_legacy}" _pos)
        if(NOT _pos EQUAL -1)
            list(APPEND _violations "${_rel}: ${_line}")
        endif()
    endforeach()
endforeach()

# ── 正向：两个入口都必须保留 canonical TagService 的收敛意图与消费接线 ──────────
# 架构对齐：TagService 经 `setContextProperty("tagManager", <ITagService>)` 暴露给 QML，
# 不注册为 QML 模块类型。故每入口满足任一信号即合规：(a) qmlRegisterType 注册；
# (b) 出现 canonical 字符串；(c) `setContextProperty("tagManager"` 接线。
set(_missing "")
foreach(_entry IN ITEMS "apps/designer/src/main.cpp" "apps/runtime/src/main.cpp")
    set(_path "${HUAYAN_ROOT}/${_entry}")
    if(NOT EXISTS "${_path}")
        list(APPEND _missing "${_entry}（文件缺失）")
        continue()
    endif()
    file(READ "${_path}" _entry_text)
    set(_ok FALSE)
    # (a) 未来形态：QML 类型注册
    string(REGEX MATCHALL "qmlRegisterType<[^>]+>\\(\"${_canonical}\"" _regs "${_entry_text}")
    list(LENGTH _regs _n)
    if(_n GREATER 0)
        set(_ok TRUE)
    endif()
    # (b) 收敛意图：canonical 字符串出现
    if(NOT _ok)
        string(FIND "${_entry_text}" "${_canonical}" _pos)
        if(NOT _pos EQUAL -1)
            set(_ok TRUE)
        endif()
    endif()
    # (c) 当前真实接线：tagManager 上下文属性
    if(NOT _ok)
        string(REGEX MATCHALL "setContextProperty\\(\"tagManager\"" _ctx "${_entry_text}")
        list(LENGTH _ctx _c)
        if(_c GREATER 0)
            set(_ok TRUE)
        endif()
    endif()
    if(NOT _ok)
        list(APPEND _missing
            "${_entry}（未引用/未接线 canonical TagService：无 qmlRegisterType(\"${_canonical}\")、无字符串 \"${_canonical}\"、无 setContextProperty(\"tagManager\")）")
    endif()
endforeach()

if(_violations OR _missing)
    set(_msg "")
    foreach(_v IN LISTS _violations)
        string(APPEND _msg "\n  - 旧 URI 回流：${_v}")
    endforeach()
    foreach(_m IN LISTS _missing)
        string(APPEND _msg "\n  - 规范化注册缺失：${_m}")
    endforeach()
    message(FATAL_ERROR
        "[FAIL] QML 模块 URI 命名收敛门禁未通过（扫描 ${_scanned} 文件）：${_msg}\n"
        "       处置口径见 #2825 ④（旧名 Huayan.SCADA 已收敛为 Huayan.TagService）。")
endif()

message(STATUS "[OK] QML 模块 URI 门禁：扫描 ${_scanned} 文件；旧 URI 0 处；"
               "Designer/Runtime 均引用/接线 ${_canonical}（qmlRegisterType 或字符串或 setContextProperty(\"tagManager\")）")
