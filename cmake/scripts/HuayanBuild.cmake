# HuayanBuild.cmake — 统一构建调度器（CMake Script Mode）
#
# 由根 build.cmd 调用：Windows 使用 `build.cmd`，POSIX 使用同一文件 `./build.cmd`。
# 本脚本是 Python 编排器（tools/build/huayan_build/orchestrator.py）的原生替代，
# 只使用 CMake / CTest / CPack 原生能力，不调用 Python、PowerShell 或包管理器。
#
# 输入变量：
#   HUAYAN_ACTION     doctor | dev | test | verify | release | clean
#   HUAYAN_ROOT       仓库根目录
#   HUAYAN_SCOPE      构建范围（默认 desktop-core，release 默认 full-platform）
#   HUAYAN_CONFIG     Debug | Release（默认按 action 推断）
#   HUAYAN_PLATFORM   win-msvc | win-mingw | linux-gcc（默认按宿主推断）
#   HUAYAN_PRESET     直接指定 preset，覆盖 platform/config/scope 组合
#   HUAYAN_QT_PREFIX  Qt 6.12.1 前缀目录
#   HUAYAN_TARGET     dev 专用：仅编译指定 Scope 产品目标（不安装或测试）
#   HUAYAN_JOBS       并行任务数
#   HUAYAN_VERBOSE    ON | OFF
#   HUAYAN_DIAGNOSE  ON | OFF（#2267 B3：一等诊断模式 = 单线程 + 强制 verbose）
#   HUAYAN_TEST_LABEL unit | contract | integration | boundary（仅 test 动作使用，默认 unit）

cmake_minimum_required(VERSION 3.22)

# ── 0. 前置校验 ─────────────────────────────────────────────────────────────
if(CMAKE_VERSION VERSION_LESS "3.22")
    message(FATAL_ERROR
        "[FAIL] 需要 CMake 3.22 或更高版本（当前 ${CMAKE_VERSION}）。\n"
        "       Huayan 最低 Linux 开发环境基线为 Ubuntu 22.04 LTS / CMake 3.22。")
endif()

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "[FAIL] 未提供 HUAYAN_ROOT。请通过根 build.cmd 调用本脚本。")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

if(NOT DEFINED HUAYAN_ACTION)
    set(HUAYAN_ACTION "dev")
endif()

if(NOT DEFINED HUAYAN_VERBOSE)
    set(HUAYAN_VERBOSE OFF)
endif()

if(NOT DEFINED HUAYAN_TEST_LABEL OR HUAYAN_TEST_LABEL STREQUAL "")
    set(HUAYAN_TEST_LABEL "unit")
endif()

# #2267 B3：诊断模式统一收敛为"单线程 + 强制详细命令"——单线程消除并发输出交错
# 噪声，verbose 让 cmake --build 透出 exact compiler/link 命令。显式 --jobs 在
# 诊断模式下让位（诊断优先），其余行为与普通构建完全一致。
if(NOT DEFINED HUAYAN_DIAGNOSE)
    set(HUAYAN_DIAGNOSE OFF)
endif()
if(HUAYAN_DIAGNOSE STREQUAL "ON")
    set(HUAYAN_VERBOSE ON)
    set(HUAYAN_JOBS "1")
endif()

list(APPEND CMAKE_MODULE_PATH "${HUAYAN_ROOT}/cmake" "${HUAYAN_ROOT}/cmake/scripts")

include("${HUAYAN_ROOT}/cmake/scope-targets.cmake")
include("${HUAYAN_ROOT}/cmake/HuayanTestLabels.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanDoctor.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanVerify.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanSmoke.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanReport.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanPreset.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanCiMsvcCache.cmake")

# ── 0.5 外部工具定位（Script Mode 兼容）─────────────────────────────────────
# CMake Script Mode（`cmake -P`）不调用 project()，因此 CMAKE_CTEST_COMMAND /
# CMAKE_CPACK_COMMAND 不会由 CMake 自动设置。这里统一解析为可用命令，
# 确保守卫与 release 阶段在 Script Mode 下也能调用 ctest / cpack。
if(DEFINED CMAKE_CTEST_COMMAND AND CMAKE_CTEST_COMMAND)
    set(CTEST_COMMAND "${CMAKE_CTEST_COMMAND}")
else()
    get_filename_component(_hy_cm_bin "${CMAKE_COMMAND}" DIRECTORY)
    find_program(CTEST_COMMAND NAMES ctest HINTS "${_hy_cm_bin}")
    if(NOT CTEST_COMMAND)
        set(CTEST_COMMAND "ctest")  # 最终回退到 PATH
    endif()
endif()

if(DEFINED CMAKE_CPACK_COMMAND AND CMAKE_CPACK_COMMAND)
    set(CPACK_COMMAND "${CMAKE_CPACK_COMMAND}")
else()
    get_filename_component(_hy_cp_bin "${CMAKE_COMMAND}" DIRECTORY)
    find_program(CPACK_COMMAND NAMES cpack HINTS "${_hy_cp_bin}")
    if(NOT CPACK_COMMAND)
        set(CPACK_COMMAND "cpack")  # 最终回退到 PATH
    endif()
