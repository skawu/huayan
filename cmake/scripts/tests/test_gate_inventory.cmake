# test_gate_inventory.cmake — 门禁清单（P3）守卫测试（合成夹具）
#
# 覆盖：
#   T1 派生正确：门禁（`add_test(NAME huayan.*)`）/ 脚本测试（`HUAYAN_SCRIPT_TESTS`，末条与 `)` 同行）/
#      治理侧资产（`tools/ai-governance/*.py`）三类均被识别，归属侧正确，`未分类=0`。
#   T2 **注释里的示例不算注册**（`# 解析测试名：add_test(NAME <n> ...)` 不得被计入）。
#   T3 入口缺失 ⇒ FAIL（"入口不存在"）。
#   T4 构建链出现 Python 调用 ⇒ FAIL（"不得依赖 Python"）。
#   T5 构建链出现治理侧路径 ⇒ FAIL（"不得执行治理侧资产"）。
#   T6 脚本测试入口缺失 ⇒ FAIL。
#   T7 **例外登记制生效**：已登记路径（`test_doc_links.cmake`）中的 Python 调用**不**导致失败。
#   T8 例外登记不得过期：登记路径在夹具中不存在 ⇒ FAIL（"例外登记已过期"）。
#
# 用法：cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_gate_inventory.cmake
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _root)
set(_tool "${_root}/cmake/scripts/HuayanGateInventory.cmake")
if(NOT EXISTS "${_tool}")
    message(FATAL_ERROR "缺少被测脚本：${_tool}")
endif()

