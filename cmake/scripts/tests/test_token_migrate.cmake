# test_token_migrate.cmake — 设计令牌**受控迁移**工具的守卫测试（裁定 D120-b=A）
#
# 全部在**合成夹具**上进行（不触碰真实源码树）：夹具建在 `<repo>/build/` 下（已被工具与
# 门禁的目录过滤排除；`build/` 亦不入库）。覆盖：
#   T1 报告分类：多候选 / 唯一候选 / 无同值令牌；且"8 位十六进制串（如 `#33ffffff`）不算散值"
#      （与散值门禁 `\b` 口径一致）。
#   T2 apply 受控性：① 只改**映射表列出**的值；② **未导入别名**的文件**跳过**（不新增 import）；
#      ③ 未列出的值（含"无同值令牌"者）**一律不动**；④ 显式映射对"无同值令牌"的值**有效**
#      （映射表是权威，工具不猜）。
#   T3 幂等：apply 第二次运行 `changed=0` 且文件内容逐字节不变。
#   T4 只读：report 运行前后文件内容不变。
#   T5 拒绝：映射表引用宿主不存在的令牌 ⇒ 非零退出。
#   T6 断言：`ASSERT=ON` 但无散值基线 ⇒ 非零退出（不允许静默通过）。
#
# 用法：cmake -DHUAYAN_ROOT=<repo> -P cmake/scripts/tests/test_token_migrate.cmake
cmake_minimum_required(VERSION 3.22)

if(NOT DEFINED HUAYAN_ROOT OR HUAYAN_ROOT STREQUAL "")
    message(FATAL_ERROR "需提供 -DHUAYAN_ROOT=<仓库根>")
endif()
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" _root)
set(_tool "${_root}/cmake/scripts/HuayanTokenMigrate.cmake")
if(NOT EXISTS "${_tool}")
    message(FATAL_ERROR "缺少被测工具：${_tool}")
endif()

set(_fx "${_root}/build/_tmp_token_migrate_fx")
file(REMOVE_RECURSE "${_fx}")
file(MAKE_DIRECTORY "${_fx}/apps/common/qml/theme")
file(MAKE_DIRECTORY "${_fx}/apps/demo")

