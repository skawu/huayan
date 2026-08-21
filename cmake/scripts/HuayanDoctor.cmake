# HuayanDoctor.cmake — 环境与工具链体检（CMake Script Mode）
#
# 默认开发环境以 Qt SDK Root 为 Development Kit 工具分发锚点；CMake/Ninja
# 优先复用 Qt SDK Tools，系统工具保持 fallback。编译器仍按平台原生来源选择：
# Linux GCC / Windows MSVC / Qt SDK 配套 MinGW。全程不联网、不安装工具。

include_guard(GLOBAL)

set(HUAYAN_REQUIRED_QT_VERSION "6.8.3")
set(HUAYAN_MINIMUM_CMAKE_VERSION "3.22")

include("${CMAKE_CURRENT_LIST_DIR}/HuayanDevelopmentKit.cmake")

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

# ── Qt Kit 发现 ─────────────────────────────────────────────────────────────
#
# huayan_find_qt(<prefix-hint> <out-prefix> <out-version> <out-mkspec> <out-sdk-root>)
# 任一未找到时输出空串。Qt SDK Root 从真实 QT_INSTALL_PREFIX 反推，不把 /opt/Qt
# 或 C:/Qt 当作唯一位置；常见目录仅作为最后的 discovery seed。
function(huayan_find_qt _hint _o_prefix _o_version _o_mkspec _o_sdk_root)
    set(${_o_prefix} "" PARENT_SCOPE)
    set(${_o_version} "" PARENT_SCOPE)
    set(${_o_mkspec} "" PARENT_SCOPE)
    set(${_o_sdk_root} "" PARENT_SCOPE)

    # 候选前缀：显式提示 > QTDIR > Qt6_DIR 反推 > CMAKE_PREFIX_PATH > 常见安装位置。
    set(_hints)
    if(NOT _hint STREQUAL "")
        list(APPEND _hints "${_hint}")
    endif()
    if(DEFINED ENV{QTDIR} AND NOT "$ENV{QTDIR}" STREQUAL "")
        list(APPEND _hints "$ENV{QTDIR}")
    endif()
    if(DEFINED ENV{Qt6_DIR} AND NOT "$ENV{Qt6_DIR}" STREQUAL "")
        get_filename_component(_qt6_kit "$ENV{Qt6_DIR}/../../.." ABSOLUTE)
        list(APPEND _hints "${_qt6_kit}")
    endif()
    if(DEFINED ENV{CMAKE_PREFIX_PATH} AND NOT "$ENV{CMAKE_PREFIX_PATH}" STREQUAL "")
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
    list(REMOVE_DUPLICATES _hints)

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

    huayan_qt_sdk_root_from_prefix("${_prefix}" _sdk_root)

    set(${_o_prefix} "${_prefix}" PARENT_SCOPE)
    set(${_o_version} "${_ver}" PARENT_SCOPE)
    set(${_o_mkspec} "${_spec}" PARENT_SCOPE)
    set(${_o_sdk_root} "${_sdk_root}" PARENT_SCOPE)
endfunction()

