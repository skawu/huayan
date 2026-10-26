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
#   3. **正向**：Designer 与 Runtime 两个入口**各自**必须暴露规范化 `Huayan.TagService`
#      能力——入口内 ≥2 处 `qmlRegisterType<...>("Huayan.TagService")`，或经
#      `setContextProperty("tagManager", <ITagService>)` 暴露（#1020 收敛后 canonical
#      单一实现 TagServiceAdapter 非默认构造、不注册模块 URI，改由上下文属性暴露；
#      两种机制皆无才判缺失，防能力静默消失）。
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

# ── 正向：两个入口都必须暴露规范化 TagService 能力（qmlRegisterType 或 tagManager）──
set(_missing "")
foreach(_entry IN ITEMS "apps/designer/src/main.cpp" "apps/runtime/src/main.cpp")
    set(_path "${HUAYAN_ROOT}/${_entry}")
    if(NOT EXISTS "${_path}")
        list(APPEND _missing "${_entry}（文件缺失）")
        continue()
    endif()
    file(READ "${_path}" _entry_text)
    string(REGEX MATCHALL "qmlRegisterType<[^>]+>\\(\"${_canonical}\"" _regs "${_entry_text}")
    list(LENGTH _regs _n)
    # #1020：canonical TagServiceAdapter 非默认构造、无法 qmlRegisterType；能力改经
    # 上下文属性 "tagManager"（ITagService*）暴露。两者皆无才判缺失。
    string(REGEX MATCH "setContextProperty\\(\"tagManager\"" _ctx "${_entry_text}")
    if(_n LESS 2 AND _ctx STREQUAL "")
        list(APPEND _missing
            "${_entry}（既无 qmlRegisterType \"${_canonical}\" ≥2（命中 ${_n}），也无 setContextProperty(\"tagManager\")）")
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
               "Designer/Runtime 均暴露 ${_canonical}（qmlRegisterType 或 tagManager 上下文属性）")
