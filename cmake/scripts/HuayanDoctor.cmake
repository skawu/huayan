# HuayanDoctor.cmake — 环境与工具链体检（CMake Script Mode）
#
# 替代旧 Python 编排器的 qt_kit.py / compiler.py / cmake_discovery.py / ninja.py
# 以及 orchestrator._doctor_checks。全部检查基于 CMake 原生 find_program 与
# Qt 官方 qmake/qtpaths 查询，不扫描注册表、不调用 vswhere、不联网。

include_guard(GLOBAL)

set(HUAYAN_REQUIRED_QT_VERSION "6.8.3")
set(HUAYAN_MINIMUM_CMAKE_VERSION "3.22")

# ── 内部：记录一条检查结果 ──────────────────────────────────────────────────
macro(_hy_check _name _ok _detail)
    if(${_ok})
        list(APPEND _hy_lines "  [ OK ] ${_name}: ${_detail}")
    else()
        list(APPEND _hy_lines "  [FAIL] ${_name}: ${_detail}")
        set(_hy_ok FALSE)
    endif()
endmacro()

macro(_hy_note _name _detail)
    list(APPEND _hy_lines "  [WARN] ${_name}: ${_detail}")
endmacro()

# ── Qt Kit 发现（替代 qt_kit.discover_kit / select_qt_kit）─────────────────
#
# huayan_find_qt(<prefix-hint> <out-prefix> <out-version> <out-mkspec>)
# 任一未找到时输出空串。
function(huayan_find_qt _hint _o_prefix _o_version _o_mkspec)
    set(${_o_prefix} "" PARENT_SCOPE)
    set(${_o_version} "" PARENT_SCOPE)
    set(${_o_mkspec} "" PARENT_SCOPE)

    # 候选前缀：显式提示 > QTDIR > CMAKE_PREFIX_PATH > 常见安装位置
    set(_hints)
    if(NOT _hint STREQUAL "")
        list(APPEND _hints "${_hint}")
    endif()
    if(DEFINED ENV{QTDIR})
        list(APPEND _hints "$ENV{QTDIR}")
    endif()
    if(DEFINED ENV{CMAKE_PREFIX_PATH})
        list(APPEND _hints "$ENV{CMAKE_PREFIX_PATH}")
    endif()
    if(CMAKE_HOST_WIN32)
        list(APPEND _hints
             "C:/Qt/${HUAYAN_REQUIRED_QT_VERSION}/msvc2022_64"
             "C:/Qt/${HUAYAN_REQUIRED_QT_VERSION}/mingw_64")
    else()
        list(APPEND _hints
             "/opt/Qt/${HUAYAN_REQUIRED_QT_VERSION}/gcc_64"
             "$ENV{HOME}/Qt/${HUAYAN_REQUIRED_QT_VERSION}/gcc_64")
    endif()

    set(_bin_hints)
    foreach(_h IN LISTS _hints)
        if(NOT _h STREQUAL "")
            list(APPEND _bin_hints "${_h}/bin")
        endif()
    endforeach()

    unset(_hy_qmake CACHE)
    find_program(_hy_qmake
        NAMES qmake6 qmake
        HINTS ${_bin_hints}
        NO_CACHE)
    if(NOT _hy_qmake)
        return()
    endif()

    execute_process(COMMAND "${_hy_qmake}" -query QT_VERSION
                    OUTPUT_VARIABLE _ver RESULT_VARIABLE _rc
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT _rc EQUAL 0)
        return()
    endif()

    execute_process(COMMAND "${_hy_qmake}" -query QT_INSTALL_PREFIX
                    OUTPUT_VARIABLE _prefix
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND "${_hy_qmake}" -query QMAKE_XSPEC
                    OUTPUT_VARIABLE _spec
                    OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

    set(${_o_prefix} "${_prefix}" PARENT_SCOPE)
    set(${_o_version} "${_ver}" PARENT_SCOPE)
    set(${_o_mkspec} "${_spec}" PARENT_SCOPE)
endfunction()

# ── Qt ABI 与平台匹配性（替代 kitPolicy）────────────────────────────────────
function(huayan_qt_abi_matches _mkspec _platform _out)
    set(${_out} TRUE PARENT_SCOPE)
    if(_mkspec STREQUAL "")
        return()
    endif()
    if(_platform STREQUAL "win-msvc" AND NOT _mkspec MATCHES "msvc")
        set(${_out} FALSE PARENT_SCOPE)
    elseif(_platform STREQUAL "win-mingw" AND NOT _mkspec MATCHES "g\\+\\+|mingw")
        set(${_out} FALSE PARENT_SCOPE)
    elseif(_platform STREQUAL "linux-gcc" AND NOT _mkspec MATCHES "linux")
        set(${_out} FALSE PARENT_SCOPE)
    endif()
endfunction()

# ── 主入口 ──────────────────────────────────────────────────────────────────
#
# huayan_doctor_run(<out-ok-var> [QUIET])
#   QUIET 时仅在失败后由调用方展开输出。
function(huayan_doctor_run _out_ok)
    set(_hy_ok TRUE)
    set(_hy_lines)

    set(_quiet FALSE)
    if("QUIET" IN_LIST ARGN)
        set(_quiet TRUE)
    endif()

    # 1. CMake
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "${HUAYAN_MINIMUM_CMAKE_VERSION}")
        _hy_check("CMake" TRUE "${CMAKE_VERSION} (${CMAKE_COMMAND})")
    else()
        _hy_check("CMake" FALSE
                  "${CMAKE_VERSION} 低于要求的 ${HUAYAN_MINIMUM_CMAKE_VERSION}")
    endif()

    # 2. Ninja
    unset(_ninja CACHE)
    find_program(_ninja NAMES ninja ninja-build NO_CACHE)
    if(_ninja)
        execute_process(COMMAND "${_ninja}" --version
                        OUTPUT_VARIABLE _nv OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        _hy_check("Ninja" TRUE "${_nv} (${_ninja})")
    else()
        _hy_check("Ninja" FALSE "未找到 ninja，请安装后加入 PATH")
    endif()

    # 3. 编译器
    if(HUAYAN_PLATFORM STREQUAL "win-msvc")
        unset(_cl CACHE)
        find_program(_cl NAMES cl NO_CACHE)
        if(_cl)
            _hy_check("编译器 MSVC" TRUE "${_cl}")
        else()
            _hy_check("编译器 MSVC" FALSE
                      "未找到 cl.exe。请在 “x64 Native Tools Command Prompt for VS 2022” 中运行本命令")
        endif()
    else()
        unset(_cxx CACHE)
        find_program(_cxx NAMES g++ NO_CACHE)
        if(_cxx)
            execute_process(COMMAND "${_cxx}" -dumpversion
                            OUTPUT_VARIABLE _gv OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            _hy_check("编译器 GCC" TRUE "${_gv} (${_cxx})")
        else()
            _hy_check("编译器 GCC" FALSE "未找到 g++")
        endif()
    endif()

    # 4. Qt（是否必需由 Scope 的 qtUsage 决定）
    set(_qt_usage "${HUAYAN_SCOPE_QT_USAGE_${HUAYAN_SCOPE}}")
    set(_hint "")
    if(DEFINED HUAYAN_QT_PREFIX)
        set(_hint "${HUAYAN_QT_PREFIX}")
    endif()
    huayan_find_qt("${_hint}" _qt_prefix _qt_version _qt_mkspec)

    if(_qt_usage STREQUAL "forbidden")
        if(_qt_version STREQUAL "")
            _hy_check("Qt" TRUE "Scope '${HUAYAN_SCOPE}' 不使用 Qt，跳过")
        else()
            _hy_check("Qt" TRUE
                      "Scope '${HUAYAN_SCOPE}' 不使用 Qt（宿主存在 ${_qt_version}，构建时忽略）")
        endif()
    elseif(_qt_version STREQUAL "")
        _hy_check("Qt" FALSE
                  "未找到 Qt ${HUAYAN_REQUIRED_QT_VERSION}。请设置 QTDIR 或使用 --qt-prefix <路径>")
    elseif(NOT _qt_version VERSION_EQUAL "${HUAYAN_REQUIRED_QT_VERSION}")
        _hy_check("Qt" FALSE
                  "找到 ${_qt_version}（${_qt_prefix}），但要求 ${HUAYAN_REQUIRED_QT_VERSION}")
    else()
        _hy_check("Qt" TRUE "${_qt_version} (${_qt_prefix})")

        huayan_qt_abi_matches("${_qt_mkspec}" "${HUAYAN_PLATFORM}" _abi_ok)
        if(_abi_ok)
            _hy_check("Qt ABI" TRUE "${_qt_mkspec} 与平台 ${HUAYAN_PLATFORM} 匹配")
        else()
            _hy_check("Qt ABI" FALSE
                      "Qt mkspec '${_qt_mkspec}' 与平台 ${HUAYAN_PLATFORM} 不匹配，请改用对应 ABI 的 Qt Kit")
        endif()
    endif()

    # 5. Git（缺失只影响报告中的版本信息，非致命）
    unset(_git CACHE)
    find_program(_git NAMES git NO_CACHE)
    if(_git)
        _hy_check("Git" TRUE "${_git}")
    else()
        _hy_note("Git" "未找到 git，构建报告将缺少提交信息")
    endif()

    # 6. ccache（可选加速）
    unset(_ccache CACHE)
    find_program(_ccache NAMES ccache NO_CACHE)
    if(_ccache)
        _hy_check("ccache" TRUE "${_ccache}")
    else()
        _hy_note("ccache" "未安装，编译不会使用缓存加速（不影响正确性）")
    endif()

    # 7. CMakePresets 与目标 preset
    set(_presets "${HUAYAN_ROOT}/CMakePresets.json")
    if(NOT EXISTS "${_presets}")
        _hy_check("CMakePresets" FALSE "缺少 ${_presets}")
    else()
        file(READ "${_presets}" _pj)
        if(_pj MATCHES "\"${HUAYAN_PRESET}\"")
            _hy_check("CMakePresets" TRUE "包含 preset '${HUAYAN_PRESET}'")
        else()
            _hy_check("CMakePresets" FALSE
                      "未定义 preset '${HUAYAN_PRESET}'，请检查 --platform/--config/--scope 组合")
        endif()
    endif()

    # 8. 依赖检出（体检只看存在性；提交漂移由 dependency 阶段的 STRICT 校验负责，
    #    见 cmake/scripts/HuayanScriptUtils.cmake。QUIET 避免与该阶段重复刷屏。）
    huayan_check_dependencies("${HUAYAN_SCOPE}" _dep_ok QUIET)
    if(_dep_ok)
        _hy_check("依赖锁" TRUE "当前 Scope 所需 submodule 已检出")
    else()
        _hy_check("依赖锁" FALSE "请执行 git submodule update --init --recursive")
    endif()

    # ── 输出 ────────────────────────────────────────────────────────────────
    if(NOT _quiet OR NOT _hy_ok)
        message(NOTICE "")
        message(NOTICE "---- 环境体检 ----")
        foreach(_line IN LISTS _hy_lines)
            message(NOTICE "${_line}")
        endforeach()
    endif()

    set(${_out_ok} "${_hy_ok}" PARENT_SCOPE)
endfunction()
