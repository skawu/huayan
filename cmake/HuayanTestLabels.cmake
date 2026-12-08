# HuayanTestLabels.cmake — CTest 分层标签唯一事实源。
#
# 背景（#1194）：旧 Python 编排器的 unit / contract / integration 阶段执行
# `ctest -L <label>`，但仓库内没有任何测试设置过 LABELS，导致这三个阶段长期
# 匹配 0 个用例、静默通过（假绿）。纠偏后测试分层必须由 CMake 自己表达。
#
# 实现要点：CTest 的测试属性是**目录作用域**的——在顶层 CMakeLists 里对子目录
# 中 add_test() 注册的用例调用 set_tests_properties() 会直接报
# “Can not find test to add properties to”。CMake 3.28 才为
# set_property(TEST ... DIRECTORY <dir>) 提供跨目录写入，而本仓库最低要求是
# 3.22，不能因为打标签就抬高工具链门槛。因此这里改为**接管 add_test 命令**：
# 在任何 add_subdirectory() 之前安装一层同名包装，转发给内置的 _add_test 后，
# 立刻在“测试被定义的那个目录作用域”里补上 LABELS。副作用是任何新增测试都
# 自动落入分层，无法游离在门禁之外。
#
# 标签定义：
#   unit         纯函数级 / 单组件测试
#   contract     契约测试（schema wiring、接口契约）
#   integration  跨组件、端到端、网关与运行时桥接
#   smoke        安装 / 运行冒烟
#   benchmark    性能基准（默认不参与 verify 门禁）
#   boundary     Qt / 标准 C++ 源码树静态门禁
#   thirdparty   depends/ 下的第三方自带测试（不参与本项目门禁）
#
# 目录映射之外，测试 CMakeLists 可在 add_test() 之前写
#   set(HUAYAN_TEST_LABEL integration)
# 显式声明本目录的层级，优先级高于目录规则。

include_guard(GLOBAL)

# ── 目录 → 标签映射表（相对仓库根，最长前缀优先）─────────────
set(HUAYAN_TEST_LABEL_RULES
    "tests/unit|unit"
    "tests/v0_2|unit"
    "tests/assets|unit"
    "tests/iec61499|unit"
    "tests/rustfs|unit"
    "tests/gateways|integration"
    "tests/runtime_bridge|integration"
    "tests/runtime_e2e|integration"
    "tests/smoke|smoke"
    "tests/benchmark|benchmark"
    "services|unit"
    "depends|thirdparty"
    CACHE INTERNAL "Huayan CTest 目录分层规则"
)

# 名称中出现以下模式的测试一律归入 contract（优先于目录规则）。
set(HUAYAN_TEST_CONTRACT_PATTERN "schema_wiring|schema_contract|_schema$|_contract|contract_|Contract"
    CACHE INTERNAL "Huayan 契约测试命名模式"
)

# _huayan_resolve_test_label(<test-name> <out-var>)
#
# 依次按：显式 HUAYAN_TEST_LABEL > 契约命名 > 目录前缀 > 兜底 unit 解析标签。
function(_huayan_resolve_test_label _name _out)
    if(DEFINED HUAYAN_TEST_LABEL AND NOT HUAYAN_TEST_LABEL STREQUAL "")
        set(${_out} "${HUAYAN_TEST_LABEL}" PARENT_SCOPE)
        return()
    endif()

    file(RELATIVE_PATH _rel "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}")

    # 第三方目录不参与本项目分层，先行判定，避免其命名误入 contract。
    if(_rel MATCHES "^depends(/|$)")
        set(${_out} "thirdparty" PARENT_SCOPE)
        return()
    endif()

    if(_name MATCHES "${HUAYAN_TEST_CONTRACT_PATTERN}")
        set(${_out} "contract" PARENT_SCOPE)
        return()
    endif()

    set(_best "")
    set(_best_len 0)
    foreach(_pair IN LISTS HUAYAN_TEST_LABEL_RULES)
        string(REPLACE "|" ";" _kv "${_pair}")
        list(GET _kv 0 _prefix)
        list(GET _kv 1 _label)
        if(_rel STREQUAL _prefix OR _rel MATCHES "^${_prefix}/")
            string(LENGTH "${_prefix}" _len)
            if(_len GREATER _best_len)
                set(_best "${_label}")
                set(_best_len ${_len})
            endif()
        endif()
    endforeach()

    if(_best STREQUAL "")
        # 兜底：确保没有任何测试游离在 ctest -L 门禁之外。
        set(_best "unit")
    endif()
    set(${_out} "${_best}" PARENT_SCOPE)
