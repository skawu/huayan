# HuayanDoctor.cmake — 环境与工具链体检（CMake Script Mode）
#
# 默认开发环境以 Qt SDK Root 为 Development Kit 工具分发锚点；CMake/Ninja
# 优先复用 Qt SDK Tools，系统工具保持 fallback。编译器仍按平台原生来源选择：
# Linux GCC / Windows MSVC / Qt SDK 配套 MinGW。全程不联网、不安装工具。

include_guard(GLOBAL)

set(HUAYAN_REQUIRED_QT_VERSION "6.12.1")
set(HUAYAN_MINIMUM_CMAKE_VERSION "3.22")

include("${CMAKE_CURRENT_LIST_DIR}/HuayanDevelopmentKit.cmake")

# Use function (value semantics) instead of macro: a macro performs textual
# substitution, so a _detail value containing Windows backslash paths
# (e.g. "C:\Qt\Tools\Ninja\ninja.exe") was re-parsed as a string literal inside
# the body and triggered "Invalid character escape '\Q'". function passes values,
# so backslashes are no longer re-interpreted as escapes.
function(_hy_check _name _ok _detail)
    if(${_ok})
        list(APPEND _hy_lines "  [ OK ] ${_name}: ${_detail}")
    else()
        list(APPEND _hy_lines "  [FAIL] ${_name}: ${_detail}")
        set(_hy_ok FALSE PARENT_SCOPE)
    endif()
    set(_hy_lines "${_hy_lines}" PARENT_SCOPE)
endfunction()

function(_hy_note _name _detail)
    list(APPEND _hy_lines "  [WARN] ${_name}: ${_detail}")
    set(_hy_lines "${_hy_lines}" PARENT_SCOPE)
endfunction()

