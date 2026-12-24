# test_unattended_ctest.cmake — Windows 无人值守 CTest 非交互硬化（原生脚本测试）
#
# 用法： cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_unattended_ctest.cmake
# 退出码 0 = 通过；非 0 = 失败。
#
# #2273：把“Windows 无人值守测试永不等待模态调试弹窗”变成机器事实。本测试校验
# huayan_ctest_label() 使用的非交互参数唯一事实源：
#   - 参数函数返回恰为 `--interactive-debug-mode 0` 两个独立参数；
#   - 该参数是“非交互模式”，不携带任何“强制通过/掩盖失败”语义（不得把
#     assertion/crash 伪装成 PASS）；
#   - 检出函数能正确识别命令是否包含非交互参数（正/负双向）；
#   - CTest 的 SKIP/Not Run 状态被显式检出，不再计作 PASS；
#   - 无人值守硬化不引入对 Windows WER/注册表的任何修改。
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()

include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")

# 1) 参数唯一事实源：恰为 --interactive-debug-mode 0 两个独立参数。
huayan_ctest_unattended_args(_args)
if(NOT _args)
    message(FATAL_ERROR "[FAIL] huayan_ctest_unattended_args 未返回非交互参数")
endif()
list(LENGTH _args _arg_len)
if(NOT _arg_len EQUAL 2)
    message(FATAL_ERROR "[FAIL] 非交互参数应为 2 个独立参数（--interactive-debug-mode 0），"
                        "实际 ${_arg_len} 个：${_args}")
endif()
list(GET _args 0 _a0)
list(GET _args 1 _a1)
if(NOT _a0 STREQUAL "--interactive-debug-mode" OR NOT _a1 STREQUAL "0")
    message(FATAL_ERROR "[FAIL] 非交互参数内容错误：${_args}（应 --interactive-debug-mode 0）")
endif()

# 2) 非交互参数不携带“强制通过/掩盖失败”语义：
#    --interactive-debug-mode 0 只控制 Windows 调试弹窗的交互方式，绝不把
#    assertion/crash 伪装成 PASS。断言其恰好两个元素且不含任何 force-pass 标志。
foreach(_bad IN ITEMS "--stop-on-failure" "--no-tests-action" "PASS" "ignore")
    if("${_args}" MATCHES "${_bad}")
        message(FATAL_ERROR "[FAIL] 非交互参数不得含掩盖失败语义：${_bad}")
    endif()
endforeach()

# 3) 检出函数正/负双向：
#    含 --interactive-debug-mode 0 的 ctest 命令判定为无人值守。
set(_cmd_full "${CMAKE_CTEST_COMMAND} --preset foo --label-regex '^unit$' --interactive-debug-mode 0")
huayan_ctest_is_unattended("${_cmd_full}" _is_unattended)
if(NOT _is_unattended)
    message(FATAL_ERROR "[FAIL] 含 --interactive-debug-mode 0 的命令应判定为无人值守")
endif()
#    不含该参数的 ctest 命令（回归场景）判定为 NOT 无人值守。
set(_cmd_bare "${CMAKE_CTEST_COMMAND} --preset foo --label-regex '^unit$'")
huayan_ctest_is_unattended("${_cmd_bare}" _is_unattended2)
if(_is_unattended2)
    message(FATAL_ERROR "[FAIL] 不含非交互参数的命令不应判定为无人值守")
endif()

# 4) CTest 的 SKIP/Not Run 必须被检出，不得计作 PASS。
set(_ctest_skipped "Test #7: optional ........***Not Run (Skipped)")
huayan_ctest_has_skipped("${_ctest_skipped}" _is_skipped)
if(NOT _is_skipped)
    message(FATAL_ERROR "[FAIL] CTest Not Run/Skipped 状态必须被检出")
endif()
set(_ctest_passed "Test #7: real-test ........Passed")
huayan_ctest_has_skipped("${_ctest_passed}" _is_skipped2)
if(_is_skipped2)
    message(FATAL_ERROR "[FAIL] 正常 Passed 输出不得被误判为 SKIP")