endfunction()

# _huayan_record_test(<label> <test-name>)
#
# 记录到全局属性，供 huayan_test_label_summary() 汇总并落盘。
function(_huayan_record_test _label _name)
    get_property(_known GLOBAL PROPERTY HUAYAN_TEST_LABEL_SET)
    if(NOT "${_label}" IN_LIST _known)
        set_property(GLOBAL APPEND PROPERTY HUAYAN_TEST_LABEL_SET "${_label}")
    endif()
    set_property(GLOBAL APPEND PROPERTY HUAYAN_TEST_LABEL_${_label} "${_name}")
endfunction()

# huayan_enable_test_labeling()
#
# 必须在 enable_testing() 之后、任何 add_subdirectory() 之前调用。
function(huayan_enable_test_labeling)
    set_property(GLOBAL PROPERTY HUAYAN_TEST_LABELING_ACTIVE ON)
    message(STATUS "Huayan: CTest 分层标签已启用（add_test 自动打标）。")
endfunction()

# ── add_test 包装：在定义现场补标签 ─────────────────────────
# 说明：CMake 允许覆盖内置命令，原命令以下划线前缀（_add_test）继续可用。
# include_guard(GLOBAL) 保证本文件只被解析一次，不会出现自递归。
# 仓库内所有 add_test() 调用均为 `NAME <n> COMMAND <t>` 或位置参数形式，
# 参数中不含分号与空串，因此 ${ARGV} 透传是安全的。
function(add_test)
    _add_test(${ARGV})

    get_property(_active GLOBAL PROPERTY HUAYAN_TEST_LABELING_ACTIVE)
    if(NOT _active)
        return()
    endif()

    # 解析测试名：add_test(NAME <n> COMMAND ...) 与 add_test(<n> <cmd>...)。
    list(GET ARGV 0 _first)
    if(_first STREQUAL "NAME")
        list(LENGTH ARGV _argc)
        if(_argc LESS 2)
            return()
        endif()
        list(GET ARGV 1 _name)
    else()
        set(_name "${_first}")
    endif()

    if(_name STREQUAL "")
        return()
    endif()

    _huayan_resolve_test_label("${_name}" _label)
    set_tests_properties("${_name}" PROPERTIES LABELS "${_label}")
    _huayan_record_test("${_label}" "${_name}")
endfunction()

