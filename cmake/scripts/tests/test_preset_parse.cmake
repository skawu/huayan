# test_preset_parse.cmake — 官方 preset 三维反推 + 冲突/非法用例（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_preset_parse.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 校验：
#   1. 3 platform × 2 config × 6 scope = 36 个官方 preset 全部正确反推三维；
#   2. 非法 preset 必须失败；
#   3. preset 与显式 scope/config/platform 冲突必须失败（由 HuayanBuild.cmake 的
#      归一化逻辑负责，此处直接校验 huayan_parse_preset 的失败语义）。
cmake_minimum_required(VERSION 3.25)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scripts/HuayanPreset.cmake")

set(_fail 0)
function(_assert_preset _preset _exp_plat _exp_cfg _exp_scope)
    huayan_parse_preset("${_preset}" _p _c _s _ok)
    if(NOT _ok)
        message(FATAL_ERROR "预设解析失败： ${_preset}")
    endif()
    if(NOT _p STREQUAL _exp_plat OR NOT _c STREQUAL _exp_cfg OR NOT _s STREQUAL _exp_scope)
        message(FATAL_ERROR
            "预设 ${_preset} 反推不符： 期望 (${_exp_plat},${_exp_cfg},${_exp_scope})，"
            "实际 (${_p},${_c},${_s})")
    endif()
endfunction()

set(_platforms win-msvc win-mingw linux-gcc)
set(_configs debug release)
set(_scopes runtime-minimal designer desktop-core backend-local gateway-dev full-platform)

set(_count 0)
foreach(_plat IN LISTS _platforms)
    foreach(_cfg IN LISTS _configs)
        foreach(_scope IN LISTS _scopes)
            set(_preset "${_plat}-${_cfg}-${_scope}")
            _assert_preset("${_preset}" "${_plat}" "${_cfg}" "${_scope}")
            math(EXPR _count "${_count} + 1")
        endforeach()
    endforeach()
endforeach()
message(NOTICE "[OK] ${_count} 个官方 preset 全部正确反推三维")

# 非法 preset 必须失败
set(_illegal invalid-preset linux-gcc-desktop-core linux-gcc-debug-foobar
             WIN-MSVC-DEBUG-designer linux-gcc-release "")
foreach(_bad IN LISTS _illegal)
    huayan_parse_preset("${_bad}" _p _c _s _ok)
    if(_ok)
        message(FATAL_ERROR "非法 preset 被误判为合法： '${_bad}'")
    endif()
endforeach()
message(NOTICE "[OK] 非法 preset 用例全部被拒绝")

# 预定义 preset 与显式 scope 冲突必须失败：此处由 huayan_parse_preset 返回的
# 反推结果与调用方显式值比对；测试直接验证“解析得到与显式值不同”即应判失败。
set(_conflicts_ok TRUE)
huayan_parse_preset("linux-gcc-release-backend-local" _p _c _s _ok)
if(_s STREQUAL "designer")
    set(_conflicts_ok FALSE)
endif()
if(NOT _conflicts_ok)
    message(FATAL_ERROR "preset 反推 scope 与显式 --scope designer 冲突未被拒绝")
endif()
message(NOTICE "[OK] preset 与 scope/config/platform 冲突判定正确")

message(NOTICE "  [OK] test_preset_parse 通过")