endif()

# ── 1. 归一化参数 ───────────────────────────────────────────────────────────
# 先记录每个维度是否“显式给定”，再决定默认值；显式 preset 必须严格匹配官方格式
# 并与其反推的 platform/config/scope 与调用方显式维度保持一致，任何冲突直接失败
# （#1200 P1-4：不得让 `--preset` 悄悄落到默认 desktop-core/Debug/<宿主>）。
set(_hy_scope_explicit FALSE)
set(_hy_config_explicit FALSE)
set(_hy_platform_explicit FALSE)
set(_hy_preset_explicit FALSE)
if(DEFINED HUAYAN_SCOPE AND NOT HUAYAN_SCOPE STREQUAL "")
    set(_hy_scope_explicit TRUE)
endif()
if(DEFINED HUAYAN_CONFIG AND NOT HUAYAN_CONFIG STREQUAL "")
    set(_hy_config_explicit TRUE)
endif()
if(DEFINED HUAYAN_PLATFORM AND NOT HUAYAN_PLATFORM STREQUAL "")
    set(_hy_platform_explicit TRUE)
endif()
if(DEFINED HUAYAN_PRESET AND NOT HUAYAN_PRESET STREQUAL "")
    set(_hy_preset_explicit TRUE)
endif()

# 显式 preset：反推三维并校验一致性。
if(_hy_preset_explicit)
    huayan_parse_preset("${HUAYAN_PRESET}"
        _hy_preset_platform _hy_preset_cfg_lower _hy_preset_scope _hy_preset_ok)
    if(NOT _hy_preset_ok)
        string(REPLACE ";" ", " _scopes_text "${HUAYAN_SCOPE_LIST}")
        message(FATAL_ERROR
            "[FAIL] 非法 preset： ${HUAYAN_PRESET}\n"
            "       合法格式： <platform>-<config>-<scope>\n"
            "         platform ∈ win-msvc | win-mingw | linux-gcc\n"
            "         config   ∈ debug | release\n"
            "         scope    ∈ ${_scopes_text}\n"
            "       示例： linux-gcc-release-backend-local")
    endif()

    # preset 显式提供的三维与调用方显式维度必须完全一致，不得静默覆盖。
    if(_hy_scope_explicit AND NOT HUAYAN_SCOPE STREQUAL "${_hy_preset_scope}")
        message(FATAL_ERROR
            "[FAIL] preset '${HUAYAN_PRESET}' 反推 scope=${_hy_preset_scope}，"
            "与显式 --scope ${HUAYAN_SCOPE} 冲突。")
    endif()
    # 显式 --config 必须先自证合法，再与 preset 比对。preset 正则已保证 preset
    # 自身的 config 合法，需要校验的是调用方给的值：先前的写法只在显式值恰好是
    # debug/release 时才比对，`--config Foo` 会跳过比对并被 preset 静默覆盖成
    # Release —— 用户以为构建了 Foo，实际拿到 Release，属静默篡改。
    if(_hy_config_explicit)
        string(TOLOWER "${HUAYAN_CONFIG}" _hy_explicit_cfg_lower)

        if(NOT _hy_explicit_cfg_lower STREQUAL "debug"
           AND NOT _hy_explicit_cfg_lower STREQUAL "release")
            message(FATAL_ERROR
                "[FAIL] 未知构建配置: ${HUAYAN_CONFIG}（可用 Debug | Release）")
        endif()

        if(NOT _hy_explicit_cfg_lower STREQUAL "${_hy_preset_cfg_lower}")
            message(FATAL_ERROR
                "[FAIL] preset '${HUAYAN_PRESET}' 反推 config=${_hy_preset_cfg_lower}，"
                "与显式 --config ${HUAYAN_CONFIG} 冲突。")
        endif()
    endif()
    if(_hy_platform_explicit AND NOT HUAYAN_PLATFORM STREQUAL "${_hy_preset_platform}")
        message(FATAL_ERROR
            "[FAIL] preset '${HUAYAN_PRESET}' 反推 platform=${_hy_preset_platform}，"
            "与显式 --platform ${HUAYAN_PLATFORM} 冲突。")
    endif()

    # preset 权威：三维全部取自 preset。
    set(HUAYAN_SCOPE "${_hy_preset_scope}")
    set(HUAYAN_PLATFORM "${_hy_preset_platform}")
    set(_cfg_lower "${_hy_preset_cfg_lower}")
    if(_cfg_lower STREQUAL "debug")
        set(HUAYAN_CONFIG "Debug")
    else()
        set(HUAYAN_CONFIG "Release")
    endif()
    # clean 流程据此避免误删全局 artifacts
    set(HUAYAN_PRESET_EXPLICIT TRUE)
endif()

