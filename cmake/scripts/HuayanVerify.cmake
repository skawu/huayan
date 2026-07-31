# HuayanVerify.cmake — 源码树静态门禁（CMake Script Mode）
#
# 替代旧 Python 编排器的 boundary.py。
#
# 两种用法：
#   1. 由 HuayanBuild.cmake include，调用其中的函数；
#   2. 由 CTest 以独立进程运行，注册为 `boundary` 标签用例：
#        cmake -DHUAYAN_ROOT=<repo> -DHUAYAN_VERIFY_MODE=boundary \
#              -P cmake/scripts/HuayanVerify.cmake
#
# 关于文本编码检查（旧 orchestrator._check_text_encoding）：
# 旧编排器只是 subprocess 调用 tools/ai-governance/check_text_encoding.py，
# 该脚本是**文档治理**资产（检测乱码 / U+FFFD / 平假名残留 / CJK 语境孤立问号），
# 不属于构建体系能力，且不在本次删除范围（tools/build/** 之外）。其规则依赖
# Unicode 字符类正则，CMake 的 string(REGEX) 按字节匹配、无法等价表达，强行改写
# 只会产生一份低保真且与治理侧发散的第二实现。因此该门禁归位到文档治理 / CI
# （tools/ai-governance/check_pr_writeback.py 已将其列为 PR 必跑命令），
# 构建链不再重复调用，也就不再因此在 build.cmd 中引入 Python 依赖。
#
# 硬规则：标准 C++ 目标不得直接或间接依赖 Qt。规则数据源为
# tools/architecture/boundaries.json（与旧 Python 门禁完全一致）。

include_guard(GLOBAL)

# 复用报告侧的 JSON 转义与 UTC 时间戳工具，避免出现第二份实现。
if(NOT COMMAND huayan_json_escape)
    include("${CMAKE_CURRENT_LIST_DIR}/HuayanReport.cmake")
endif()

# 设计上自带 Qt 的库目标：仅允许出现在 qt_legacy_exceptions 目录内。
set(HUAYAN_QT_BEARING_TARGETS
    HuayanShared
    HuayanI18n
    huayan_iec61499_model
    huayan_rustfs_interface)

# ── 工具：按行读取文件（保留行内分号）──────────────────────────────────────
function(_huayan_read_lines _path _out)
    file(READ "${_path}" _content)
    string(REPLACE ";" "\\;" _content "${_content}")
    string(REPLACE "\r\n" "\n" _content "${_content}")
    string(REPLACE "\n" ";" _content "${_content}")
    set(${_out} "${_content}" PARENT_SCOPE)
endfunction()

# ── 工具：判断相对路径是否位于某根目录之下 ─────────────────────────────────
function(_huayan_path_under _rel _root _out)
    if(_rel STREQUAL "${_root}" OR _rel MATCHES "^${_root}/")
        set(${_out} TRUE PARENT_SCOPE)
    else()
        set(${_out} FALSE PARENT_SCOPE)
    endif()
endfunction()

# ── 读取边界规则 ────────────────────────────────────────────────────────────
function(huayan_load_boundaries _root _o_forbidden _o_exceptions)
    set(_file "${_root}/tools/architecture/boundaries.json")
    if(NOT EXISTS "${_file}")
        # 与旧 boundary.load_boundaries 的默认值保持一致。
        set(${_o_forbidden}
            "services;src/foundation;src/domain;src/application;src/runtime;src/gateways;src/protocols;src/storage;src/infrastructure;src/adapters;src/platform;src/model;src/messaging;src/tags;src/binding"
            PARENT_SCOPE)
        set(${_o_exceptions}
            "src/common;src/iec61499;src/storage/rustfs;apps/common/i18n"
            PARENT_SCOPE)
        return()
    endif()

    file(READ "${_file}" _json)

    set(_forbidden)
    string(JSON _n ERROR_VARIABLE _e LENGTH "${_json}" qt_forbidden_roots)
    if(NOT _e AND _n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _v GET "${_json}" qt_forbidden_roots ${_i})
            list(APPEND _forbidden "${_v}")
        endforeach()
    endif()

    set(_exceptions)
    string(JSON _n2 ERROR_VARIABLE _e2 LENGTH "${_json}" qt_legacy_exceptions)
    if(NOT _e2 AND _n2 GREATER 0)
        math(EXPR _last2 "${_n2} - 1")
        foreach(_i RANGE ${_last2})
            string(JSON _v GET "${_json}" qt_legacy_exceptions ${_i})
            list(APPEND _exceptions "${_v}")
        endforeach()
    endif()

    set(${_o_forbidden} "${_forbidden}" PARENT_SCOPE)
    set(${_o_exceptions} "${_exceptions}" PARENT_SCOPE)
