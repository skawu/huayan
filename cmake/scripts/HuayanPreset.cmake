# HuayanPreset.cmake — 官方 preset 解析（CMake Script Mode）
#
# #1200 P1-4：显式 preset 必须严格匹配官方格式并反推出 platform/config/scope，
# 供 HuayanBuild.cmake 在归一化参数时使用，也让原生脚本测试可以独立校验。
#
# 官方格式（3 platform × 2 config × 6 scope = 36 个）：
#   <platform>-<config>-<scope>
#     platform ∈ win-msvc | win-mingw | linux-gcc
#     config   ∈ debug | release
#     scope    ∈ runtime-minimal | designer | desktop-core |
#               backend-local | gateway-dev | full-platform
#
# 反推映射：debug → Debug，release → Release。

include_guard(GLOBAL)

set(HUAYAN_PRESET_PLATFORMS "win-msvc;win-mingw;linux-gcc")
set(HUAYAN_PRESET_CONFIGS "debug;release")
set(HUAYAN_PRESET_SCOPE_LIST
    "runtime-minimal;designer;desktop-core;backend-local;gateway-dev;full-platform")

# huayan_parse_preset(<preset> <out-platform> <out-config-lower> <out-scope> <out-ok>)
#
#   成功时 out-ok=TRUE，并回传反推的 platform / config(lowercase) / scope。
#   失败（非法格式）时 out-ok=FALSE，三个输出为空；调用方负责报错。
function(huayan_parse_preset _preset _o_platform _o_cfg_lower _o_scope _o_ok)
    set(_ok FALSE)
    set(_platform "")
    set(_cfg "")
    set(_scope "")
    if(_preset MATCHES
       "^(win-msvc|win-mingw|linux-gcc)-(debug|release)-(runtime-minimal|designer|desktop-core|backend-local|gateway-dev|full-platform)$")
        set(_platform "${CMAKE_MATCH_1}")
        set(_cfg "${CMAKE_MATCH_2}")
        set(_scope "${CMAKE_MATCH_3}")
        set(_ok TRUE)
    endif()
    set(${_o_platform} "${_platform}" PARENT_SCOPE)
    set(${_o_cfg_lower} "${_cfg}" PARENT_SCOPE)
    set(${_o_scope} "${_scope}" PARENT_SCOPE)
    set(${_o_ok} "${_ok}" PARENT_SCOPE)
endfunction()