function(huayan_find_qt _hint _o_prefix _o_version _o_mkspec _o_sdk_root)
    set(${_o_prefix} "" PARENT_SCOPE)
    set(${_o_version} "" PARENT_SCOPE)
    set(${_o_mkspec} "" PARENT_SCOPE)
    set(${_o_sdk_root} "" PARENT_SCOPE)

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
    # build.cmd 已经解析出 Qt SDK Root 时，按当前 platform 精确补出 Qt 6.12.1 Kit。
    # 这样非 /opt/Qt、非 C:/Qt 的标准 Qt Online Installer 根也能进入同一发现链；
    # 不跨 ABI 猜选，不改变显式 --qt-prefix / QTDIR / Qt6_DIR 的更高优先级。
    if(DEFINED HUAYAN_QT_SDK_ROOT_HINT AND NOT HUAYAN_QT_SDK_ROOT_HINT STREQUAL "")
        if(HUAYAN_PLATFORM STREQUAL "win-msvc")
            list(APPEND _hints "${HUAYAN_QT_SDK_ROOT_HINT}/${HUAYAN_REQUIRED_QT_VERSION}/msvc2022_64")
        elseif(HUAYAN_PLATFORM STREQUAL "win-mingw")
            list(APPEND _hints "${HUAYAN_QT_SDK_ROOT_HINT}/${HUAYAN_REQUIRED_QT_VERSION}/mingw_64")
        elseif(HUAYAN_PLATFORM STREQUAL "linux-gcc")
            list(APPEND _hints "${HUAYAN_QT_SDK_ROOT_HINT}/${HUAYAN_REQUIRED_QT_VERSION}/gcc_64")
        endif()
    endif()
    if(CMAKE_HOST_WIN32)
        if(HUAYAN_PLATFORM STREQUAL "win-msvc")
            list(APPEND _hints "C:/Qt/${HUAYAN_REQUIRED_QT_VERSION}/msvc2022_64")
        elseif(HUAYAN_PLATFORM STREQUAL "win-mingw")
            list(APPEND _hints "C:/Qt/${HUAYAN_REQUIRED_QT_VERSION}/mingw_64")
        endif()
    else()
        list(APPEND _hints
             "/opt/Qt/${HUAYAN_REQUIRED_QT_VERSION}/gcc_64"
             "$ENV{HOME}/Qt/${HUAYAN_REQUIRED_QT_VERSION}/gcc_64")
    endif()
    list(REMOVE_DUPLICATES _hints)

    # An explicit Kit is authoritative; do not silently select another Kit.
    if(NOT _hint STREQUAL "")
        set(_hints "${_hint}")
    endif()
    set(_bin_hints)
    foreach(_h IN LISTS _hints)
        if(NOT _h STREQUAL "")
            list(APPEND _bin_hints "${_h}/bin")
        endif()
    endforeach()

    # Evaluate each candidate before choosing it. Explicit hints never fall back.
    if(_hint STREQUAL "")
        list(APPEND _bin_hints "__HUAYAN_PATH_FALLBACK__")
    endif()
    foreach(_bin IN LISTS _bin_hints)
        unset(_hy_qmake CACHE)
        unset(_hy_qmake)
        if(_bin STREQUAL "__HUAYAN_PATH_FALLBACK__")
            find_program(_hy_qmake NAMES qmake6 qmake NO_CACHE)
        else()
            find_program(_hy_qmake NAMES qmake6 qmake PATHS "${_bin}" NO_DEFAULT_PATH NO_CACHE)
        endif()
        if(NOT _hy_qmake)
            continue()
        endif()
        execute_process(COMMAND "${_hy_qmake}" -query QT_VERSION
                        OUTPUT_VARIABLE _ver RESULT_VARIABLE _rc
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        execute_process(COMMAND "${_hy_qmake}" -query QT_INSTALL_PREFIX
                        OUTPUT_VARIABLE _prefix RESULT_VARIABLE _prefix_rc
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        execute_process(COMMAND "${_hy_qmake}" -query QMAKE_XSPEC
                        OUTPUT_VARIABLE _spec RESULT_VARIABLE _spec_rc
                        OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
        if(NOT "${_rc}" STREQUAL "0" OR NOT "${_prefix_rc}" STREQUAL "0"
           OR NOT "${_spec_rc}" STREQUAL "0" OR _prefix STREQUAL "" OR _spec STREQUAL "")
            continue()
        endif()
        huayan_qt_abi_matches("${_spec}" "${HUAYAN_PLATFORM}" _abi_ok)
        if(NOT _ver VERSION_EQUAL HUAYAN_REQUIRED_QT_VERSION OR NOT _abi_ok)
            continue()
        endif()
        huayan_qt_sdk_root_from_prefix("${_prefix}" _sdk_root)
        set(${_o_prefix} "${_prefix}" PARENT_SCOPE)
        set(${_o_version} "${_ver}" PARENT_SCOPE)
        set(${_o_mkspec} "${_spec}" PARENT_SCOPE)
        set(${_o_sdk_root} "${_sdk_root}" PARENT_SCOPE)
        return()
    endforeach()
endfunction()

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

function(_huayan_prepend_tool_dir _dir)
    if(_dir STREQUAL "")
        return()
    endif()
    if(CMAKE_HOST_WIN32)
        set(_sep ";")
    else()
        set(_sep ":")
    endif()
    string(FIND "$ENV{PATH}" "${_dir}" _found)
    if(_found EQUAL -1)
        set(ENV{PATH} "${_dir}${_sep}$ENV{PATH}")
    endif()
endfunction()

# 为 win-msvc 注入 MSVC **Debug CRT** 与 **UCRT** 目录（Debug 配置）。
#
# 为什么必须由统一入口做：Debug 构建的 Qt GUI DLL（如 Qt6Gui.dll）**传递依赖** *D 版 CRT
# （MSVCP140D / MSVCP140_1D / MSVCP140_2D / VCRUNTIME140D / ucrtbased）。这些 DLL 不在
# Qt Kit bin 下，只在 VS 的 `VC/Redist/MSVC/*/debug_nonredist/<arch>/Microsoft.VC14*.DebugCRT`
# 与 Windows SDK 的 `bin/<ver>/<arch>/ucrt` 目录下。入口若不注入，CTest 阶段就会以
# 0xC0000135（STATUS_DLL_NOT_FOUND）失败，调用方只能手改 PATH 绕过——那正是构建使用指南
# "禁止事项"明文禁止的做法。故此处按**已解析编译器**推导并注入（属受控构建行为）。
function(_huayan_prepend_msvc_crt_dirs _cl_path _out_status)
    # _out_status 语义（缺口 0c：注入后必须**校验可解析性**，不能把失败推迟到 CTest 阶段）：
    #   "n/a"  = 不适用（非 win-msvc / Release / cl 未解析）
    #   ""     = 注入成功且所需 DLL **均可解析**
    #   <文本> = 注入后仍缺失的 DLL 与目录（doctor 以 [FAIL] 报出并给出同级指引）
    set(${_out_status} "n/a" PARENT_SCOPE)
    if(NOT CMAKE_HOST_WIN32 OR NOT HUAYAN_PLATFORM STREQUAL "win-msvc")
        return()
    endif()
    string(TOLOWER "${HUAYAN_CONFIG}" _crt_cfg_lower)
    if(_crt_cfg_lower STREQUAL "release")
        return()
    endif()
    if(_cl_path STREQUAL "" OR NOT EXISTS "${_cl_path}")
        return()
    endif()

    # win-msvc preset 全部是 x64（见 CMakePresets hy-plat-win-msvc 描述）。
    set(_crt_arch "x64")
    file(TO_CMAKE_PATH "${_cl_path}" _cl_norm)

    set(_crt_missing "")
    set(_crt_searched "")

    # cl.exe → <VS>： <VS>/VC/Tools/MSVC/<ver>/bin/HostX64/x64/cl.exe
    set(_vs_root "${_cl_norm}")
    string(REGEX REPLACE "/VC/Tools/MSVC/.*$" "" _vs_root "${_vs_root}")
    if(NOT _vs_root STREQUAL "${_cl_norm}")
        file(GLOB _crt_dirs
             "${_vs_root}/VC/Redist/MSVC/*/debug_nonredist/${_crt_arch}/Microsoft.VC14*.DebugCRT")
        list(SORT _crt_dirs)
        list(LENGTH _crt_dirs _crt_n)
        if(_crt_n GREATER 0)
            list(GET _crt_dirs -1 _crt_dir)
            _huayan_prepend_tool_dir("${_crt_dir}")
            set(_crt_searched "${_crt_searched} ${_crt_dir}")
            # Qt6Gui(d).dll 的传递依赖（*D 版 CRT）：缺失即在 CTest 阶段 0xC0000135。
            foreach(_dll IN ITEMS msvcp140d.dll msvcp140_1d.dll msvcp140_2d.dll vcruntime140d.dll)
                if(NOT EXISTS "${_crt_dir}/${_dll}")
                    list(APPEND _crt_missing "${_dll}")
                endif()
            endforeach()
        else()
            list(APPEND _crt_missing "Microsoft.VC*.DebugCRT 目录（${_vs_root}/VC/Redist/MSVC/*/debug_nonredist/${_crt_arch}/）")
        endif()
    else()
        list(APPEND _crt_missing "无法从 cl.exe 推导 Visual Studio 根目录（${_cl_norm}）")
    endif()

    # UCRT（ucrtbased.dll）来自 Windows SDK。
    file(GLOB _ucrt_dirs
         "C:/Program Files (x86)/Windows Kits/10/bin/*/${_crt_arch}/ucrt")
    list(SORT _ucrt_dirs)
    list(LENGTH _ucrt_dirs _ucrt_n)
    if(_ucrt_n GREATER 0)
        list(GET _ucrt_dirs -1 _ucrt_dir)
        _huayan_prepend_tool_dir("${_ucrt_dir}")
        set(_crt_searched "${_crt_searched} ${_ucrt_dir}")
        if(NOT EXISTS "${_ucrt_dir}/ucrtbased.dll")
            list(APPEND _crt_missing "ucrtbased.dll")
        endif()
    else()
        list(APPEND _crt_missing "Windows Kits ucrt 目录（C:/Program Files (x86)/Windows Kits/10/bin/*/${_crt_arch}/ucrt）")
    endif()

    if(_crt_missing STREQUAL "")
        set(${_out_status} "" PARENT_SCOPE)
    else()
        string(REPLACE ";" "、" _crt_missing_text "${_crt_missing}")
        set(${_out_status} "${_crt_missing_text}" PARENT_SCOPE)
    endif()
endfunction()

function(huayan_doctor_run _out_ok)
    set(_hy_ok TRUE)
    set(_hy_lines)

    set(_quiet FALSE)
    if("QUIET" IN_LIST ARGN)
        set(_quiet TRUE)
    endif()

    set(_qt_usage "${HUAYAN_SCOPE_QT_USAGE_${HUAYAN_SCOPE}}")
    set(_hint "")
    if(DEFINED HUAYAN_QT_PREFIX AND NOT HUAYAN_QT_PREFIX STREQUAL "")
        set(_hint "${HUAYAN_QT_PREFIX}")
    endif()
    huayan_find_qt("${_hint}" _qt_prefix _qt_version _qt_mkspec _qt_sdk_root)

    if(_qt_sdk_root STREQUAL "" AND DEFINED HUAYAN_QT_SDK_ROOT_HINT
       AND NOT HUAYAN_QT_SDK_ROOT_HINT STREQUAL "")
        set(_qt_sdk_root "${HUAYAN_QT_SDK_ROOT_HINT}")
    endif()
    if(NOT _qt_sdk_root STREQUAL "")
        _hy_check("Qt SDK Root" TRUE "${_qt_sdk_root}")
    endif()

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

    # Compiler source policy：Linux GCC / Windows MSVC native，Windows MinGW 使用
    # Qt SDK Tools/mingw* 唯一候选；多个 Qt MinGW 版本时 fail-closed，禁止猜选。
    if(HUAYAN_PLATFORM STREQUAL "win-msvc")
        unset(_cl CACHE)
        find_program(_cl NAMES cl NO_CACHE)
        if(_cl)
            _hy_check("编译器 MSVC" TRUE "${_cl}; source=Visual Studio/PATH")
            # Debug 配置下同时注入 MSVC Debug CRT 与 UCRT 目录（Qt GUI DLL 的传递依赖），
            # 并**校验注入结果可解析**（缺口 0c）：否则缺失会推迟到 CTest 阶段表现为
            # 0xC0000135，而调用方只能手改 PATH 绕过（构建使用指南·禁止事项）。
            _huayan_prepend_msvc_crt_dirs("${_cl}" _crt_status)
            if(_crt_status STREQUAL "")
                _hy_check("MSVC Debug CRT/UCRT" TRUE "已注入且可解析（msvcp140d/vcruntime140d/ucrtbased）")
            elseif(_crt_status STREQUAL "n/a")
                _hy_note("MSVC Debug CRT/UCRT" "非 Debug 配置或非 win-msvc，未注入")
            else()
                _hy_check("MSVC Debug CRT/UCRT" FALSE
                          "注入后仍缺失：${_crt_status}。"
                          "缺 Debug CRT/UCRT 会让 Qt GUI DLL 的传递依赖解析失败，测试以 0xC0000135 退出。"
                          "请确认已安装 VS “使用 C++ 的桌面开发”工作负载与 Windows SDK（含 UCRT Debug），"
                          "或改用 -Config Release")
            endif()
        else()
            _hy_check("编译器 MSVC" FALSE
                      "未找到 cl.exe。请在 “x64 Native Tools Command Prompt for VS 2022” 中运行本命令")
        endif()
    elseif(HUAYAN_PLATFORM STREQUAL "win-mingw")
        huayan_qt_sdk_mingw_bin_candidate("${_qt_sdk_root}" _mingw_bin _mingw_count)
        if(_mingw_count GREATER 1)
            _hy_check("编译器 MinGW" FALSE
                      "Qt SDK Tools 下发现 ${_mingw_count} 个 MinGW 候选；必须明确匹配当前 Qt Kit，禁止静默选择")
        elseif(_mingw_count EQUAL 1)
            _huayan_prepend_tool_dir("${_mingw_bin}")
            set(_cxx "${_mingw_bin}/g++.exe")
            execute_process(COMMAND "${_cxx}" -dumpversion
                            OUTPUT_VARIABLE _gv OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            _hy_check("编译器 MinGW" TRUE "${_gv} (${_cxx}; source=Qt SDK)")
        else()
            unset(_cxx CACHE)
            find_program(_cxx NAMES g++ NO_CACHE)
            if(_cxx)
                execute_process(COMMAND "${_cxx}" -dumpversion
                                OUTPUT_VARIABLE _gv OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
                _hy_check("编译器 MinGW" TRUE "${_gv} (${_cxx}; source=PATH/System fallback)")
            else()
                _hy_check("编译器 MinGW" FALSE
                          "未找到与 Qt Kit 匹配的 MinGW；Qt SDK Tools/mingw* 与 PATH 均无唯一可用候选")
            endif()
        endif()
    else()
        unset(_cxx CACHE)
        find_program(_cxx NAMES g++ NO_CACHE)
        if(_cxx)
            execute_process(COMMAND "${_cxx}" -dumpversion
                            OUTPUT_VARIABLE _gv OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
            _hy_check("编译器 GCC" TRUE "${_gv} (${_cxx}; source=Native host)")
        else()
            _hy_check("编译器 GCC" FALSE "未找到 g++")
        endif()
    endif()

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
           # 把 doctor 的有效 Qt Kit 发现结果贯通到后续 configure 子进程。
           # CMake 3.22 已支持 <PackageName>_ROOT 环境变量；使用 Qt6_ROOT 比
           # 全局污染 CMAKE_PREFIX_PATH 更精确，并保持显式 --qt-prefix 路径优先。
           set(ENV{Qt6_ROOT} "${_qt_prefix}")
           _hy_check("Qt configure hint" TRUE "Qt6_ROOT=${_qt_prefix}")
           _hy_check("Qt ABI" TRUE "${_qt_mkspec} 与平台 ${HUAYAN_PLATFORM} 匹配")

           # 把已解析 Qt Kit 的 bin 注入后续子进程（configure/build/**ctest**）环境。
           # 理由：Windows 上 Qt 运行时 DLL（Qt6Core.dll 等）只存在于 Kit/bin；缺失会让
           # 所有 Qt 链接的 test 可执行文件以 0xC0000135（STATUS_DLL_NOT_FOUND）退出，
           # 使 dev/verify 在 CTest 阶段整体失败。这是统一入口的真实缺陷，修复点必须在
           # 这里（统一注入），调用方**不得**手改 PATH 绕过（构建使用指南·禁止事项）。
           if(EXISTS "${_qt_prefix}/bin")
               _huayan_prepend_tool_dir("${_qt_prefix}/bin")
               # 缺口 0c：注入后**校验可解析性**——Qt 运行时 DLL 只存在于 Kit/bin，缺失会让
               # Qt 链接的测试以 0xC0000135（STATUS_DLL_NOT_FOUND）退出，表现为 dev/verify
               # 在 CTest 阶段失败，而调用方只能手改 PATH 绕过（指南·禁止事项）。
               # Debug Kit 的 DLL 带 d 后缀（Qt6Cored.dll），故按"候选组至少其一存在"判定。
               if(CMAKE_HOST_WIN32)
                   set(_qt_bin_missing "")
                   foreach(_grp IN ITEMS "Qt6Core.dll;Qt6Cored.dll" "Qt6Gui.dll;Qt6Guid.dll")
                       set(_grp_found FALSE)
                       foreach(_n IN LISTS _grp)
                           if(EXISTS "${_qt_prefix}/bin/${_n}")
                               set(_grp_found TRUE)
                           endif()
                       endforeach()
                       if(NOT _grp_found)
                           list(APPEND _qt_bin_missing "${_grp}")
                       endif()
                   endforeach()
                   if(_qt_bin_missing STREQUAL "")
                       _hy_check("Qt runtime bin" TRUE "已注入且可解析：${_qt_prefix}/bin")
                   else()
                       string(REPLACE ";" "/" _qt_bin_missing_text "${_qt_bin_missing}")
                       _hy_check("Qt runtime bin" FALSE
                                 "Qt Kit bin 缺少运行时 DLL（${_qt_bin_missing_text}）：${_qt_prefix}/bin。"
                                 "缺失会让 Qt 链接的测试以 0xC0000135 退出；请确认 Qt Kit 完整安装"
                                 "（非仅 headers，也非静态 Kit）")
                   endif()
               else()
                   # Linux shared-object availability is checked by configure/link.
                   _hy_check("Qt runtime bin" TRUE "已注入 ${_qt_prefix}/bin；共享库由 configure/link 验证")
               endif()
           endif()
        else()
            _hy_check("Qt ABI" FALSE
                      "Qt mkspec '${_qt_mkspec}' 与平台 ${HUAYAN_PLATFORM} 不匹配，请改用对应 ABI 的 Qt Kit")
        endif()
    endif()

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
            get_filename_component(_ninja_dir "${_ninja}" DIRECTORY)
            _huayan_prepend_tool_dir("${_ninja_dir}")
            _hy_check("Ninja" TRUE "${_nv} (${_ninja}; source=${_ninja_source})")
        else()
            _hy_check("Ninja" FALSE "候选不可执行：${_ninja} (${_ne})")
        endif()
    else()
        _hy_check("Ninja" FALSE
                  "未找到 Ninja；Qt SDK Tools/Ninja 与 PATH/System 均无可用候选")
    endif()

    unset(_git CACHE)
    find_program(_git NAMES git NO_CACHE)
    if(_git)
        _hy_check("Git" TRUE "${_git}")
    else()
        _hy_note("Git" "未找到 git，构建报告将缺少提交信息")
    endif()

    unset(_ccache CACHE)
    find_program(_ccache NAMES ccache NO_CACHE)
    if(_ccache)
        _hy_check("ccache" TRUE "${_ccache}")
    else()
        _hy_note("ccache" "未安装，编译不会使用缓存加速（不影响正确性）")
    endif()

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

    huayan_check_dependencies("${HUAYAN_SCOPE}" _dep_ok QUIET)
    if(_dep_ok)
        _hy_check("依赖锁" TRUE "当前 Scope 所需 submodule 已检出")
    else()
        _hy_check("依赖锁" FALSE "请执行 git submodule update --init --recursive")
    endif()

    if(NOT _quiet OR NOT _hy_ok)
        message(NOTICE "")
        message(NOTICE "---- 环境体检 ----")
        foreach(_line IN LISTS _hy_lines)
            message(NOTICE "${_line}")
        endforeach()
    endif()

    set(${_out_ok} "${_hy_ok}" PARENT_SCOPE)
endfunction()