endfunction()

# ── 记录一条违规 ────────────────────────────────────────────────────────────
#
# 用 macro 而非 function：需要就地追加到调用者作用域的 _violations / _json_items。
# 人读串与 JSON 记录在同一处产生，避免两边字段漂移。
macro(_huayan_boundary_record _p _l _rule _detail)
    # 违规行本身可能含分号（CMake 语法），入 list 前先转义，避免被拆成多条。
    string(REPLACE ";" "\\;" _hr_detail "${_detail}")
    list(APPEND _violations "${_p}:${_l}: ${_rule}: ${_hr_detail}")

    huayan_json_escape("${_p}" _hr_p)
    huayan_json_escape("${_rule}" _hr_r)
    huayan_json_escape("${_detail}" _hr_d)
    set(_hr_obj
        "    { \"path\": \"${_hr_p}\", \"line\": ${_l}, \"rule\": \"${_hr_r}\", \"detail\": \"${_hr_d}\" }")
    if(_json_items STREQUAL "")
        set(_json_items "${_hr_obj}")
    else()
        set(_json_items "${_json_items},\n${_hr_obj}")
    endif()
endmacro()

# ── Qt / 标准 C++ 边界扫描 ──────────────────────────────────────────────────
#
# huayan_boundary_scan(<repo-root> <out-ok> [<out-violations>])
#
# 扫描结果同时写入 GLOBAL 属性，供 huayan_write_boundary_report 落盘：
#   HUAYAN_BOUNDARY_OK / HUAYAN_BOUNDARY_SCANNED / HUAYAN_BOUNDARY_ITEMS
function(huayan_boundary_scan _root _out_ok)
    huayan_load_boundaries("${_root}" _forbidden _exceptions)

    file(GLOB_RECURSE _cmake_files
         RELATIVE "${_root}"
         "${_root}/CMakeLists.txt"
         "${_root}/*/CMakeLists.txt"
         "${_root}/**/CMakeLists.txt"
         "${_root}/*.cmake"
         "${_root}/**/*.cmake")

    set(_violations)
    set(_json_items "")
    set(_scanned 0)

    foreach(_rel IN LISTS _cmake_files)
        if(_rel MATCHES "^(\\.git|build|dependence)/")
            continue()
        endif()

        # 例外目录优先于禁止目录
        set(_skip FALSE)
        foreach(_ex IN LISTS _exceptions)
            _huayan_path_under("${_rel}" "${_ex}" _under)
            if(_under)
                set(_skip TRUE)
                break()
            endif()
        endforeach()
        if(_skip)
            continue()
        endif()

        set(_in_forbidden FALSE)
        foreach(_fr IN LISTS _forbidden)
            _huayan_path_under("${_rel}" "${_fr}" _under)
            if(_under)
                set(_in_forbidden TRUE)
                break()
            endif()
        endforeach()
        if(NOT _in_forbidden)
            continue()
        endif()

        math(EXPR _scanned "${_scanned} + 1")
        _huayan_read_lines("${_root}/${_rel}" _lines)

        set(_lineno 0)
        foreach(_line IN LISTS _lines)
            math(EXPR _lineno "${_lineno} + 1")
            string(TOLOWER "${_line}" _low)

            # 1. 禁止目录内链接 Qt 目标或自带 Qt 的库目标
            if(_low MATCHES "target_link_libraries[ \t]*\\(")
                set(_bad FALSE)
                if(_line MATCHES "Qt[56]::[A-Za-z0-9_]+")
                    set(_bad TRUE)
                else()
                    foreach(_t IN LISTS HUAYAN_QT_BEARING_TARGETS)
                        if(_line MATCHES "${_t}")
                            set(_bad TRUE)
                            break()
                        endif()
                    endforeach()
                endif()
                if(_bad)
                    string(STRIP "${_line}" _s)
                    _huayan_boundary_record(
                        "${_rel}" "${_lineno}" "qt-link-in-forbidden-root" "${_s}")
                endif()
            endif()

            # 2. 禁止目录内启用 AUTOMOC / AUTOUIC / AUTORCC
            if(_low MATCHES "cmake_automoc|cmake_autouic|cmake_autorcc")
                string(STRIP "${_line}" _s)
                _huayan_boundary_record(
                    "${_rel}" "${_lineno}" "automoc-in-forbidden-root" "${_s}")
            endif()

            # 3. 禁止目录内 find_package(Qt...)
            if(_low MATCHES "find_package[ \t]*\\([ \t]*qt[56]")
                string(STRIP "${_line}" _s)
                _huayan_boundary_record(
                    "${_rel}" "${_lineno}" "find-qt-in-forbidden-root" "${_s}")
            endif()
        endforeach()
    endforeach()

    list(LENGTH _violations _nv)
    message(NOTICE "  边界扫描：已检查 ${_scanned} 个 CMake 文件，发现 ${_nv} 处违规。")

    if(_nv GREATER 0)
        foreach(_v IN LISTS _violations)
            message(NOTICE "  [VIOLATION] ${_v}")
        endforeach()
        set(_ok FALSE)
    else()
        set(_ok TRUE)
    endif()
    set(${_out_ok} ${_ok} PARENT_SCOPE)

    set_property(GLOBAL PROPERTY HUAYAN_BOUNDARY_OK "${_ok}")
    set_property(GLOBAL PROPERTY HUAYAN_BOUNDARY_SCANNED "${_scanned}")
    set_property(GLOBAL PROPERTY HUAYAN_BOUNDARY_ITEMS "${_json_items}")

    if(ARGC GREATER 2)
        set(${ARGV2} "${_violations}" PARENT_SCOPE)
    endif()
