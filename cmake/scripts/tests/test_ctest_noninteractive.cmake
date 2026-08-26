# test_ctest_noninteractive.cmake — Windows 无人值守 CTest 硬化（Issue #2273）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_ctest_noninteractive.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# 校验（最小机器测试，对应 Issue #2273 验收）：
#   1. huayan_ctest_label_command 构造的标准 CTest 参数列表必须显式包含
#      --interactive-debug-mode 0（跨 CMake 3.22 / 4.x 的 non-interactive 语义）；
#   2. huayan_ctest_label 实际调用 ctest 时确实把该参数透传给子进程；
#   3. ctest 失败（非零退出）必须如实透传为 _rc != 0，不得隐藏成 PASS；
#   4. ctest 成功（退出 0）必须透传为 _rc == 0，退出码语义对称。
#
# 注：本测试用 mock ctest 在子进程层面断言参数与退出码透传，属窄诊断证据；
#     正式产品构建证据仍须来自统一 build.cmd（Active Validation contract）。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")

# ── 准备临时环境 ──────────────────────────────────────────────────────────
if(DEFINED ENV{TEMP})
    set(_tmp "$ENV{TEMP}/huayan_ctest_noninteractive")
elseif(DEFINED ENV{TMPDIR})
    set(_tmp "$ENV{TMPDIR}/huayan_ctest_noninteractive")
else()
    set(_tmp "/tmp/huayan_ctest_noninteractive")
endif()
file(REMOVE_RECURSE "${_tmp}")
file(MAKE_DIRECTORY "${_tmp}")

# manifest：声明 unit 标签有 1 个用例，使 huayan_ctest_label 进入真实 ctest 调用。
file(WRITE "${_tmp}/huayan-test-labels.json" "{\"unit\": [\"case1\"]}")

set(HUAYAN_BUILD_DIR "${_tmp}")
set(HUAYAN_PRESET "linux-gcc-release-backend-local")
set(HUAYAN_ROOT "${HUAYAN_ROOT}")

# ── mock ctest：记录参数并可控退出码 ───────────────────────────────────────
set(_mock "${_tmp}/mock_ctest.sh")
set(_args_file "${_tmp}/ctest_args.txt")
file(WRITE "${_mock}"
"#!/bin/sh\n"
"printf '%s\\n' \"\$@\" > \"${_args_file}\"\n"
"exit \${MOCK_RC:-1}\n")
execute_process(COMMAND chmod +x "${_mock}")
set(CMAKE_CTEST_COMMAND "${_mock}")

# ── 断言 1：命令构造含 --interactive-debug-mode 0 ──────────────────────────
huayan_ctest_label_command(_cmd "unit")
list(FIND _cmd "--interactive-debug-mode" _i)
if(_i EQUAL -1)
    message(FATAL_ERROR "[FAIL] huayan_ctest_label_command 未包含 --interactive-debug-mode")
endif()
list(LENGTH _cmd _len)
math(EXPR _next "${_i} + 1")
if(_next EQUAL _len)
    message(FATAL_ERROR "[FAIL] --interactive-debug-mode 缺少取值参数")
endif()
list(GET _cmd "${_next}" _val)
if(NOT _val STREQUAL "0")
    message(FATAL_ERROR "[FAIL] --interactive-debug-mode 取值应为 0，实际 '${_val}'")
endif()
message(NOTICE "[OK] 命令构造显式包含 --interactive-debug-mode 0")

# ── 断言 2+3：实际调用透传参数且失败如实透传 ───────────────────────────────
set(ENV{MOCK_RC} 1)
huayan_ctest_label("unit" _rc)
if(NOT EXISTS "${_args_file}")
    message(FATAL_ERROR "[FAIL] ctest 未被实际调用（参数未透传）")
endif()
file(READ "${_args_file}" _args)
if(NOT _args MATCHES "--interactive-debug-mode")
    message(FATAL_ERROR "[FAIL] 实际 ctest 调用参数缺失 --interactive-debug-mode：\n${_args}")
endif()
if(NOT _rc EQUAL 1)
    message(FATAL_ERROR "[FAIL] ctest 失败未被如实透传：期望 _rc=1，实际 ${_rc}（隐藏成 PASS）")
endif()
message(NOTICE "[OK] 实际 ctest 调用含 --interactive-debug-mode 0，且失败退出码如实透传 (_rc=${_rc})")

# ── 断言 4：成功退出码对称透传 ─────────────────────────────────────────────
set(ENV{MOCK_RC} 0)
huayan_ctest_label("unit" _rc2)
if(NOT _rc2 EQUAL 0)
    message(FATAL_ERROR "[FAIL] ctest 成功未被透传为 0：实际 ${_rc2}")
endif()
message(NOTICE "[OK] ctest 成功退出码对称透传 (_rc2=${_rc2})")

file(REMOVE_RECURSE "${_tmp}")
message(NOTICE "  [OK] test_ctest_noninteractive 通过")