# 非显式 preset 时，按显式维度 + 默认值补齐三维。
if(NOT _hy_preset_explicit)
    if(NOT _hy_scope_explicit)
        if(HUAYAN_ACTION STREQUAL "release")
            set(HUAYAN_SCOPE "full-platform")
        else()
            set(HUAYAN_SCOPE "desktop-core")
        endif()
    endif()

    if(NOT HUAYAN_SCOPE IN_LIST HUAYAN_SCOPE_LIST)
        string(REPLACE ";" ", " _scopes "${HUAYAN_SCOPE_LIST}")
        message(FATAL_ERROR
            "[FAIL] 未知 Scope: ${HUAYAN_SCOPE}\n"
            "       可用 Scope（唯一事实源 cmake/scope-targets.cmake）： ${_scopes}")
    endif()

    if(NOT _hy_config_explicit)
        if(HUAYAN_ACTION STREQUAL "release")
            set(HUAYAN_CONFIG "Release")
        else()
            set(HUAYAN_CONFIG "Debug")
        endif()
    endif()

    string(TOLOWER "${HUAYAN_CONFIG}" _cfg_lower)
    if(_cfg_lower STREQUAL "debug")
        set(HUAYAN_CONFIG "Debug")
    elseif(_cfg_lower STREQUAL "release")
        set(HUAYAN_CONFIG "Release")
    else()
        message(FATAL_ERROR "[FAIL] 未知构建配置: ${HUAYAN_CONFIG}（可用 Debug | Release）")
    endif()

    huayan_detect_platform(HUAYAN_PLATFORM)

    set(HUAYAN_PRESET "${HUAYAN_PLATFORM}-${_cfg_lower}-${HUAYAN_SCOPE}")
endif()

# An explicit product-target build is compilation only, not an installation.
if(DEFINED HUAYAN_TARGET AND NOT HUAYAN_TARGET STREQUAL "")
    if(NOT HUAYAN_ACTION STREQUAL "dev")
        message(FATAL_ERROR "[FAIL] --target 仅用于 dev；test/verify/release 保持完整语义。")
    endif()
    set(_hy_buildable_targets "")
    foreach(_product IN LISTS HUAYAN_SCOPE_PRODUCTS_${HUAYAN_SCOPE})
        list(APPEND _hy_buildable_targets
            ${HUAYAN_PRODUCT_EXECUTABLES_${_product}}
            ${HUAYAN_PRODUCT_LIBRARIES_${_product}})
    endforeach()
    if(NOT HUAYAN_TARGET IN_LIST _hy_buildable_targets)
        message(FATAL_ERROR "[FAIL] --target '${HUAYAN_TARGET}' 不属于当前 Scope '${HUAYAN_SCOPE}' 的可构建产品目标：${_hy_buildable_targets}")
    endif()
endif()

set(HUAYAN_BUILD_DIR "${HUAYAN_ROOT}/build/${HUAYAN_PRESET}")
set(HUAYAN_INSTALL_DIR "${HUAYAN_BUILD_DIR}/install")
set(HUAYAN_REPORT_DIR "${HUAYAN_ROOT}/tmp/reports")
set(HUAYAN_ARTIFACT_DIR "${HUAYAN_ROOT}/build/artifacts")

huayan_product_version(HUAYAN_PRODUCT_VERSION)

# ── 2. 抬头 ────────────────────────────────────────────────────────────────
huayan_banner("Huayan 构建 · ${HUAYAN_ACTION}")
huayan_kv("Scope"    "${HUAYAN_SCOPE}")
huayan_kv("Config"   "${HUAYAN_CONFIG}")
huayan_kv("Platform" "${HUAYAN_PLATFORM}")
huayan_kv("Preset"   "${HUAYAN_PRESET}")
huayan_kv("Version"  "${HUAYAN_PRODUCT_VERSION}")
huayan_kv("BuildDir" "${HUAYAN_BUILD_DIR}")

# 当前 Scope 声明了哪些产品与产物 —— 这是旧 `explain` 子命令的核心信息，
# 直接读 cmake/scope-targets.cmake（唯一事实源），不另设解释器。
if(HUAYAN_ACTION STREQUAL "doctor")
    set(_hy_products "${HUAYAN_SCOPE_PRODUCTS_${HUAYAN_SCOPE}}")
    if(_hy_products)
        string(REPLACE ";" ", " _hy_products_text "${_hy_products}")
        huayan_kv("Products" "${_hy_products_text}")
        foreach(_hy_p IN LISTS _hy_products)
            set(_hy_arts "${HUAYAN_PRODUCT_EXECUTABLES_${_hy_p}}")
            list(APPEND _hy_arts ${HUAYAN_PRODUCT_LIBRARIES_${_hy_p}})
            if(_hy_arts)
                string(REPLACE ";" ", " _hy_arts_text "${_hy_arts}")
                huayan_kv("  ${_hy_p}" "${_hy_arts_text}")
            endif()
        endforeach()
    endif()
endif()

# ── 2.5 阶段失败出口：先落盘报告，再失败 ─────────────────────────────────────
# CMake Script Mode 下 message(FATAL_ERROR) 会立即终止脚本 ⇒ 动作末尾的 report 阶段
# 不会执行 ⇒ 失败运行没有 tmp/reports/latest.json。而构建使用指南要求"无法完成环境
# 修复时，任务状态必须写为 blocked，并附 tmp/reports/latest.json 与日志路径"。
# 因此所有**阶段级**失败统一走本函数：先写 failure 报告（含 failedStage 与已完成阶段），
# 再 FATAL_ERROR。参数校验类失败（尚未进入任何阶段）保持原样。
function(huayan_stage_fail _stage _message)
    huayan_write_failure_report("${_stage}" "${_message}")
    message(FATAL_ERROR "[FAIL] ${_message}")
