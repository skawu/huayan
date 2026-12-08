# cmake/scripts/tests/CMakeLists.txt — 构建体系原生脚本测试注册
#
# #1200 P1 系列把可独立验证的构建逻辑（preset 解析 / 依赖锁 fail-closed /
# SPDX SBOM 结构 / MinGW 路径推导）固化为 CTest 用例，全部用 `cmake -P` 运行，
# 不引入 Python。#2190 在同一原生测试层增加唯一跨平台 build.cmd 入口回归门禁；
# #2200 增加 Ubuntu 22.04 / CMake 3.22 最低开发环境基线门禁；#2204 增加
# Qt SDK Development Kit / CMake / Ninja 工具来源与 bootstrap 优先级门禁。
# 由根 CMakeLists.txt 在 HUAYAN_BUILD_TESTS 下 add_subdirectory。
#
# 通过显式声明 HUAYAN_TEST_LABEL=boundary，让 HuayanTestLabels.cmake 的 add_test
# 包装在登记阶段就按 boundary 记录（否则该目录不匹配任何规则会落到兜底 unit，
# 造成清单与 ctest 实际标签漂移——测试清单守卫会拦截）。

set(HUAYAN_TEST_LABEL "boundary")

# 这些测试只在 Script Mode 下运行，无编译产物；为每个脚本注册一个 CTest 用例。
set(HUAYAN_SCRIPT_TESTS
    test_preset_parse
    test_dependency_lock
    test_spdx_sbom
    test_mingw_path
    test_scope_target_truth
    test_single_build_entry
    test_cmake_322_baseline
    test_development_kit
    test_build_failure_report
    test_unattended_ctest
    test_product_version
    test_qml_source_boundary
    test_no_false_green
    test_resource_surface
    test_engineering_canonical_contract
    test_gateway_build_truth
    test_qml_module_uri
    test_class_name_duplication
    test_root_namespace_case
    test_qml_module_dup_types
    test_exception_registry_consistency
    test_process_artifact_placement
    test_time_unit_suffix
    test_doc_exception_vacuum
    test_doc_links
    test_docs_binary_size
    test_qml_style_scatter_equivalence
    test_token_migrate
    test_designer_ia_consistency
    test_gate_inventory
    test_release_install_secret_gate)
foreach(_t IN LISTS HUAYAN_SCRIPT_TESTS)
    # Keep the existing explicit documentation check, but do not make Python a
    # prerequisite of a normal build/verify/release (#1194).
    if(_t STREQUAL "test_doc_links")
        set(HUAYAN_TEST_LABEL "validate")
    else()
        set(HUAYAN_TEST_LABEL "boundary")
    endif()
    set(_name "script-${_t}")
    # HUAYAN_ROOT 必须是仓库根。cmake/scripts/tests 相对仓库根是 ../../..，
    # 不能用 ../..（那只到 cmake/），否则测试脚本 include 不到 scripts 下的模块。
    add_test(NAME ${_name}
             COMMAND "${CMAKE_COMMAND}"
                     "-DHUAYAN_ROOT=${CMAKE_CURRENT_LIST_DIR}/../../.."
                     "-P" "${CMAKE_CURRENT_LIST_DIR}/${_t}.cmake")
endforeach()