# ── Qt ABI 与平台匹配性 ─────────────────────────────────────────────────────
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

    # 先发现 Qt Kit / SDK Root，因为 Ninja 的默认来源依赖 SDK Root。
    set(_qt_usage "${HUAYAN_SCOPE_QT_USAGE_${HUAYAN_SCOPE}}")
    set(_hint "")
    if(DEFINED HUAYAN_QT_PREFIX AND NOT HUAYAN_QT_PREFIX STREQUAL "")
        set(_hint "${HUAYAN_QT_PREFIX}")
    endif()
    huayan_find_qt("${_hint}" _qt_prefix _qt_version _qt_mkspec _qt_sdk_root)

    # build.cmd 可在 CMake 启动前已从 Qt SDK Tools 找到工具；当 Qt 本身在当前
    # Scope 被禁止或 qmake 未发现时，保留 bootstrap root 作为工具来源事实。
    if(_qt_sdk_root STREQUAL "" AND DEFINED HUAYAN_QT_SDK_ROOT_HINT
       AND NOT HUAYAN_QT_SDK_ROOT_HINT STREQUAL "")
        set(_qt_sdk_root "${HUAYAN_QT_SDK_ROOT_HINT}")
    endif()

    if(NOT _qt_sdk_root STREQUAL "")
        _hy_check("Qt SDK Root" TRUE "${_qt_sdk_root}")
    endif()

    # 1. CMake：当前 CMAKE_COMMAND 就是 build.cmd 选中的 bootstrap CMake。
    set(_cmake_source "")
    if(DEFINED HUAYAN_CMAKE_SOURCE AND NOT HUAYAN_CMAKE_SOURCE STREQUAL "")
        set(_cmake_source "${HUAYAN_CMAKE_SOURCE}")
    else()
        huayan_tool_is_from_qt_sdk("${CMAKE_COMMAND}" "${_qt_sdk_root}" _cmake_from_sdk)
        if(_cmake_from_sdk)
            set(_cmake_source "Qt SDK")
        else()
            set(_cmake_source "PATH/System")
        endif()
    endif()
    if(CMAKE_VERSION VERSION_GREATER_EQUAL "${HUAYAN_MINIMUM_CMAKE_VERSION}")
        _hy_check("CMake" TRUE "${CMAKE_VERSION} (${CMAKE_COMMAND}; source=${_cmake_source})")
    else()
        _hy_check("CMake" FALSE
                  "${CMAKE_VERSION} 低于要求的 ${HUAYAN_MINIMUM_CMAKE_VERSION} (${CMAKE_COMMAND}; source=${_cmake_source})")
    endif()

    # 2. 编译器：Linux/MSVC 保持 native host 来源；MinGW 由调用环境/Qt Kit 提供。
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

    # 3. Qt（是否必需由 Scope 的 qtUsage 决定）。
    if(_qt_usage STREQUAL "forbidden")
        if(_qt_version STREQUAL "")
            _hy_check("Qt" TRUE "Scope '${HUAYAN_SCOPE}' 不链接 Qt，跳过 Qt Library 检查")
        else()
            _hy_check("Qt" TRUE
                      "Scope '${HUAYAN_SCOPE}' 不链接 Qt（SDK 存在 ${_qt_version}，仅可复用通用 Tools）")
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

    # 4. Ninja：显式覆盖 > build.cmd 已解析的 Qt SDK Ninja > Qt SDK candidate > PATH。
    set(_ninja "")
    set(_ninja_source "")
    if(DEFINED HUAYAN_NINJA_PATH_HINT AND NOT HUAYAN_NINJA_PATH_HINT STREQUAL ""
       AND EXISTS "${HUAYAN_NINJA_PATH_HINT}")
        set(_ninja "${HUAYAN_NINJA_PATH_HINT}")
        if(DEFINED HUAYAN_NINJA_SOURCE AND NOT HUAYAN_NINJA_SOURCE STREQUAL "")
            set(_ninja_source "${HUAYAN_NINJA_SOURCE}")
        endif()
    endif()

    if(_ninja STREQUAL "")
        huayan_qt_sdk_ninja_candidate("${_qt_sdk_root}" _sdk_ninja)
        if(NOT _sdk_ninja STREQUAL "")
            set(_ninja "${_sdk_ninja}")
            set(_ninja_source "Qt SDK")
        endif()
    endif()

    if(_ninja STREQUAL "")
        unset(_hy_ninja CACHE)
        find_program(_hy_ninja NAMES ninja ninja-build NO_CACHE)
        if(_hy_ninja)
            set(_ninja "${_hy_ninja}")
            set(_ninja_source "PATH/System")
        endif()
    endif()

    if(NOT _ninja STREQUAL "")
        execute_process(COMMAND "${_ninja}" --version
                        OUTPUT_VARIABLE _nv ERROR_VARIABLE _ne RESULT_VARIABLE _nrc
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_STRIP_TRAILING_WHITESPACE)
        if(_nrc EQUAL 0)
            if(_ninja_source STREQUAL "")
                huayan_tool_is_from_qt_sdk("${_ninja}" "${_qt_sdk_root}" _ninja_from_sdk)
                if(_ninja_from_sdk)
                    set(_ninja_source "Qt SDK")
                else()
                    set(_ninja_source "PATH/System")
                endif()
            endif()
            _hy_check("Ninja" TRUE "${_nv} (${_ninja}; source=${_ninja_source})")
        else()
            _hy_check("Ninja" FALSE "候选不可执行：${_ninja} (${_ne})")
        endif()
    else()
        _hy_check("Ninja" FALSE
                  "未找到 Ninja；Qt SDK Tools/Ninja 与 PATH/System 均无可用候选")
    endif()

    # 5. Git（缺失只影响报告中的版本信息，非致命）。
    unset(_git CACHE)
    find_program(_git NAMES git NO_CACHE)
    if(_git)
        _hy_check("Git" TRUE "${_git}")
    else()
        _hy_note("Git" "未找到 git，构建报告将缺少提交信息")
    endif()

    # 6. ccache（可选加速）。
    unset(_ccache CACHE)
    find_program(_ccache NAMES ccache NO_CACHE)
    if(_ccache)
        _hy_check("ccache" TRUE "${_ccache}")
    else()
        _hy_note("ccache" "未安装，编译不会使用缓存加速（不影响正确性）")
    endif()

    # 7. CMakePresets 与目标 preset。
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

    # 8. 依赖检出（体检只看存在性；提交漂移由 dependency 阶段 STRICT 校验）。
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