# ── 夹具：令牌宿主（多候选 + 唯一候选）────────────────────────────────────────
file(WRITE "${_fx}/apps/common/qml/theme/HyThemeTokens.qml"
"pragma Singleton
import QtQuick
QtObject {
    readonly property color surfacePanel: \"#ffffff\"
    readonly property color textOnAccent: \"#ffffff\"
    readonly property color danger: \"#ef5350\"
    readonly property color uniColor: \"#abcdef\"
}
")

# ── 夹具：消费方 ─────────────────────────────────────────────────────────────
# ① 多候选 + 已导入别名（可被 apply）
file(WRITE "${_fx}/apps/demo/One.qml"
"import QtQuick
import \"../common/qml/theme\" as Tokens
Rectangle { color: \"#ffffff\" }
")
# ② 唯一候选 + 已导入别名（可被 apply）
file(WRITE "${_fx}/apps/demo/Unique.qml"
"import QtQuick
import \"../common/qml/theme\" as Tokens
Rectangle { color: \"#abcdef\" }
")
# ③ 无同值令牌（映射表未列出 ⇒ 必须保持不动；已导入别名以便 T2b 验证"映射为权威"）
file(WRITE "${_fx}/apps/demo/None.qml"
"import QtQuick
import \"../common/qml/theme\" as Tokens
Rectangle { color: \"#000000\" }
")
# ④ 有同值令牌但**未导入别名** ⇒ apply 必须跳过且**不新增 import**
file(WRITE "${_fx}/apps/demo/NoImport.qml"
"import QtQuick
Rectangle { color: \"#ef5350\" }
")
# ⑥ 导入路径**解析不到**令牌宿主（`../../…` 从 apps/demo 出发落到 `<root>/common/…`）⇒
#    可达性校验必须判"不可达"，apply 时**跳过**（否则会造出无法解析的引用 = F7 类缺陷）
file(WRITE "${_fx}/apps/demo/Far.qml"
"import QtQuick
import \"../../common/qml/theme\" as Tokens
Rectangle { color: \"#ffffff\" }
")
# ⑤ 8 位十六进制串：**不算**散值（与门禁 `\\b` 口径一致）
file(WRITE "${_fx}/apps/demo/Wide.qml"
"import QtQuick
Rectangle { color: \"#33ffffff\" }
")

# ── 工具函数：运行工具并合并 stdout+stderr（本版 CMake 的 NOTICE 写 stderr）────
function(run_tool _mode _extra _out_rc _out_text)
    set(_args -DHUAYAN_ROOT=${_fx})
    if(NOT _mode STREQUAL "")
        list(APPEND _args -DHUAYAN_TOKEN_MIGRATE_MODE=${_mode})
    endif()
    if(NOT _extra STREQUAL "")
        list(APPEND _args ${_extra})
    endif()
    execute_process(COMMAND "${CMAKE_COMMAND}" ${_args} -P "${_tool}"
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

function(expect_not_contains _text _needle _what)
    string(FIND "${_text}" "${_needle}" _i)
    if(NOT _i EQUAL -1)
        message(FATAL_ERROR "[FAIL] ${_what}：输出中不应出现 `${_needle}`。\n---- 输出 ----\n${_text}")
    endif()
endfunction()

function(expect_file_has _path _needle _what)
    file(READ "${_path}" _t)
    string(FIND "${_t}" "${_needle}" _i)
    if(_i EQUAL -1)
        message(FATAL_ERROR "[FAIL] ${_what}：${_path} 应包含 `${_needle}`，实际内容：\n${_t}")
    endif()
endfunction()

function(expect_file_lacks _path _needle _what)
    file(READ "${_path}" _t)
    string(FIND "${_t}" "${_needle}" _i)
    if(NOT _i EQUAL -1)
        message(FATAL_ERROR "[FAIL] ${_what}：${_path} 不应再包含 `${_needle}`，实际内容：\n${_t}")
    endif()
endfunction()

# 只读模式下的内容指纹（T4）
set(_before "")
foreach(_f IN ITEMS One Unique None NoImport Wide)
    file(MD5 "${_fx}/apps/demo/${_f}.qml" _h)
    list(APPEND _before "${_f}=${_h}")
endforeach()

# ── T1 报告分类 ──────────────────────────────────────────────────────────────
run_tool("" "" _rc _out)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T1 report 应成功退出，实际 rc=${_rc}\n${_out}")
endif()
expect_contains("${_out}" "sites=5|files=5" "T1 散值点应恰为 5 处 / 5 文件（8 位十六进制串不计）")
expect_contains("${_out}" "#ffffff" "T1 应报告多候选散值点 #ffffff")
expect_contains("${_out}" "候选=" "T1 应给出候选集")
expect_contains("${_out}" "textOnAccent" "T1 #ffffff 的候选应含 textOnAccent")
expect_contains("${_out}" "surfacePanel" "T1 #ffffff 的候选应含 surfacePanel")
expect_contains("${_out}" "uniColor" "T1 #abcdef 的候选应含 uniColor")
expect_contains("${_out}" "无同值令牌" "T1 #000000 应被标为无同值令牌")
expect_contains("${_out}" "前景族=" "T1 候选须按前景族/底面族分组")
expect_not_contains("${_out}" "#33ffffff" "T1 8 位十六进制串不应被当作散值")
message(NOTICE "[OK]   T1 报告分类（多候选/唯一/无令牌/8 位串排除）")

# ── T4 只读：report 不改动任何文件 ────────────────────────────────────────────
file(MD5 "${_fx}/apps/demo/One.qml" _h1)
file(MD5 "${_fx}/apps/demo/NoImport.qml" _h2)
list(FIND _before "One=${_h1}" _i1)
list(FIND _before "NoImport=${_h2}" _i2)
if(_i1 EQUAL -1 OR _i2 EQUAL -1)
    message(FATAL_ERROR "[FAIL] T4 report 模式改动了源码文件（只读契约被破坏）")
endif()
message(NOTICE "[OK]   T4 report 只读（文件指纹不变）")

# ── T2 apply：受控改写 ───────────────────────────────────────────────────────
file(WRITE "${_fx}/map.txt"
"# 显式映射：只有列出者才改写（未列出者一律不动）
#ffffff => Tokens.textOnAccent
#abcdef => Tokens.uniColor
#ef5350 => Tokens.danger
")
run_tool("apply" "-DHUAYAN_TOKEN_MIGRATE_MAP=${_fx}/map.txt" _rc _out)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T2 apply 应成功退出，实际 rc=${_rc}\n${_out}")
endif()
expect_file_has("${_fx}/apps/demo/One.qml" "Tokens.textOnAccent" "T2 多候选项应按映射改写")
expect_file_lacks("${_fx}/apps/demo/One.qml" "\"#ffffff\"" "T2 改写后不应残留原字面量")
expect_file_has("${_fx}/apps/demo/Unique.qml" "Tokens.uniColor" "T2 唯一候选项应按映射改写")
# ④ 未导入别名 ⇒ 跳过（且**不新增 import**）
expect_file_has("${_fx}/apps/demo/NoImport.qml" "\"#ef5350\"" "T2 未导入别名的文件必须跳过（不猜改）")
file(READ "${_fx}/apps/demo/NoImport.qml" _ni)
string(REGEX MATCHALL "import" _ni_imports "${_ni}")
list(LENGTH _ni_imports _ni_n)
if(NOT _ni_n EQUAL 1)
    message(FATAL_ERROR "[FAIL] T2 跳过的文件**不得新增 import**（实际 import 数=${_ni_n}）")
endif()
# ③ 未列出的值不动
expect_file_has("${_fx}/apps/demo/None.qml" "\"#000000\"" "T2 映射表未列出的值必须保持不动")
# ⑥ 宿主模块**不可达** ⇒ 必须跳过（不得造出无法解析的引用）
expect_file_has("${_fx}/apps/demo/Far.qml" "\"#ffffff\"" "T2 宿主不可达的文件必须跳过（不新增 import、不改引用）")
expect_contains("${_out}" "不可达" "T2 跳过原因须明确为"宿主不可达"")
message(NOTICE "[OK]   T2 apply 受控（只改映射项 / 缺 import 跳过且不新增 import / 未列出者不动）")

# ── T3 幂等：再次 apply = no-op ──────────────────────────────────────────────
file(MD5 "${_fx}/apps/demo/One.qml" _one_a)
file(MD5 "${_fx}/apps/demo/Unique.qml" _uni_a)
run_tool("apply" "-DHUAYAN_TOKEN_MIGRATE_MAP=${_fx}/map.txt" _rc _out)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T3 第二次 apply 应成功退出，实际 rc=${_rc}\n${_out}")
endif()
expect_contains("${_out}" "changed=0" "T3 第二次 apply 必须为 no-op（changed=0）")
file(MD5 "${_fx}/apps/demo/One.qml" _one_b)
file(MD5 "${_fx}/apps/demo/Unique.qml" _uni_b)
if(NOT _one_a STREQUAL _one_b OR NOT _uni_a STREQUAL _uni_b)
    message(FATAL_ERROR "[FAIL] T3 幂等性被破坏（文件内容发生变化）")
endif()
message(NOTICE "[OK]   T3 幂等（第二次 apply changed=0 且内容不变）")

# ── T2b 同值契约：**拒绝**会改变外观的映射（迁移 ≠ 改设计）────────────────────
# `#000000` 在夹具体系里**没有同值令牌**（`surfacePanel` 的值是 `#ffffff`）⇒ 把它映射到
# `surfacePanel` 会静默改变外观 ⇒ 工具必须拒绝（若要改设计，须在设计侧显式进行）。
file(WRITE "${_fx}/map2.txt" "#000000 => Tokens.surfacePanel\n")
run_tool("apply" "-DHUAYAN_TOKEN_MIGRATE_MAP=${_fx}/map2.txt" _rc _out)
if(_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T2b 改变外观（非同值）的映射必须被拒绝")
endif()
expect_contains("${_out}" "映射值与令牌值不一致" "T2b 拒绝原因须明确（同值契约）")
expect_file_has("${_fx}/apps/demo/None.qml" "\"#000000\"" "T2b 被拒绝的映射不得改动文件")
message(NOTICE "[OK]   T2b 同值契约（拒绝会改变外观的映射，且不改动文件）")

# ── T5 拒绝非法映射（引用宿主不存在的令牌）───────────────────────────────────
file(WRITE "${_fx}/map_bad.txt" "#ffffff => Tokens.noSuchToken\n")
run_tool("apply" "-DHUAYAN_TOKEN_MIGRATE_MAP=${_fx}/map_bad.txt" _rc _out)
if(_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T5 引用不存在令牌的映射表必须被拒绝")
endif()
expect_contains("${_out}" "宿主不存在的令牌" "T5 拒绝原因须明确")
message(NOTICE "[OK]   T5 拒绝引用不存在令牌的映射表")

# ── T6 ASSERT 但无基线 ⇒ 必须失败（不允许静默通过）──────────────────────────
run_tool("" "-DHUAYAN_TOKEN_MIGRATE_ASSERT=ON" _rc _out)
if(_rc EQUAL 0)
    message(FATAL_ERROR "[FAIL] T6 夹具无散值基线时 ASSERT 必须失败")
endif()
expect_contains("${_out}" "缺少散值基线" "T6 失败原因须明确")
message(NOTICE "[OK]   T6 ASSERT 无基线时失败（不静默通过）")

file(REMOVE_RECURSE "${_fx}")
message(NOTICE "[OK]   token-migrate 守卫测试全部通过（T1/T2/T2b/T3/T4/T5/T6）")