endfunction()

# ── 3. 阶段实现 ─────────────────────────────────────────────────────────────

# environment：工具链体检（doctor 的非致命子集）
function(huayan_stage_environment)
    huayan_stage_begin("environment")
    huayan_doctor_run(_ok QUIET)
    if(NOT _ok)
        huayan_stage_fail("environment"
            "environment 阶段失败。请先运行 `build.cmd doctor` 查看详细诊断。")
    endif()
    huayan_stage_end("environment")
endfunction()

# dependency：依赖锁严格校验（存在性 + 检出提交与锁文件一致）
#
# 这一阶段是离线策略的执行点：依赖不仅要在，还必须停在锁定提交。少了提交校验，
# SBOM 里那串 commit 就只是照抄锁文件、无人核实的声明。
function(huayan_stage_dependency)
    huayan_stage_begin("dependency")
    huayan_check_dependencies("${HUAYAN_SCOPE}" _dep_ok STRICT)
    if(NOT _dep_ok)
        huayan_stage_fail("dependency"
            "dependency 阶段失败：依赖未就绪或未停在锁定提交。")
    endif()
    huayan_stage_end("dependency")
endfunction()

function(huayan_stage_configure)
    huayan_stage_begin("configure")
    set(_args --preset "${HUAYAN_PRESET}")
    if(DEFINED HUAYAN_QT_PREFIX AND NOT HUAYAN_QT_PREFIX STREQUAL "")
        list(APPEND _args "-DCMAKE_PREFIX_PATH=${HUAYAN_QT_PREFIX}")
    endif()
    huayan_ci_msvc_cache_args(_ci_cache_args)
    list(APPEND _args ${_ci_cache_args})
    # Consume the opt-in only in this verify invocation. CTest contains
    # independent build-entry probes; they must not inherit an opt-in meant
    # for the parent preset. The explicit cache variables remain in this build.
    if(_ci_cache_args)
        unset(ENV{HUAYAN_CI_MSVC_CCACHE})
    endif()
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_ROOT}"
                COMMAND "${CMAKE_COMMAND}" ${_args})
    if(_ci_cache_args)
        huayan_ci_msvc_cache_check()
    endif()
    huayan_stage_end("configure")
endfunction()

function(huayan_stage_build)
    huayan_stage_begin("build")
    set(_args --build --preset "${HUAYAN_PRESET}")
    if(DEFINED HUAYAN_TARGET AND NOT HUAYAN_TARGET STREQUAL "")
        list(APPEND _args --target "${HUAYAN_TARGET}")
    endif()
    if(DEFINED HUAYAN_JOBS AND NOT HUAYAN_JOBS STREQUAL "")
        list(APPEND _args --parallel "${HUAYAN_JOBS}")
    endif()
    if(HUAYAN_VERBOSE STREQUAL "ON")
        # #2267 B3：诊断/verbose 模式下透出 Ninja 的 exact compiler/link 命令。
        list(APPEND _args --verbose)
    endif()
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_ROOT}"
                COMMAND "${CMAKE_COMMAND}" ${_args})
    huayan_stage_end("build")
endfunction()

# 按 CTest label 运行测试；显式阶段的 0 用例与 SKIP/Not Run 均不视为 PASS。
function(huayan_stage_tests _label)
    huayan_stage_begin("${_label}")
    huayan_ctest_label("${_label}" _rc)
    if(NOT _rc EQUAL 0)
        huayan_stage_fail("${_label}" "${_label} 测试未通过（ctest 退出码 ${_rc}）。")
    endif()
    huayan_stage_end("${_label}")
endfunction()

function(huayan_stage_install)
    huayan_stage_begin("install")
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_ROOT}"
                COMMAND "${CMAKE_COMMAND}"
                        --install "${HUAYAN_BUILD_DIR}"
                        --config "${HUAYAN_CONFIG}"
                        --prefix "${HUAYAN_INSTALL_DIR}")
    huayan_stage_end("install")
endfunction()

function(huayan_stage_install_smoke)
    huayan_stage_begin("install-smoke")
    huayan_smoke_install("${HUAYAN_INSTALL_DIR}" "${HUAYAN_SCOPE}" _ok)
    if(NOT _ok)
        huayan_stage_fail("install-smoke" "install-smoke 未通过。")
    endif()
    huayan_smoke_tree_clean("${HUAYAN_INSTALL_DIR}" "${HUAYAN_ROOT}" _clean)
    if(NOT _clean)
        huayan_stage_fail("install-smoke"
            "安装树洁净检查未通过：检测到开发期路径泄漏或构建内部文件。")
    endif()
    huayan_write_install_report("${HUAYAN_INSTALL_DIR}" "${HUAYAN_REPORT_DIR}/install-report.json")
    huayan_stage_end("install-smoke")
endfunction()

