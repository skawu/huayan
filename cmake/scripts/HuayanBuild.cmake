# HuayanBuild.cmake — 统一构建调度器（CMake Script Mode）
#
# 由 build.cmd / build.sh 以 `cmake -DHUAYAN_ACTION=<action> ... -P` 方式调用。
# 本脚本是 Python 编排器（tools/build/huayan_build/orchestrator.py）的原生替代，
# 只使用 CMake / CTest / CPack 原生能力，不调用 Python、PowerShell 或包管理器。
#
# 输入变量：
#   HUAYAN_ACTION     doctor | dev | verify | release | clean
#   HUAYAN_ROOT       仓库根目录
#   HUAYAN_SCOPE      构建范围（默认 desktop-core，release 默认 full-platform）
#   HUAYAN_CONFIG     Debug | Release（默认按 action 推断）
#   HUAYAN_PLATFORM   win-msvc | win-mingw | linux-gcc（默认按宿主推断）
#   HUAYAN_PRESET     直接指定 preset，覆盖 platform/config/scope 组合
#   HUAYAN_QT_PREFIX  Qt 6.8.3 前缀目录
#   HUAYAN_JOBS       并行任务数
#   HUAYAN_VERBOSE    ON | OFF

cmake_minimum_required(VERSION 3.25)

# ── 0. 前置校验 ─────────────────────────────────────────────────────────────
if(CMAKE_VERSION VERSION_LESS "3.25")
    message(FATAL_ERROR
        "[FAIL] 需要 CMake 3.25 或更高版本（当前 ${CMAKE_VERSION}）。\n"
        "       CMakePresets v6（workflowPresets）与 cpack --preset 依赖该版本。")
endif()

if(NOT DEFINED HUAYAN_ROOT)
    message(FATAL_ERROR "[FAIL] 未提供 HUAYAN_ROOT。请通过 build.cmd / build.sh 调用本脚本。")
endif()
get_filename_component(HUAYAN_ROOT "${HUAYAN_ROOT}" ABSOLUTE)

if(NOT DEFINED HUAYAN_ACTION)
    set(HUAYAN_ACTION "dev")
endif()

if(NOT DEFINED HUAYAN_VERBOSE)
    set(HUAYAN_VERBOSE OFF)
endif()

list(APPEND CMAKE_MODULE_PATH "${HUAYAN_ROOT}/cmake" "${HUAYAN_ROOT}/cmake/scripts")

include("${HUAYAN_ROOT}/cmake/scope-targets.cmake")
include("${HUAYAN_ROOT}/cmake/HuayanTestLabels.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanScriptUtils.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanDoctor.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanVerify.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanSmoke.cmake")
include("${HUAYAN_ROOT}/cmake/scripts/HuayanReport.cmake")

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
if(NOT DEFINED HUAYAN_SCOPE OR HUAYAN_SCOPE STREQUAL "")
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

if(NOT DEFINED HUAYAN_CONFIG OR HUAYAN_CONFIG STREQUAL "")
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

if(NOT DEFINED HUAYAN_PRESET OR HUAYAN_PRESET STREQUAL "")
    set(HUAYAN_PRESET "${HUAYAN_PLATFORM}-${_cfg_lower}-${HUAYAN_SCOPE}")
endif()

set(HUAYAN_BUILD_DIR "${HUAYAN_ROOT}/build/${HUAYAN_PRESET}")
set(HUAYAN_INSTALL_DIR "${HUAYAN_BUILD_DIR}/install")
set(HUAYAN_REPORT_DIR "${HUAYAN_ROOT}/build/reports")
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

# ── 3. 阶段实现 ─────────────────────────────────────────────────────────────

# environment：工具链体检（doctor 的非致命子集）
function(huayan_stage_environment)
    huayan_stage_begin("environment")
    huayan_doctor_run(_ok QUIET)
    if(NOT _ok)
        message(FATAL_ERROR
            "[FAIL] environment 阶段失败。请先运行 `build.cmd doctor` 查看详细诊断。")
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
        message(FATAL_ERROR
            "[FAIL] dependency 阶段失败：依赖未就绪或未停在锁定提交。")
    endif()
    huayan_stage_end("dependency")
endfunction()

