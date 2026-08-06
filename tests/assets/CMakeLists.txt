# 资产合同测试。
#
# 标签由 cmake/HuayanTestLabels.cmake 的 add_test 包装统一补齐：
# 本目录声明 HUAYAN_TEST_LABEL=contract，使资产合同用例进入 `ctest -L contract`
# 门禁（backend-local 的 required labels 为 unit;contract;boundary）。
# 不在此处调用 set_tests_properties(... LABELS ...)，否则会覆盖分层标签。
set(HUAYAN_TEST_LABEL "contract")

add_executable(test_asset_registry_smoke asset_registry_smoke.cpp)

target_link_libraries(test_asset_registry_smoke PRIVATE hy_runtime_core)

target_compile_features(test_asset_registry_smoke PRIVATE cxx_std_20)

target_compile_options(test_asset_registry_smoke PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

add_test(NAME test_asset_registry_smoke COMMAND test_asset_registry_smoke)

# 内置 AssetPackage 离线校验：标准 C++20 + CTest。
#
# 取代原 tools/assets/validate_builtin_asset_package.py，使正式构建、CTest、
# install 与 package 链路不再依赖 Python 解释器（见 ADR-HY-012）。
# 该用例只读扫描安装态资产包，并在临时目录内构造失败关闭场景。
add_executable(test_builtin_asset_package builtin_asset_package_test.cpp)

target_include_directories(test_builtin_asset_package PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/src/application/include
    ${CMAKE_SOURCE_DIR}/src/infrastructure/include
)
target_link_libraries(test_builtin_asset_package PRIVATE hy_application hy_infrastructure)

target_compile_features(test_builtin_asset_package PRIVATE cxx_std_20)

target_compile_options(test_builtin_asset_package PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

add_test(
    NAME test_builtin_asset_package
    COMMAND
        test_builtin_asset_package
        ${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets
        ${CMAKE_CURRENT_BINARY_DIR}/scratch/builtin-asset-package
)

# AT-03：生产 AssetPackage 加载 seam 验证。
#
# 关键约束：测试与生产消费「同一套」校验实现（src/infrastructure 的
# AssetPackageReader + src/application 的 AssetPackageQuery），不保留
# 测试版/生产版两套 JSON 或包校验实现。资源字节来自内存桩，不读磁盘。
add_executable(test_at03_asset_loading at03_asset_loading_test.cpp)

target_include_directories(test_at03_asset_loading PRIVATE
    ${CMAKE_SOURCE_DIR}/src/application/include
    ${CMAKE_SOURCE_DIR}/src/infrastructure/include)
target_link_libraries(test_at03_asset_loading PRIVATE hy_application hy_infrastructure)

target_compile_features(test_at03_asset_loading PRIVATE cxx_std_20)

target_compile_options(test_at03_asset_loading PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

add_test(NAME test_at03_asset_loading
    COMMAND test_at03_asset_loading ${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets)