set(_fx "${_root}/build/_tmp_gate_inventory_fx")
function(fresh_fixture)
    file(REMOVE_RECURSE "${_fx}")
    file(MAKE_DIRECTORY "${_fx}/cmake/scripts/tests")
    file(MAKE_DIRECTORY "${_fx}/tools/ai-governance")
    # 门禁注册点：两条注册 + 一条**注释里的示例**（不得被计入）
    file(WRITE "${_fx}/cmake/HuayanTestLabels.cmake"
"# 解析测试名：add_test(NAME <n> COMMAND ...) 与 add_test(<n> <cmd>...)。
add_test(NAME huayan.alpha
         COMMAND \"\${CMAKE_COMMAND}\"
                 \"-DHUAYAN_ROOT=\${CMAKE_SOURCE_DIR}\"
                 -P \"\${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanAlpha.cmake\")
add_test(NAME huayan.beta
         COMMAND \"\${CMAKE_COMMAND}\"
                 \"-DHUAYAN_ROOT=\${CMAKE_SOURCE_DIR}\"
                 -P \"\${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanBeta.cmake\")
")
    file(WRITE "${_fx}/cmake/scripts/HuayanAlpha.cmake" "message(NOTICE \"alpha\")\n")
    file(WRITE "${_fx}/cmake/scripts/HuayanBeta.cmake" "message(NOTICE \"beta\")\n")
    # 脚本测试清单：**末条与其右括号同行**（真实仓库即此形态）
    file(WRITE "${_fx}/cmake/scripts/tests/CMakeLists.txt"
"set(HUAYAN_SCRIPT_TESTS
    test_alpha
    test_beta)
foreach(_t IN LISTS HUAYAN_SCRIPT_TESTS)
    message(NOTICE \"\${_t}\")
endforeach()
")
    file(WRITE "${_fx}/cmake/scripts/tests/test_alpha.cmake" "message(NOTICE \"a\")\n")
    file(WRITE "${_fx}/cmake/scripts/tests/test_beta.cmake" "message(NOTICE \"b\")\n")
    file(WRITE "${_fx}/tools/ai-governance/check_alpha.py" "# governance asset\n")
    # 已登记例外路径必须在场（否则"例外登记过期"断言会失败）——置为空壳
    file(WRITE "${_fx}/cmake/scripts/tests/test_doc_links.cmake" "message(NOTICE \"stub\")\n")
    file(WRITE "${_fx}/cmake/scripts/tests/test_gate_inventory.cmake" "message(NOTICE \"stub\")\n")
    file(WRITE "${_fx}/cmake/scripts/tests/test_qml_style_scatter_equivalence.cmake" "message(NOTICE \"stub\")\n")
    file(WRITE "${_fx}/cmake/scripts/HuayanGateInventory.cmake" "message(NOTICE \"stub\")\n")
    # 已登记例外（commit B：huayan.validate-projects 需 Python/jsonschema）路径必须在场
    file(WRITE "${_fx}/cmake/scripts/HuayanValidateProjects.cmake" "message(NOTICE \"stub\")\n")
endfunction()

function(run_inv _extra _out_rc _out_text)
    execute_process(COMMAND "${CMAKE_COMMAND}" -DHUAYAN_ROOT=${_fx} ${_extra} -P "${_tool}"
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    set(${_out_rc} "${_rc}" PARENT_SCOPE)
    set(${_out_text} "${_o}${_e}" PARENT_SCOPE)
endfunction()

function(expect_contains _text _needle _what)
    string(FIND "${_text}" "${_needle}" _i)
    if(_i EQUAL -1)
        message(FATAL_ERROR "[FAIL] ${_what}：输出中未找到 `${_needle}`。\n---- 输出 ----\n${_text}")
    endif()
endfunction()

function(expect_fail _extra _needle _what)
    run_inv("${_extra}" _rc _out)
    if(_rc EQUAL 0)
        message(FATAL_ERROR "[FAIL] ${_what}：应以非零退出（断言未被触发）。\n${_out}")
    endif()
    expect_contains("${_out}" "${_needle}" "${_what}")
endfunction()

# ── T1/T2 派生与注释排除 ─────────────────────────────────────────────────────
fresh_fixture()
run_inv("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" _rc _out)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T1 干净夹具应通过，实际 rc=${_rc}\n${_out}")
endif()
expect_contains("${_out}" "gate|huayan.alpha|build|cmake/scripts/HuayanAlpha.cmake" "T1 门禁 alpha 派生")
expect_contains("${_out}" "gate|huayan.beta|build|cmake/scripts/HuayanBeta.cmake" "T1 门禁 beta 派生")
expect_contains("${_out}" "test|script-test_alpha|build|cmake/scripts/tests/test_alpha.cmake" "T1 脚本测试 alpha 派生")
expect_contains("${_out}" "test|script-test_beta|build|cmake/scripts/tests/test_beta.cmake" "T1 末条与 `)` 同行的列表项派生")
expect_contains("${_out}" "governance|tools/ai-governance/check_alpha.py|governance" "T1 治理侧资产派生")
expect_contains("${_out}" "build_gates=2|script_tests=2|governance=1|unclassified=0" "T1 计数准确")
string(FIND "${_out}" "script-test_foreach" _badtail)
if(NOT _badtail EQUAL -1)
    message(FATAL_ERROR "[FAIL] T1 清单**之后**的代码行被当成测试名（列表边界解析错误）")
endif()
string(FIND "${_out}" "gate|<n>" _bad)
if(NOT _bad EQUAL -1)
    message(FATAL_ERROR "[FAIL] T2 注释里的示例 `add_test(NAME <n>` 被误计为注册")
endif()
message(NOTICE "[OK]   T1/T2 清单派生（三类 + 计数 + 注释排除 + 列表边界）")

# ── T3 入口缺失 ⇒ FAIL ───────────────────────────────────────────────────────
file(WRITE "${_fx}/cmake/HuayanTestLabels.cmake"
"add_test(NAME huayan.alpha
         COMMAND \"\${CMAKE_COMMAND}\" -P \"\${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanAlpha.cmake\")
add_test(NAME huayan.ghost
         COMMAND \"\${CMAKE_COMMAND}\" -P \"\${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanGhost.cmake\")
")
expect_fail("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" "GI_ENTRY_MISSING" "T3 门禁入口缺失必须失败")
message(NOTICE "[OK]   T3 门禁入口缺失被拦下")

# ── T4 Python 调用 ⇒ FAIL ────────────────────────────────────────────────────
fresh_fixture()
file(APPEND "${_fx}/cmake/scripts/HuayanAlpha.cmake"
"find_program(_py NAMES python python3)\nif(_py)\n    message(NOTICE \"has py\")\nendif()\n")
expect_fail("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" "GI_UNREGISTERED_PYTHON" "T4 构建链 Python 调用必须失败")
message(NOTICE "[OK]   T4 构建链 Python 调用被拦下")

# ── T5 治理侧调用 ⇒ FAIL ─────────────────────────────────────────────────────
fresh_fixture()
file(APPEND "${_fx}/cmake/scripts/HuayanBeta.cmake"
"execute_process(COMMAND \"\${_py}\" \"\${HUAYAN_ROOT}/tools/ai-governance/check_alpha.py\")\n")
expect_fail("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" "GI_UNREGISTERED_GOV" "T5 治理侧调用必须失败")
message(NOTICE "[OK]   T5 治理侧调用被拦下")

# ── T6 脚本测试入口缺失 ⇒ FAIL ───────────────────────────────────────────────
fresh_fixture()
file(WRITE "${_fx}/cmake/scripts/tests/CMakeLists.txt"
"set(HUAYAN_SCRIPT_TESTS
    test_alpha
    test_missing)
")
expect_fail("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" "GI_TEST_ENTRY_MISSING] test=test_missing" "T6 脚本测试入口缺失必须失败")
message(NOTICE "[OK]   T6 脚本测试入口缺失被拦下")

# ── T7 例外登记制：已登记路径的 Python 调用不失败 ────────────────────────────
fresh_fixture()
file(APPEND "${_fx}/cmake/scripts/tests/test_doc_links.cmake"
"find_program(HUAYAN_PYTHON NAMES python python3)\n")
run_inv("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" _rc _out)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T7 已登记例外（test_doc_links.cmake）不应导致失败，rc=${_rc}\n${_out}")
endif()
expect_contains("${_out}" "[GI_EXCEPTION]" "T7 应显式披露所豁免的命中")
message(NOTICE "[OK]   T7 例外登记制生效（已登记项豁免且被披露）")

# ── T8 例外登记过期 ⇒ FAIL ───────────────────────────────────────────────────
fresh_fixture()
file(REMOVE "${_fx}/cmake/scripts/tests/test_doc_links.cmake")
expect_fail("-DHUAYAN_GATE_INVENTORY_ASSERT=ON" "GI_EXCEPTION_EXPIRED" "T8 例外登记过期必须失败")
message(NOTICE "[OK]   T8 例外登记过期被拦下")

file(REMOVE_RECURSE "${_fx}")
message(NOTICE "[OK]   gate-inventory 守卫测试全部通过（T1~T8）")