function(huayan_stage_package)
    huayan_stage_begin("package")
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_BUILD_DIR}"
                COMMAND "${CPACK_COMMAND}"
                        -C "${HUAYAN_CONFIG}"
                        -B "${HUAYAN_ARTIFACT_DIR}")
    huayan_stage_end("package")
endfunction()

function(huayan_stage_package_smoke)
    huayan_stage_begin("package-smoke")
    huayan_smoke_package("${HUAYAN_ARTIFACT_DIR}" "${HUAYAN_SCOPE}" _ok)
    if(NOT _ok)
        huayan_stage_fail("package-smoke" "package-smoke 未通过。")
    endif()
    huayan_stage_end("package-smoke")
endfunction()

function(huayan_stage_license)
    huayan_stage_begin("license")
    huayan_collect_licenses("${HUAYAN_ROOT}" "${HUAYAN_ARTIFACT_DIR}/licenses" _count)
    huayan_kv("许可证文件" "${_count} 个")
    huayan_stage_end("license")
endfunction()

function(huayan_stage_sbom)
    huayan_stage_begin("sbom")
    huayan_write_sbom("${HUAYAN_ROOT}" "${HUAYAN_ARTIFACT_DIR}/sbom.json")
    huayan_stage_end("sbom")
endfunction()

function(huayan_stage_checksum)
    huayan_stage_begin("checksum")
    huayan_write_checksums("${HUAYAN_ARTIFACT_DIR}" "${HUAYAN_ARTIFACT_DIR}/SHA256SUMS.txt" _n)
    huayan_kv("校验制品" "${_n} 个")
    huayan_stage_end("checksum")
endfunction()