endfunction()

# ── 边界报告落盘 ────────────────────────────────────────────────────────────
#
# huayan_write_boundary_report(<out-path> [<scope>])
#
# 结构与旧 boundary.write_boundary_report 一一对应（schemaVersion / command /
# scope / ok / scanned / violations[{path,line,rule,detail}] / generatedAt），
# 通过或失败都会落盘：门禁失败时这份文件正是排障输入，不能只在成功时才有。
function(huayan_write_boundary_report _out_path)
    set(_scope "")
    if(ARGC GREATER 1)
        set(_scope "${ARGV1}")
    endif()

    get_property(_ok GLOBAL PROPERTY HUAYAN_BOUNDARY_OK)
    get_property(_scanned GLOBAL PROPERTY HUAYAN_BOUNDARY_SCANNED)
    get_property(_items GLOBAL PROPERTY HUAYAN_BOUNDARY_ITEMS)

    if(NOT DEFINED _scanned OR _scanned STREQUAL "")
        set(_scanned 0)
    endif()
    if(_ok)
        set(_ok_json "true")
    else()
        set(_ok_json "false")
    endif()

    if(_items STREQUAL "")
        set(_violations_json "[]")
    else()
        set(_violations_json "[\n${_items}\n  ]")
    endif()

    huayan_json_escape("${_scope}" _scope_e)
    huayan_now_iso(_ts)

    get_filename_component(_dir "${_out_path}" DIRECTORY)
    file(MAKE_DIRECTORY "${_dir}")
    file(WRITE "${_out_path}"
"{
  \"schemaVersion\": \"1.0\",
  \"command\": \"boundary\",
  \"scope\": \"${_scope_e}\",
  \"ok\": ${_ok_json},
  \"scanned\": ${_scanned},
  \"violations\": ${_violations_json},
  \"generatedAt\": \"${_ts}\"
}
")
endfunction()

# ── 独立运行入口（供 CTest 调用）────────────────────────────────────────────
if(DEFINED HUAYAN_VERIFY_MODE)
    if(NOT DEFINED HUAYAN_ROOT)
        message(FATAL_ERROR "[FAIL] 独立运行需提供 -DHUAYAN_ROOT=<仓库根目录>")
    endif()

    if(HUAYAN_VERIFY_MODE STREQUAL "boundary")
        huayan_boundary_scan("${HUAYAN_ROOT}" _ok)

        if(NOT DEFINED HUAYAN_BOUNDARY_REPORT)
            set(HUAYAN_BOUNDARY_REPORT "${HUAYAN_ROOT}/build/reports/boundary-report.json")
        endif()
        huayan_write_boundary_report("${HUAYAN_BOUNDARY_REPORT}" "${HUAYAN_SCOPE}")
        message(NOTICE "  边界报告：${HUAYAN_BOUNDARY_REPORT}")

        if(NOT _ok)
            message(FATAL_ERROR "[FAIL] Qt / 标准 C++ 边界门禁未通过。")
        endif()
        message(NOTICE "[ OK ] 边界门禁通过。")
    else()
        message(FATAL_ERROR "[FAIL] 未知 HUAYAN_VERIFY_MODE: ${HUAYAN_VERIFY_MODE}")
    endif()
endif()