function(huayan_stage_configure)
    huayan_stage_begin("configure")
    set(_args --preset "${HUAYAN_PRESET}")
    if(DEFINED HUAYAN_QT_PREFIX AND NOT HUAYAN_QT_PREFIX STREQUAL "")
        list(APPEND _args "-DCMAKE_PREFIX_PATH=${HUAYAN_QT_PREFIX}")
    endif()
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_ROOT}"
                COMMAND "${CMAKE_COMMAND}" ${_args})
    huayan_stage_end("configure")
endfunction()

function(huayan_stage_build)
    huayan_stage_begin("build")
    set(_args --build --preset "${HUAYAN_PRESET}")
    if(DEFINED HUAYAN_JOBS AND NOT HUAYAN_JOBS STREQUAL "")
        list(APPEND _args --parallel "${HUAYAN_JOBS}")
    endif()
    huayan_exec(WORKING_DIRECTORY "${HUAYAN_ROOT}"
                COMMAND "${CMAKE_COMMAND}" ${_args})
    huayan_stage_end("build")
endfunction()

# 按 CTest label 运行测试；label 无匹配用例时不视为失败。
function(huayan_stage_tests _label)
    huayan_stage_begin("${_label}")
    huayan_ctest_label("${_label}" _rc)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "[FAIL] ${_label} 测试未通过（ctest 退出码 ${_rc}）。")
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
        message(FATAL_ERROR "[FAIL] install-smoke 未通过。")
    endif()
    huayan_smoke_tree_clean("${HUAYAN_INSTALL_DIR}" "${HUAYAN_ROOT}" _clean)
    if(NOT _clean)
        message(FATAL_ERROR "[FAIL] 安装树洁净检查未通过：检测到开发期路径泄漏或构建内部文件。")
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
        message(FATAL_ERROR "[FAIL] package-smoke 未通过。")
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

    # 各标签的用例数量（依据 huayan_test_label_summary 生成的 label 维度）。
    set(_per_label_block "")
    set(_labels unit contract integration boundary smoke benchmark thirdparty)
    foreach(_l IN LISTS _labels)
        execute_process(
            COMMAND "${CTEST_COMMAND}" -N -L "${_l}"
            WORKING_DIRECTORY "${HUAYAN_BUILD_DIR}"
            OUTPUT_VARIABLE _l_out
            ERROR_VARIABLE _l_err
            RESULT_VARIABLE _l_rc
        )
        if(_l_rc EQUAL 0)
            string(REGEX MATCH "Total Tests: ([0-9]+)" _lm "${_l_out}")
            if(_lm)
                set(_l_n "${CMAKE_MATCH_1}")
                message(NOTICE "    label[${_l}] = ${_l_n}")
                string(APPEND _per_label_block "label[${_l}] = ${_l_n}\n")
            endif()
        endif()
    endforeach()

    # 当前 Action 要求的必需标签：dev 必需 unit；verify/release 必需 unit + contract。
    set(_required_labels unit)
    # 注：contract 标签仅部分 Scope 提供，迁移阶段不强制为「必需」，避免误杀
    # 仅有 unit/integration/boundary 的 Scope。verify/release 的「深度」要求改为：
    # 至少存在一种高于 unit 的验证标签（contract/integration/boundary/smoke 之一）。
    if(HUAYAN_ACTION STREQUAL "verify" OR HUAYAN_ACTION STREQUAL "release")
        list(APPEND _required_labels huayan_higher_level)
    endif()

    set(_missing_required OFF)
    foreach(_rl IN LISTS _required_labels)
        execute_process(
            COMMAND "${CTEST_COMMAND}" -N -L "${_rl}"
            WORKING_DIRECTORY "${HUAYAN_BUILD_DIR}"
            OUTPUT_VARIABLE _rl_out
            ERROR_VARIABLE _rl_err
            RESULT_VARIABLE _rl_rc
        )
        if(NOT _rl_rc EQUAL 0)
            message(FATAL_ERROR "[FAIL] 无法运行 ctest -N -L ${_rl}：${_rl_err}")
        endif()
        string(REGEX MATCH "Total Tests: ([0-9]+)" _rlm "${_rl_out}")
        set(_rl_n 0)
        if(_rlm)
            set(_rl_n "${CMAKE_MATCH_1}")
        endif()
        if(_rl STREQUAL "huayan_higher_level")
            # 虚拟标签：contract+integration+boundary+smoke 任一存在即满足
            foreach(_hl IN ITEMS contract integration boundary smoke)
                string(REGEX MATCH "label\\[${_hl}\\] = ([0-9]+)" _hlm "${_per_label_block}")
                if(_hlm)
                    math(EXPR _rl_n "${_rl_n} + ${CMAKE_MATCH_1}")
                endif()
            endforeach()
            if(_rl_n GREATER 0)
                message(NOTICE "  [OK] 高于 unit 的验证标签合计 ${_rl_n}（contract/integration/boundary/smoke）")
            endif()
        endif()
        if(_rl_n EQUAL 0 AND NOT _allow_empty)
            message(NOTICE "  [FAIL] 必需标签 '${_rl}' 匹配数为 0（Action=${HUAYAN_ACTION}）")
            set(_missing_required ON)
        endif()
    endforeach()

    if(_allow_empty)
        if(_total EQUAL 0)
            message(WARNING "[WARNING] 总测试数为 0，但因逃生口启用仅告警。")
        endif()
        if(_missing_required)
            message(WARNING "[WARNING] 必需标签缺失，但因逃生口启用仅告警。")
        endif()
    else()
        if(_total EQUAL 0)
            message(FATAL_ERROR
                "[FAIL] 当前 Scope 的 CTest 用例总数为 0。"
                " 零测试伪通过被禁止（见构建体系验收第七节）。")
        endif()
        if(_missing_required)
            message(FATAL_ERROR
                "[FAIL] 当前 Action '${HUAYAN_ACTION}' 要求的必需标签匹配数为 0。"
                " 必需测试缺失被禁止（见构建体系验收第七节）。")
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
    if(NOT DEFINED HUAYAN_PRESET_EXPLICIT AND EXISTS "${HUAYAN_ARTIFACT_DIR}")
        message(NOTICE "[CLEAN] 移除 ${HUAYAN_ARTIFACT_DIR}")
        file(REMOVE_RECURSE "${HUAYAN_ARTIFACT_DIR}")
    endif()
    message(NOTICE "[ OK ] 清理完成。")