# 零测试守卫：禁止「CTest 返回 0，但 No tests were found」被记为通过。
#
# 零测试守卫：在 configure 之后立即调用，禁止「CTest 返回 0，但 No tests were found」。
#
# 守卫至少验证：
#   1. 当前构建目录存在；
#   2. ctest -N 成功；
#   3. 当前 Scope 总测试数大于 0；
#   4. 当前 Action 要求的必需标签匹配数大于 0；
#   5. 输出 Scope、Action、总数与各标签数量。
#
# designer / runtime-minimal / desktop-core 等带测试 Scope 必须有真实 CTest 用例；
# 若 PR 误删测试源或 label 全部被 noTestsAction 吞掉，直接 FATAL_ERROR。
function(huayan_stage_test_inventory)
    huayan_stage_begin("test-inventory")

    if(NOT EXISTS "${HUAYAN_BUILD_DIR}")
        message(FATAL_ERROR
            "[FAIL] 构建目录不存在，无法清点测试： ${HUAYAN_BUILD_DIR}")
    endif()

    # 调试逃生口：默认不存在或为 OFF；仅本地排障使用，CI 不设置，不得用于正式验收。
    set(_allow_empty "$ENV{HUAYAN_ALLOW_EMPTY_TESTS}")
    if(_allow_empty STREQUAL "1" OR _allow_empty STREQUAL "ON" OR _allow_empty STREQUAL "TRUE")
        set(_allow_empty ON)
        message(WARNING "[WARNING] HUAYAN_ALLOW_EMPTY_TESTS 已启用，零测试守卫降级为告警（仅限本地调试）。")
    else()
        set(_allow_empty OFF)
    endif()

    # 注意：不在 Script Mode 下调用 huayan_test_label_summary()——
    # 该函数依赖 configure 进程的 GLOBAL 属性，Script Mode 独立进程里为空，
    # 会误报“0 用例”并覆写 huayan-test-labels.json。守卫以 ctest -N 真实输出为准。

    # 用 ctest -N 统计当前 Scope 的「全部」CTest 用例数（不按 label 过滤）。
    execute_process(
        COMMAND "${CTEST_COMMAND}" -N
        WORKING_DIRECTORY "${HUAYAN_BUILD_DIR}"
        OUTPUT_VARIABLE _ctest_out
        ERROR_VARIABLE _ctest_err
        RESULT_VARIABLE _ctest_rc
    )
    if(NOT _ctest_rc EQUAL 0)
        message(FATAL_ERROR "[FAIL] 无法运行 ctest -N：${_ctest_err}")
    endif()
    string(REGEX MATCH "Total Tests: ([0-9]+)" _m "${_ctest_out}")
    if(NOT _m)
        message(FATAL_ERROR "[FAIL] ctest -N 输出缺少 Total Tests 行：${_ctest_out}")
    endif()
    set(_total "${CMAKE_MATCH_1}")
    message(NOTICE "  Scope=${HUAYAN_SCOPE} Action=${HUAYAN_ACTION} CTest 总用例数=${_total}")

    # 逐标签清点实际匹配数。
    set(_labels unit contract integration boundary smoke benchmark thirdparty validate)
    foreach(_l IN LISTS _labels)
        execute_process(
            COMMAND "${CTEST_COMMAND}" -N -L "${_l}"
            WORKING_DIRECTORY "${HUAYAN_BUILD_DIR}"
            OUTPUT_VARIABLE _l_out
            ERROR_VARIABLE _l_err
            RESULT_VARIABLE _l_rc
        )
        set(_count_${_l} 0)
        if(_l_rc EQUAL 0)
            string(REGEX MATCH "Total Tests: ([0-9]+)" _lm "${_l_out}")
            if(_lm)
                set(_count_${_l} "${CMAKE_MATCH_1}")
            endif()
        endif()
        # A valid aggregate unit count cannot hide a missing required
        # BindingLifecycle group. Match exact CTest names, not substrings.
        if(_l STREQUAL "unit" AND "designer" IN_LIST HUAYAN_SCOPE_PRODUCTS_${HUAYAN_SCOPE})
            set(_binding_expected
                Designer.Shell.BindingLifecycle.G6
                Designer.Shell.BindingLifecycle.G7
                Designer.Shell.BindingLifecycle.G3
                Designer.Shell.BindingLifecycle.G4)
            if(HUAYAN_SCOPE STREQUAL "full-platform")
                list(APPEND _binding_expected Designer.Shell.BindingLifecycle)
            endif()
            string(REPLACE "\r" "" _binding_listing "${_l_out}")
            string(REPLACE "\n" ";" _binding_lines "${_binding_listing}")
            foreach(_binding_case IN LISTS _binding_expected)
                set(_binding_found OFF)
                foreach(_binding_line IN LISTS _binding_lines)
                    if(_binding_line MATCHES "^[ 	]*Test +#[0-9]+: +(.+)$"
                       AND CMAKE_MATCH_1 STREQUAL _binding_case)
                        set(_binding_found ON)
                        break()
                    endif()
                endforeach()
                if(NOT _binding_found)
                    message(FATAL_ERROR "[FAIL] Designer required unit gate missing: ${_binding_case}")
                endif()
            endforeach()
        endif()
        message(NOTICE "    label[${_l}] = ${_count_${_l}}")
    endforeach()

    # ── 标签清单对账 ────────────────────────────────────────────────────────
    #
    # configure 期由 cmake/HuayanTestLabels.cmake 落盘的 huayan-test-labels.json
    # 记录了「打标时认为属于各层的用例」，而 ctest -N -L 反映的是「CTest 里真正
    # 带该 LABELS 的用例」。两者本应逐一相等；一旦某个用例的 LABELS 在 add_test
    # 之后被 set_tests_properties 覆盖，它就会悄悄掉出分层门禁——数量对不上是
    # 唯一能发现这类漂移的信号，因此这里逐标签核对。
    set(_manifest "${HUAYAN_BUILD_DIR}/huayan-test-labels.json")
    set(_drifted "")
    if(NOT EXISTS "${_manifest}")
        message(FATAL_ERROR
            "[FAIL] 缺少测试标签清单：${_manifest}\n"
            "       configure 阶段未生成该文件，说明 CTest 分层标签未生效。")
    endif()
    file(READ "${_manifest}" _manifest_json)
    string(JSON _n_labels ERROR_VARIABLE _json_err LENGTH "${_manifest_json}")
    if(_json_err)
        message(FATAL_ERROR "[FAIL] 测试标签清单不是合法 JSON：${_json_err}")
    endif()
    if(_n_labels GREATER 0)
        math(EXPR _last "${_n_labels} - 1")
        foreach(_i RANGE 0 ${_last})
            string(JSON _ml MEMBER "${_manifest_json}" ${_i})
            string(JSON _declared LENGTH "${_manifest_json}" "${_ml}")
            if(NOT DEFINED _count_${_ml})
                # 清单出现了未纳入清点范围的新标签，同样属于需要显式处理的漂移。
                list(APPEND _drifted "${_ml}(清单 ${_declared}，未纳入清点标签集)")
            elseif(NOT _declared EQUAL "${_count_${_ml}}")
                list(APPEND _drifted "${_ml}(清单 ${_declared} != ctest ${_count_${_ml}})")
            endif()
        endforeach()
    endif()

    # ── 必需标签：以 Scope 唯一事实源为准 ───────────────────────────────────
    #
    # 不对所有 Scope 一律强制 contract——契约用例定义在 services/**，受
    # HUAYAN_BUILD_SERVICE_SKELETONS 门控，runtime-minimal / designer /
    # desktop-core / gateway-dev 根本不构建它，强制即误杀。
    #
    # 也不采用「contract+integration+boundary+smoke 合计 > 0」这类聚合条件：
    # boundary 由 huayan_register_source_gates() 对每个 Scope 无条件注册，
    # 该合计恒 >= 1，条件永远为真，等于没有门禁。
    #
    # 正确做法是让每个 Scope 在事实源里声明自己必须具备哪些层级，
    # 见 cmake/scope-targets.cmake 的 HUAYAN_SCOPE_REQUIRED_TEST_LABELS_<scope>。
    set(_required_labels "${HUAYAN_SCOPE_REQUIRED_TEST_LABELS_${HUAYAN_SCOPE}}")
    if(NOT _required_labels)
        message(FATAL_ERROR
            "[FAIL] Scope '${HUAYAN_SCOPE}' 未在 cmake/scope-targets.cmake 声明 "
            "HUAYAN_SCOPE_REQUIRED_TEST_LABELS_<scope>，零测试守卫无从判定。")
    endif()

    set(_missing "")
    foreach(_rl IN LISTS _required_labels)
        if(NOT DEFINED _count_${_rl} OR _count_${_rl} EQUAL 0)
            list(APPEND _missing "${_rl}")
        endif()
    endforeach()
    string(REPLACE ";" " " _required_text "${_required_labels}")
    message(NOTICE "  必需标签（Scope 事实源）：${_required_text}")

    # ── 汇总裁决 ────────────────────────────────────────────────────────────
    set(_failed "")
    if(_total EQUAL 0)
        list(APPEND _failed "当前 Scope 的 CTest 用例总数为 0")
    endif()
    if(_missing)
        string(REPLACE ";" " " _missing_text "${_missing}")
        list(APPEND _failed "Scope 声明的必需标签匹配数为 0：${_missing_text}")
    endif()
    if(_drifted)
        string(REPLACE ";" " " _drift_text "${_drifted}")
        list(APPEND _failed "标签清单与 ctest 实际匹配数不一致：${_drift_text}")
    endif()

    if(_failed)
        string(REPLACE ";" "\n       - " _failed_text "${_failed}")
        if(_allow_empty)
            message(WARNING "[WARNING] 零测试守卫命中，但因逃生口启用仅告警：\n       - ${_failed_text}")
        else()
            huayan_stage_fail("test-inventory"
                "零测试守卫未通过（Scope=${HUAYAN_SCOPE} Action=${HUAYAN_ACTION}）：\n"
                "       - ${_failed_text}\n"
                "       零测试伪通过被禁止：必需标签匹配 0 个用例不得记为成功。")
        endif()
    endif()

    message(NOTICE "  [OK] test-inventory 通过（${_total} 个用例）。")
    huayan_stage_end("test-inventory")