# huayan_register_source_gates()
#
# 把源码树静态门禁注册成 CTest 用例，使其可通过 `ctest -L boundary` 运行，
# 不再依赖外部编排器进程。
function(huayan_register_source_gates)
    set(HUAYAN_TEST_LABEL "boundary")

    # 传入 HUAYAN_SCOPE：边界报告需要记录是哪一次 Scope 扫描产出的结果。
    # 报告路径用脚本默认值 build/reports/boundary-report.json，与 latest.json、
    # install-report.json 同一目录，保持报告族路径一致。
    add_test(NAME huayan.boundary
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     "-DHUAYAN_VERIFY_MODE=boundary"
                     "-DHUAYAN_SCOPE=${HUAYAN_SCOPE}"
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanVerify.cmake")

    # 说明：文本编码 / 乱码门禁不在此注册。它是文档治理资产
    # （tools/ai-governance/check_text_encoding.py），由治理侧与 CI 直接执行，
    # 构建链不重复实现，详见 cmake/scripts/HuayanVerify.cmake 头部说明。
    #
    # QML 散值门禁（`设计系统.md:98` 的实现；裁定 D120-a=A）**在此注册**，因为它是
    # **构建体系原生实现**（`cmake/scripts/HuayanQmlStyleScatter.cmake`，不调用 Python），
    # 与治理侧 Python 版（`tools/ai-governance/check_qml_style_scatter.py`）**共用同一基线**
    # `tools/ai-governance/qml_style_scatter_baseline.json`、只挡新增。
    # 与上文编码门禁先例的**理由差异**：编码门禁依赖 Unicode 字符类正则，CMake `string(REGEX)`
    # 按字节匹配、**无法等价表达**；而散值门禁的规则是**纯 ASCII 可精确表达**的
    # （`#[0-9A-Fa-f]{6}\b` 的无损推导见该脚本头部），故不存在"低保真第二实现"问题。
    # 等价性由脚本测试 `script-test_qml_style_scatter_equivalence` 在**同一真实源码树**上
    # 逐文件比对两实现计数，以及在合成夹具上比对边界语义（7 位串 / 后接字词字符 / 相邻色值等）。
    add_test(NAME huayan.qml-style-scatter
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanQmlStyleScatter.cmake")

    # 设计令牌**受控迁移**工具（裁定 D120-b=A：与 P2 同归构建体系；`HuayanTokenConsistency.cmake`
    # 头部声明"改写属另案"即本项）。此处**只跑报告模式**（只读）：① 打印每处散值点的同值令牌
    # 候选集（前景族/底面族分开）；② 与散值门禁基线**逐项对齐**（sites/files 必须相等 ⇒ 两侧不发散）。
    # **不改写任何源码**：改写须显式给出映射表（`-DHUAYAN_TOKEN_MIGRATE_MODE=apply
    # -DHUAYAN_TOKEN_MIGRATE_MAP=<file>`）——"值 → 令牌"非单射（实测 21 处同值点**全部为多
    # 候选**，另 12 处无同值令牌），按值自动改写必然猜错语义。
    add_test(NAME huayan.token-migrate
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     -DHUAYAN_TOKEN_MIGRATE_ASSERT=ON
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanTokenMigrate.cmake")

    # 门禁清单（P3）：把"有哪些门禁 · 归属哪一侧 · 入口是什么"变成**可派生、可校验**的事实源，
    # 并**守住治理边界**——构建链不得依赖 Python、不得执行 `tools/ai-governance/*`（既有张力以
    # 「例外登记制」显式登记并披露，新增一律拦下）。派生自注册点 ⇒ 不存在"清单与事实漂移"。
    add_test(NAME huayan.gate-inventory
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     -DHUAYAN_GATE_INVENTORY_ASSERT=ON
                     -DHUAYAN_GATE_INVENTORY_EXPECT_CANONICAL=ON
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanGateInventory.cmake")

    # QML 静态检查门禁（qmllint；裁定 D121-a=A）。**只对声明使用 Qt 的 Scope 注册**
    # （required/mixed；forbidden 的纯 C++ Scope 不需要 qmllint）。
    # 规则集限定为"不依赖类型解析"的类别（排除缺 `.qmltypes` 造成的 missing-property/
    # unresolved-type/import 伪报族与纯风格 unqualified），按存量基线
    # `cmake/qml_lint_baseline.json` 只挡新增。见 cmake/scripts/HuayanQmlLint.cmake。
    set(_hy_qt_usage "${HUAYAN_SCOPE_QT_USAGE_${HUAYAN_SCOPE}}")
    if(_hy_qt_usage STREQUAL "required" OR _hy_qt_usage STREQUAL "mixed" OR
       (NOT DEFINED HUAYAN_SCOPE AND HUAYAN_HAS_QT))
        # qmllint 路径：优先由 Qt6_DIR 推导（<qt>/lib/cmake/Qt6 ⇒ <qt>/bin/qmllint[.exe]）；
        # 推导失败则由门禁脚本再从子进程 PATH 查找（doctor 已把 Qt Kit bin 注入）。
        set(_hy_qmllint "")
        if(DEFINED Qt6_DIR AND NOT Qt6_DIR STREQUAL "")
            get_filename_component(_hy_qt_root "${Qt6_DIR}/../../.." ABSOLUTE)
            if(EXISTS "${_hy_qt_root}/bin/qmllint.exe")
                set(_hy_qmllint "${_hy_qt_root}/bin/qmllint.exe")
            elseif(EXISTS "${_hy_qt_root}/bin/qmllint")
                set(_hy_qmllint "${_hy_qt_root}/bin/qmllint")
            endif()
        endif()
        add_test(NAME huayan.qml-lint
                 COMMAND "${CMAKE_COMMAND}"
                         "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                         "-DHUAYAN_QMLLINT=${_hy_qmllint}"
                         -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanQmlLint.cmake")
    endif()

    # 设计令牌一致性门禁（裁定 D122-a=A）：三宿主同值（`page*`/`state*`/`chart*`）· 引用可解析
    # （`HyThemeTokens.x` 等 F7 同类缺陷）· 命名与族完整性。**只读、无批量改写能力**；
    # 纯源码树静态检查（不需要 Qt 工具）⇒ 与 `huayan.boundary` 一样对各 Scope 无条件注册。
    add_test(NAME huayan.token-consistency
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanTokenConsistency.cmake")

    # 工程数据 / 契约门禁（label: validate）：验证 .hy 工业工程可解析、canonical
    # 严格通过 project-document.schema.json（契约 1.0.0）、legacy 结构完整。
    # 刻意 label=validate，**不参与** verify 的 unit/contract/integration/boundary
    # 阶段（保持 CMake 原生 verify 链不依赖 Python，符合 D11）；由 CI / `ctest -L validate`
    # 显式执行。Python 依赖已在 HuayanGateInventory.cmake 的 _GI_ALLOW 登记披露。
    set(HUAYAN_TEST_LABEL "validate")
    add_test(NAME huayan.validate-projects
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanValidateProjects.cmake")

    # Designer headless 自动化门禁（label: validate）：验证 Designer 的
    # `--automation-open X --automation-save Y` 在 offscreen 下确实落盘且产物为合法
    # canonical 文档（回归 #2991 早期「headless 下不落盘」演示缺口）。纯 CMake 实现
    # （file(READ)+string(FIND) 校验 canonical 标记），**不依赖 Python**；若当前 Scope
    # 未构建 Designer 则 SKIP（exit 0），不影响跨 Scope 的 verify 收敛。
    add_test(NAME huayan.validate-designer-automation
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_SOURCE_DIR}"
                     "-DHUAYAN_BUILD_BIN=${CMAKE_BINARY_DIR}"
                     -P "${CMAKE_SOURCE_DIR}/cmake/scripts/HuayanValidateDesignerAutomation.cmake")
endfunction()

# huayan_test_label_summary()
#
# 在所有 add_subdirectory() 之后调用：打印分层统计并把结果写入
# ${CMAKE_BINARY_DIR}/huayan-test-labels.json，供 verify / release 报告引用。
function(huayan_test_label_summary)
    get_property(_labels GLOBAL PROPERTY HUAYAN_TEST_LABEL_SET)
    if(NOT _labels)
        message(WARNING
            "Huayan: 当前 Scope 未注册任何 CTest 用例，"
            "ctest -L 将匹配 0 个测试。")
        file(WRITE "${CMAKE_BINARY_DIR}/huayan-test-labels.json" "{}\n")
        return()
    endif()

    list(SORT _labels)
    set(_json "{")
    set(_total 0)
    set(_first ON)
    set(_summary "")
    foreach(_label IN LISTS _labels)
        get_property(_tests GLOBAL PROPERTY HUAYAN_TEST_LABEL_${_label})
        list(SORT _tests)
        list(LENGTH _tests _n)
        math(EXPR _total "${_total} + ${_n}")
        list(APPEND _summary "${_label}=${_n}")

        if(_first)
            set(_first OFF)
        else()
            string(APPEND _json ",")
        endif()
        string(APPEND _json "\n  \"${_label}\": [")
        set(_inner ON)
        foreach(_t IN LISTS _tests)
            if(_inner)
                set(_inner OFF)
            else()
                string(APPEND _json ",")
            endif()
            string(APPEND _json "\n    \"${_t}\"")
        endforeach()
        string(APPEND _json "\n  ]")
    endforeach()
    string(APPEND _json "\n}\n")

    file(WRITE "${CMAKE_BINARY_DIR}/huayan-test-labels.json" "${_json}")

    string(REPLACE ";" " " _summary_text "${_summary}")
    message(STATUS "Huayan: CTest 分层标签共 ${_total} 个用例（${_summary_text}）。")
endfunction()