elseif(HUAYAN_ACTION STREQUAL "dev")
    # 对齐旧 pipelines/dev.json
    huayan_stage_environment()
    huayan_stage_configure()
    huayan_stage_test_inventory()
    huayan_stage_build()
    huayan_stage_tests("unit")
    huayan_stage_install()
    huayan_stage_install_smoke()
    huayan_stage_report()
    message(NOTICE "[ OK ] dev 流水线完成。")

elseif(HUAYAN_ACTION STREQUAL "verify")
    # 对齐旧 pipelines/verify.json + pipelines/ci.json。
    #
    # 旧体系把「本地 verify」和「CI」分成两条流水线，两者唯一的实质差别是
    # ci.json 多一个 dependency 阶段。这个切分是有害的：离线依赖策略
    # （submodule 必须存在且停在锁定提交）只在 CI 上把关，本地 verify 通过
    # 不代表 CI 会通过，开发者要到推上去才发现依赖漂移。
    #
    # 新体系只保留一条 verify，并入 dependency 阶段，使其成为旧 ci 的超集：
    # 本地跑通即 CI 跑通，CI 也不再需要独立的 ci 动作。
    # （dev 仍不做依赖校验，它是快速内环。）
    huayan_stage_environment()
    huayan_stage_dependency()
    huayan_stage_configure()
    huayan_stage_test_inventory()
    huayan_stage_build()
    huayan_stage_tests("unit")
    huayan_stage_tests("contract")
    huayan_stage_tests("integration")
    huayan_stage_tests("boundary")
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
    huayan_stage_tests("unit")
    huayan_stage_tests("contract")
    huayan_stage_tests("integration")
    huayan_stage_tests("boundary")
    huayan_stage_install()
    huayan_stage_install_smoke()
    huayan_stage_package()
    huayan_stage_package_smoke()
    huayan_stage_license()
    huayan_stage_sbom()
    huayan_stage_checksum()
    huayan_stage_report()
    message(NOTICE "[ OK ] release 流水线完成。制品目录： ${HUAYAN_ARTIFACT_DIR}")

else()
    message(FATAL_ERROR "[FAIL] 未知动作: ${HUAYAN_ACTION}")
endif()