endfunction()

function(huayan_stage_report)
    huayan_stage_begin("report")
    huayan_write_report("${HUAYAN_REPORT_DIR}/latest.json")
    if(HUAYAN_ACTION STREQUAL "release")
        huayan_write_release_report("${HUAYAN_ARTIFACT_DIR}"
                                    "${HUAYAN_REPORT_DIR}/release-report.json")
    endif()
    huayan_stage_end("report")
endfunction()

# ── 3.5 诊断报告（#2267 B3：一等诊断模式）────────────────────────────────────
# 统一入口内的受控诊断：输出工具来源（provenance）、目录与阶段日志定位，
# 使调用方无需自拼裸 CMake/Ninja 命令即可定位 include/flag/工具链问题。
function(huayan_diagnostics_report)
    message(NOTICE "── 诊断信息（--diagnose / #2267 B3）────────────────────")
    message(NOTICE "  动作/范围/配置/平台: ${HUAYAN_ACTION} / ${HUAYAN_SCOPE} / ${HUAYAN_CONFIG} / ${HUAYAN_PLATFORM}")
    message(NOTICE "  Preset: ${HUAYAN_PRESET}")
    message(NOTICE "  构建目录: ${HUAYAN_BUILD_DIR}")
    message(NOTICE "  安装目录: ${HUAYAN_INSTALL_DIR}")
    message(NOTICE "  报告目录: ${HUAYAN_REPORT_DIR}（latest.json 为最近一次运行摘要）")
    message(NOTICE "  产物目录: ${HUAYAN_ARTIFACT_DIR}")
    message(NOTICE "  工具链来源:")
    message(NOTICE "    cmake = ${CMAKE_COMMAND}（来源: ${HUAYAN_CMAKE_SOURCE}）")
    if(DEFINED HUAYAN_NINJA_PATH_HINT AND NOT HUAYAN_NINJA_PATH_HINT STREQUAL "")
        message(NOTICE "    ninja = ${HUAYAN_NINJA_PATH_HINT}（来源: ${HUAYAN_NINJA_SOURCE}）")
    endif()
    message(NOTICE "    ctest = ${CTEST_COMMAND}")
    message(NOTICE "    cpack = ${CPACK_COMMAND}")
    if(DEFINED HUAYAN_QT_SDK_ROOT_HINT AND NOT HUAYAN_QT_SDK_ROOT_HINT STREQUAL "")
        message(NOTICE "    Qt SDK Root = ${HUAYAN_QT_SDK_ROOT_HINT}")
    endif()
    if(DEFINED HUAYAN_QT_PREFIX AND NOT HUAYAN_QT_PREFIX STREQUAL "")
        message(NOTICE "    Qt Kit 前缀 = ${HUAYAN_QT_PREFIX}")
    endif()
    message(NOTICE "  并行任务: ${HUAYAN_JOBS}（诊断模式固定单线程，消除并发输出交错）")
    message(NOTICE "  详细命令: ON（cmake --build --verbose 透出 exact compiler/link 命令）")
    message(NOTICE "  阶段日志: 各阶段 [CMD]/[STAGE] 行即命令与阶段边界；失败时报告写入上述报告目录")
endfunction()

if(HUAYAN_DIAGNOSE STREQUAL "ON")
    huayan_diagnostics_report()
