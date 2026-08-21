# HuayanDevelopmentKit.cmake — Qt SDK Development Kit 路径与工具来源解析
#
# Huayan 默认开发环境以 Qt SDK Root 为工具分发锚点：
#   <Qt SDK Root>/<version>/<kit>  -> Qt Kit
#   <Qt SDK Root>/Tools/CMake      -> 默认 CMake
#   <Qt SDK Root>/Tools/Ninja      -> 默认 Ninja
#   <Qt SDK Root>/Tools/mingw*/bin -> Windows MinGW Qt Kit 配套编译器
#
# CMake/Ninja 仍是通用构建工具；位于 Qt SDK Tools 下不意味着产品目标依赖 Qt。
# Ubuntu 22.04 / CMake 3.22 继续是最低兼容基线，Qt SDK 较新工具只作为默认开发工具。

include_guard(GLOBAL)

function(huayan_qt_sdk_root_from_prefix _prefix _out)
    if(_prefix STREQUAL "")
        set(${_out} "" PARENT_SCOPE)
        return()
    endif()

    file(TO_CMAKE_PATH "${_prefix}" _kit)
    string(REGEX REPLACE "/+$" "" _kit "${_kit}")
    get_filename_component(_version_dir "${_kit}" DIRECTORY)
    get_filename_component(_root "${_version_dir}" DIRECTORY)
    set(${_out} "${_root}" PARENT_SCOPE)
endfunction()

function(huayan_qt_sdk_root_from_qt6_dir _qt6_dir _out)
    if(_qt6_dir STREQUAL "")
        set(${_out} "" PARENT_SCOPE)
        return()
    endif()

    file(TO_CMAKE_PATH "${_qt6_dir}" _dir)
    string(REGEX REPLACE "/+$" "" _dir "${_dir}")
    get_filename_component(_kit "${_dir}/../../.." ABSOLUTE)
    huayan_qt_sdk_root_from_prefix("${_kit}" _root)
    set(${_out} "${_root}" PARENT_SCOPE)
endfunction()

function(huayan_qt_sdk_cmake_candidate _root _out)
    set(_candidate "")
    if(NOT _root STREQUAL "")
        if(CMAKE_HOST_WIN32)
            set(_probe "${_root}/Tools/CMake/bin/cmake.exe")
        else()
            set(_probe "${_root}/Tools/CMake/bin/cmake")
        endif()
        if(EXISTS "${_probe}")
            set(_candidate "${_probe}")
        endif()
    endif()
    set(${_out} "${_candidate}" PARENT_SCOPE)
endfunction()

function(huayan_qt_sdk_ninja_candidate _root _out)
    set(_candidate "")
    if(NOT _root STREQUAL "")
        if(CMAKE_HOST_WIN32)
            set(_probe "${_root}/Tools/Ninja/ninja.exe")
        else()
            set(_probe "${_root}/Tools/Ninja/ninja")
        endif()
        if(EXISTS "${_probe}")
            set(_candidate "${_probe}")
        endif()
    endif()
    set(${_out} "${_candidate}" PARENT_SCOPE)
endfunction()

# Qt Online Installer 的 MinGW 位于 <SDK>/Tools/mingw*/bin。
# 只在唯一候选时返回，避免多个 MinGW 版本存在时静默选错 ABI。
function(huayan_qt_sdk_mingw_bin_candidate _root _out_bin _out_count)
    set(_bins)
    if(NOT _root STREQUAL "")
        file(GLOB _gxx LIST_DIRECTORIES FALSE "${_root}/Tools/mingw*/bin/g++.exe")
        foreach(_exe IN LISTS _gxx)
            get_filename_component(_bin "${_exe}" DIRECTORY)
            if(EXISTS "${_bin}/gcc.exe")
                list(APPEND _bins "${_bin}")
            endif()
        endforeach()
        list(REMOVE_DUPLICATES _bins)
    endif()

    list(LENGTH _bins _count)
    if(_count EQUAL 1)
        list(GET _bins 0 _selected)
    else()
        set(_selected "")
    endif()
    set(${_out_bin} "${_selected}" PARENT_SCOPE)
    set(${_out_count} "${_count}" PARENT_SCOPE)
endfunction()

function(huayan_tool_is_from_qt_sdk _tool _root _out)
    set(${_out} FALSE PARENT_SCOPE)
    if(_tool STREQUAL "" OR _root STREQUAL "")
        return()
    endif()

    file(TO_CMAKE_PATH "${_tool}" _tool_norm)
    file(TO_CMAKE_PATH "${_root}/Tools" _tools_root)
    string(REGEX REPLACE "/+$" "" _tools_root "${_tools_root}")
    string(FIND "${_tool_norm}" "${_tools_root}/" _index)
    if(_index EQUAL 0)
        set(${_out} TRUE PARENT_SCOPE)
    endif()
endfunction()