endif()

# 5) 无人值守硬化不得修改 Windows WER/注册表：
#    硬化只发生在 CTest 命令行参数层，源码树不应出现任何 WER/注册表写痕迹。
file(GLOB_RECURSE _scripts "${HUAYAN_ROOT}/cmake/scripts/*.cmake")
foreach(_f IN LISTS _scripts)
    file(READ "${_f}" _content)
    string(TOLOWER "${_content}" _lower)
    if(_lower MATCHES "HKEY_LOCAL_MACHINE|HKEY_CURRENT_USER|WER|RegistryKey|SetValue"
       AND NOT "${_f}" MATCHES "test_unattended_ctest\\.cmake$")
        message(FATAL_ERROR "[FAIL] 构建脚本不得修改 Windows WER/注册表：${_f}")
    endif()
endforeach()

message(NOTICE "[OK]   huayan_ctest_unattended_args == '--interactive-debug-mode 0'（2 参数）")
message(NOTICE "[OK]   非交互参数不携带强制通过/掩盖失败语义")
message(NOTICE "[OK]   huayan_ctest_is_unattended 正/负判定正确")
message(NOTICE "[OK]   CTest SKIP/Not Run 显式检出，不计作 PASS")
message(NOTICE "[OK]   不修改 Windows WER/注册表")

# 6) 真实 CTest 子进程：实时 tee 后仍能捕获 SKIP，单例超时保持失败。
# 使用独立临时目录，不触碰正式构建树或仓库。
set(_tmp "$ENV{TEMP}")
if(NOT _tmp)
    set(_tmp "$ENV{TMPDIR}")
endif()
if(NOT _tmp)
    set(_tmp "/tmp")
endif()
string(RANDOM LENGTH 12 ALPHABET 0123456789abcdef _suffix)
set(_fixture "${_tmp}/huayan-ctest-fixture-${_suffix}")
file(MAKE_DIRECTORY "${_fixture}/build")
file(WRITE "${_fixture}/CMakeLists.txt" "cmake_minimum_required(VERSION 3.22)\nproject(UnattendedFixture NONE)\n")
file(WRITE "${_fixture}/CMakePresets.json" [=[
{"version":3,"configurePresets":[{"name":"fixture","generator":"Ninja","binaryDir":"${sourceDir}/build"}],"testPresets":[{"name":"fixture","configurePreset":"fixture"}]}
]=])
file(WRITE "${_fixture}/build/CTestTestfile.cmake" "
add_test(real_pass \"${CMAKE_COMMAND}\" -E true)
set_tests_properties(real_pass PROPERTIES LABELS pass)
add_test(real_skip \"${CMAKE_COMMAND}\" -E true)
set_tests_properties(real_skip PROPERTIES LABELS skip SKIP_RETURN_CODE 0)
add_test(real_timeout \"${CMAKE_COMMAND}\" -E sleep 5)
set_tests_properties(real_timeout PROPERTIES LABELS timeout TIMEOUT 1)
")
set(HUAYAN_ROOT "${_fixture}")
set(HUAYAN_BUILD_DIR "${_fixture}/build")
set(HUAYAN_PRESET fixture)
huayan_ctest_label(pass _pass_rc)
huayan_ctest_label(skip _skip_rc)
huayan_ctest_label(timeout _timeout_rc)
file(REMOVE_RECURSE "${_fixture}")
if(NOT _pass_rc EQUAL 0 OR _skip_rc EQUAL 0 OR _timeout_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] CTest streaming contract: pass=${_pass_rc}, skip=${_skip_rc}, timeout=${_timeout_rc}")
endif()
message(NOTICE "[OK] 真实 CTest 通过/跳过/超时状态保持正确；显式单例超时优先")

message(NOTICE "  [OK] test_unattended_ctest 通过")