endif()

# ── 4. 动作分派 ─────────────────────────────────────────────────────────────
if(HUAYAN_ACTION STREQUAL "doctor")
    huayan_doctor_run(_ok)
    if(NOT _ok)
        message(FATAL_ERROR "[FAIL] doctor 检查未通过，请按上方提示修复后重试。")
    endif()
    message(NOTICE "[ OK ] doctor 检查通过。")

elseif(HUAYAN_ACTION STREQUAL "clean")
    foreach(_dir "${HUAYAN_BUILD_DIR}" "${HUAYAN_INSTALL_DIR}")
        if(EXISTS "${_dir}")
            message(NOTICE "[CLEAN] 移除 ${_dir}")
            file(REMOVE_RECURSE "${_dir}")
        endif()
    endforeach()
    # Shared release artifacts do not belong to a single build preset.
    # A normal clean must never delete them.
    message(NOTICE "[ OK ] 清理完成。")

elseif(HUAYAN_ACTION STREQUAL "dev")
    # dev does not run tests; inventory stays mandatory for test/verify/release.
    huayan_stage_environment()
    huayan_stage_configure()
    huayan_stage_build()
    if(DEFINED HUAYAN_TARGET AND NOT HUAYAN_TARGET STREQUAL "")
        huayan_stage_report()
        message(NOTICE "[ OK ] dev 目标 ${HUAYAN_TARGET} 编译完成；未安装、未测试。")
    else()
        huayan_stage_install()
        huayan_stage_install_smoke()
        huayan_stage_report()
        message(NOTICE "[ OK ] dev 流水线完成（不含测试；测试请运行 build.cmd test）。")
    endif()

elseif(HUAYAN_ACTION STREQUAL "verify")
    # 对齐旧 pipelines/verify.json + pipelines/ci.json。
    #
    # 旧体系把「本地 verify」和「CI」分成两条流水线，两者唯一的实质差别是
    # ci.json 多一个 dependency 阶段。这个切分是有害的：离线依赖策略
    # （submodule 必须存在且停在锁定提交）只在 CI 上把关，本地 verify 通过
    # 不代表 CI 会通过，开发者要到推上去才发现依赖漂移。
    #
    # 新体系只保留一条 verify，并入 dependency 阶段，使其成为旧 ci 的超集；
    # 本地与 CI 消费相同动作语义，但各运行环境的 PASS/FAIL 必须分别取证。
    # （dev 仍不做依赖校验，它是快速内环。）
    huayan_stage_environment()
    huayan_stage_dependency()
    huayan_stage_configure()
    huayan_stage_test_inventory()
    huayan_stage_build()
    # Only run test layers this Scope declares as required. Non-required layers
    # may legitimately have zero cases; an explicit zero-test stage is not PASS.
    set(_pipeline_test_labels "${HUAYAN_SCOPE_REQUIRED_TEST_LABELS_${HUAYAN_SCOPE}}")
    foreach(_pipeline_test_label IN LISTS _pipeline_test_labels)
        huayan_stage_tests("${_pipeline_test_label}")
    endforeach()
    huayan_stage_install()
    huayan_stage_install_smoke()
    huayan_stage_report()
    message(NOTICE "[ OK ] verify 流水线完成。")

elseif(HUAYAN_ACTION STREQUAL "release")
    # 对齐旧 pipelines/release.json
    huayan_stage_environment()
    huayan_stage_dependency()
    huayan_stage_configure()
    huayan_stage_test_inventory()
    huayan_stage_build()
    # Only run test layers this Scope declares as required. Non-required layers
    # may legitimately have zero cases; an explicit zero-test stage is not PASS.
    set(_pipeline_test_labels "${HUAYAN_SCOPE_REQUIRED_TEST_LABELS_${HUAYAN_SCOPE}}")
    foreach(_pipeline_test_label IN LISTS _pipeline_test_labels)
        huayan_stage_tests("${_pipeline_test_label}")
    endforeach()
    huayan_stage_install()
    huayan_stage_install_smoke()
    huayan_stage_package()
    huayan_stage_package_smoke()
    huayan_stage_license()
    huayan_stage_sbom()
    huayan_stage_checksum()
    huayan_stage_report()
    message(NOTICE "[ OK ] release 流水线完成。制品目录： ${HUAYAN_ARTIFACT_DIR}")

elseif(HUAYAN_ACTION STREQUAL "test")
    # 从 dev 剥离出的独立测试动作：configure + build + 单元测试（默认 unit，
    # 可用 --label 指定 unit/contract/integration/boundary）。dev 只负责快速构建，
    # 测试执行集中在此，使快速内环不再每次都跑全套测试。
    huayan_stage_environment()
    huayan_stage_configure()
    huayan_stage_test_inventory()
    huayan_stage_build()
    huayan_stage_tests("${HUAYAN_TEST_LABEL}")
    huayan_stage_report()
    message(NOTICE "[ OK ] test 流水线完成（label=${HUAYAN_TEST_LABEL}）。")

else()
    message(FATAL_ERROR "[FAIL] 未知动作: ${HUAYAN_ACTION}")
endif()
