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
cmake_minimum_required(VERSION 3.22)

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

# ── 真实子进程用例：证明 HuayanBuild.cmake 确实拒绝冲突 ────────────────────
#
# 仅比较 huayan_parse_preset 的返回值只能证明「解析结果不同」，无法证明入口
# 真的会失败 —— 静默覆盖同样满足「解析结果不同」。因此这里直接以子进程调用
# HuayanBuild.cmake，用退出码作为判据。
#
# 用 HUAYAN_ACTION=clean：冲突在参数归一化阶段（脚本前段）就触发，早于任何
# 需要 Qt / 编译器 / 依赖检出的阶段，因此本测试对环境无要求。
set(_fake_root "$ENV{TEMP}")
if(NOT _fake_root)
    set(_fake_root "$ENV{TMPDIR}")
endif()
if(NOT _fake_root)
    set(_fake_root "/tmp")
endif()
set(_fake_root "${_fake_root}/huayan_preset_test_root")

file(REMOVE_RECURSE "${_fake_root}")
file(MAKE_DIRECTORY "${_fake_root}")
file(COPY "${HUAYAN_ROOT}/cmake" DESTINATION "${_fake_root}")


function(_expect_build_failure _label)
    execute_process(
        COMMAND "${CMAKE_COMMAND}"
                ${ARGN}
                "-DHUAYAN_ACTION=clean"
                "-DHUAYAN_ROOT=${_fake_root}"
                -P "${_fake_root}/cmake/scripts/HuayanBuild.cmake"
        RESULT_VARIABLE _rc
        OUTPUT_VARIABLE _out
        ERROR_VARIABLE _err
    )

    if(_rc EQUAL 0)
        message(FATAL_ERROR
            "[FAIL] 期望失败却成功： ${_label}\n${_out}\n${_err}")
    endif()

    message(NOTICE "[OK]   拒绝： ${_label}")
endfunction()

_expect_build_failure("preset 与 scope 冲突"
    "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
    "-DHUAYAN_SCOPE=designer")

_expect_build_failure("preset 与 config 冲突"
    "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
    "-DHUAYAN_CONFIG=Debug")

_expect_build_failure("preset 与 platform 冲突"
    "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
    "-DHUAYAN_PLATFORM=win-msvc")

# 回归防线：非法显式 config 曾被 preset 静默覆盖成 Release（不报错）。
_expect_build_failure("preset + 非法 config=Foo"
    "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
    "-DHUAYAN_CONFIG=Foo")

_expect_build_failure("非法 preset"
    "-DHUAYAN_PRESET=linux-gcc-debug-foobar")

message(NOTICE "[OK] preset 与 scope/config/platform 真实冲突用例全部被拒绝")

# `--config ""` 的实际语义：入口按「未显式提供」处理（空串不算显式），
# 因此应当成功并由 preset 决定 config。这里断言入口的实际契约而非臆测。
execute_process(
    COMMAND "${CMAKE_COMMAND}"
            "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
            "-DHUAYAN_CONFIG="
            "-DHUAYAN_ACTION=clean"
            "-DHUAYAN_ROOT=${_fake_root}"
            -P "${_fake_root}/cmake/scripts/HuayanBuild.cmake"
    RESULT_VARIABLE _rc_empty
    OUTPUT_VARIABLE _out_empty
    ERROR_VARIABLE _err_empty
)
if(NOT _rc_empty EQUAL 0)
    message(FATAL_ERROR
        "[FAIL] preset + 空 config 期望按「未显式」放行却失败：\n${_out_empty}\n${_err_empty}")
endif()
message(NOTICE "[OK]   放行： preset + 空 --config（空串视为未显式提供）")

# 正向：preset 与完全一致的三维参数必须成功。
#
# clean 会删除 build/<preset> 目录，因此这里把 HUAYAN_ROOT 指向一个临时仓库根，
# 绝不触碰真实制品目录。临时根只需提供脚本 include 所需的 cmake/ 目录，
# 直接复用真实仓库的 cmake/ 内容。

execute_process(
    COMMAND "${CMAKE_COMMAND}"
            "-DHUAYAN_PRESET=linux-gcc-release-backend-local"
            "-DHUAYAN_SCOPE=backend-local"
            "-DHUAYAN_CONFIG=Release"
            "-DHUAYAN_PLATFORM=linux-gcc"
            "-DHUAYAN_ACTION=clean"
            "-DHUAYAN_ROOT=${_fake_root}"
            -P "${_fake_root}/cmake/scripts/HuayanBuild.cmake"
    RESULT_VARIABLE _rc_ok
    OUTPUT_VARIABLE _out_ok
    ERROR_VARIABLE _err_ok
)

if(NOT _rc_ok EQUAL 0)
    message(FATAL_ERROR
        "[FAIL] preset + 完全一致的三维参数期望成功却失败：\n${_out_ok}\n${_err_ok}")
endif()
message(NOTICE "[OK]   放行： preset + 完全一致的 scope/config/platform")

# A scope-based clean must preserve other products and shared release artifacts.
file(MAKE_DIRECTORY "${_fake_root}/build/linux-gcc-debug-designer/install"
                    "${_fake_root}/build/linux-gcc-debug-runtime-minimal"
                    "${_fake_root}/build/artifacts")
file(WRITE "${_fake_root}/build/linux-gcc-debug-designer/install/marker" "designer")
file(WRITE "${_fake_root}/build/linux-gcc-debug-runtime-minimal/marker" "runtime")
file(WRITE "${_fake_root}/build/artifacts/runtime.zip" "release fixture")
execute_process(COMMAND "${CMAKE_COMMAND}"
    "-DHUAYAN_ACTION=clean" "-DHUAYAN_ROOT=${_fake_root}"
    "-DHUAYAN_SCOPE=designer" "-DHUAYAN_CONFIG=Debug" "-DHUAYAN_PLATFORM=linux-gcc"
    -P "${_fake_root}/cmake/scripts/HuayanBuild.cmake"
    RESULT_VARIABLE _clean_rc)
if(NOT _clean_rc EQUAL 0 OR EXISTS "${_fake_root}/build/linux-gcc-debug-designer"
   OR NOT EXISTS "${_fake_root}/build/linux-gcc-debug-runtime-minimal/marker"
   OR NOT EXISTS "${_fake_root}/build/artifacts/runtime.zip")
    message(FATAL_ERROR "clean removed another scope/artifact or failed to clean the selected preset")
endif()

foreach(_action dev verify release test)
    if(_action STREQUAL "dev")
        set(_target HuayanRuntime)
    else()
        set(_target HuayanDesigner)
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}"
        "-DHUAYAN_ACTION=${_action}" "-DHUAYAN_ROOT=${_fake_root}"
        "-DHUAYAN_PRESET=linux-gcc-debug-designer" "-DHUAYAN_TARGET=${_target}"
        -P "${_fake_root}/cmake/scripts/HuayanBuild.cmake"
        RESULT_VARIABLE _target_rc OUTPUT_VARIABLE _target_out ERROR_VARIABLE _target_err)
    if(_target_rc EQUAL 0 OR NOT "${_target_out}${_target_err}" MATCHES "--target")
        message(FATAL_ERROR "Invalid target request was not rejected before configure: ${_action}/${_target}")
    endif()
endforeach()
file(REMOVE_RECURSE "${_fake_root}")
message(NOTICE "  [OK] test_preset_parse 通过")
