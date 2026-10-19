# TD-16 / #2719：假绿门禁 —— 测试不得依赖"编译掉即恒真"的断言或恒真占位断言。
#
# 背景（#2719 Source/evidence）：仓库内存在两类假绿：
#   ① 使用 C `assert()` 的 CTest 用例：在 `NDEBUG`（Release）下断言被编译掉，
#      若测试尾部恒 `return 0`，则退化为**无条件 PASS**；
#   ② 恒真占位断言（`check(true, ...)` / `QVERIFY(true)`）：无论被测契约是否被破坏都 PASS
#      （例如"扫描集合为空"时仍谎报"无遗留回退入口"）。
#
# 判定规则：
#   - 扫描范围：`<root>/tests/**/*.cpp`、`<root>/apps/*/tests/**/*.cpp` 与
#     `<root>/services/*/tests/**/*.cpp`（R1 / #2719：service test 不得逃过 0-tolerance gate）；
#   - 违规类型：
#       assert-call      —— 行首为 `assert(`（NDEBUG 下失效）；
#       placeholder-true —— `check(true` / `QVERIFY(true` / `QVERIFY2(true` / `assert(true`；
#   - 允许清单 = 基线文件 `false-green-baseline.txt`（行格式：`<相对路径> <类型> <允许数>`），
#     其条目为**存量已登记项**（各自有处置去向），用于避免一次性大改；
#   - **不允许增长**：任一 (文件, 类型) 的实际数量 > 基线 ⇒ 失败（新增假绿立即拦截）；
#     基线未收录的 (文件, 类型) 视为允许 0；
#   - 基线条目数量下降（存量被修好）视为通过，不报"陈旧条目"（避免跨 PR 强耦合）。
#
# 用法：cmake -DHUAYAN_ROOT=<repo root> -P test_no_false_green.cmake

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "[FAIL] HUAYAN_ROOT 未定义（应为仓库根）")
endif()

# 规范化仓库根：注册侧传入的是 `<script dir>/../../..`，含 `..`；若不解析，
# `file(RELATIVE_PATH)` 会产出带 `..` 的相对路径，导致基线键无法匹配（误报违规）。
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" REALPATH)

set(_baseline_file "${CMAKE_CURRENT_LIST_DIR}/false-green-baseline.txt")

# ── 收集被扫描的测试源文件 ───────────────────────────────────────────────
set(_sources "")
file(GLOB_RECURSE _tests_sources "${HUAYAN_ROOT}/tests/*.cpp")
list(APPEND _sources ${_tests_sources})

file(GLOB _apps "${HUAYAN_ROOT}/apps/*")
foreach(_app IN LISTS _apps)
    if(IS_DIRECTORY "${_app}/tests")
        file(GLOB_RECURSE _app_sources "${_app}/tests/*.cpp")
        list(APPEND _sources ${_app_sources})
    endif()
endforeach()

# R1 (#2719): also scan service tests so their false-green cannot escape the 0-tolerance gate.
file(GLOB_RECURSE _svc_sources "${HUAYAN_ROOT}/services/*/tests/*.cpp")
list(APPEND _sources ${_svc_sources})

list(LENGTH _sources _source_count)
if(_source_count EQUAL 0)
    message(FATAL_ERROR "[FAIL] 未扫描到任何测试源文件 —— 扫描范围错误（不把'空扫描'当成通过）")
endif()

# ── 读取基线 ─────────────────────────────────────────────────────────────
set(_base_keys "")
if(EXISTS "${_baseline_file}")
    file(STRINGS "${_baseline_file}" _base_lines)
    foreach(_line IN LISTS _base_lines)
        string(STRIP "${_line}" _line)
        if(_line STREQUAL "" OR _line MATCHES "^#")
            continue()
        endif()
        if(NOT _line MATCHES "^[^ ]+\\.cpp (assert-call|placeholder-true) [0-9]+$")
            # 非数据行（注释/说明/被 list 切分产生的碎片）一律跳过：
            # 基线解析必须容错，否则门禁自身会成为脆弱环节。
            continue()
        endif()
        string(REPLACE " " ";" _parts "${_line}")
        list(GET _parts 0 _bpath)
        list(GET _parts 1 _bkind)
        list(GET _parts 2 _bcount)
        set("_base_${_bpath}__${_bkind}" "${_bcount}")
        list(APPEND _base_keys "${_bpath}__${_bkind}")
    endforeach()
endif()

# ── 逐文件计数 ───────────────────────────────────────────────────────────
set(_violations "")
set(_scanned 0)

foreach(_file IN LISTS _sources)
    file(RELATIVE_PATH _rel "${HUAYAN_ROOT}" "${_file}")
    string(REPLACE "\\" "/" _rel "${_rel}")
    file(STRINGS "${_file}" _lines)
    set(_count_assert 0)
    set(_count_placeholder 0)

    foreach(_line IN LISTS _lines)
        # 注释容忍：先剥离本行的 `//` 注释尾再匹配 —— 否则"说明旧实现是占位"这类注释
        # 会被误判为违规（已知局限：C 块注释 /* */ 未剥离）。
        string(REGEX REPLACE "//.*$" "" _code "${_line}")
        string(STRIP "${_code}" _code)
        if(_code STREQUAL "")
            continue()
        endif()
        if(_code MATCHES "^assert\\(")
            math(EXPR _count_assert "${_count_assert} + 1")
        endif()
        if(_code MATCHES "check[ \t]*\\([ \t]*true"
           OR _code MATCHES "QVERIFY2?[ \t]*\\([ \t]*true"
           OR _code MATCHES "assert\\([ \t]*true")
            math(EXPR _count_placeholder "${_count_placeholder} + 1")
        endif()
    endforeach()

    math(EXPR _scanned "${_scanned} + 1")

    foreach(_pair "assert-call;${_count_assert}" "placeholder-true;${_count_placeholder}")
        string(REPLACE ";" ";" _pair "${_pair}")
        list(GET _pair 0 _kind)
        list(GET _pair 1 _count)
        if(_count GREATER 0)
            set(_allowed 0)
            if(DEFINED "_base_${_rel}__${_kind}")
                set(_allowed "${_base_${_rel}__${_kind}}")
            endif()
            if(_count GREATER _allowed)
                list(APPEND _violations "${_rel} [${_kind}] actual=${_count} allowed=${_allowed}")
            endif()
        endif()
    endforeach()
endforeach()

# ── 结论 ─────────────────────────────────────────────────────────────────
if(_violations)
    message(FATAL_ERROR
        "[FAIL] 检测到 **新增** 假绿模式（NDEBUG 下失效的 assert 或恒真占位断言）：\n"
        "  ${_violations}\n"
        "  处置要求（#2719 scope 3）：改为可判失败的显式断言（逐条 check + 失败计数 + 非零退出），"
        "或提供真实契约断言；不得以恒真占位充数。")
endif()

message(NOTICE
    "[OK] 假绿门禁通过：扫描 ${_scanned} 个测试源文件；"
    "未检测到超出基线的 assert/占位断言（基线：${_baseline_file}）。")
