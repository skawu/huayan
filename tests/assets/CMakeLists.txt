add_executable(test_asset_registry_smoke asset_registry_smoke.cpp)

target_link_libraries(test_asset_registry_smoke PRIVATE hy_runtime_core)

target_compile_features(test_asset_registry_smoke PRIVATE cxx_std_20)

target_compile_options(test_asset_registry_smoke PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

add_test(NAME test_asset_registry_smoke COMMAND test_asset_registry_smoke)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(
    NAME test_builtin_asset_package
    COMMAND
        ${Python3_EXECUTABLE}
        ${CMAKE_SOURCE_DIR}/tools/assets/validate_builtin_asset_package.py
        ${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets
        --report ${CMAKE_BINARY_DIR}/reports/builtin-asset-package.json
)
add_test(
    NAME test_builtin_asset_package_fail_closed
    COMMAND
        ${Python3_EXECUTABLE}
        ${CMAKE_SOURCE_DIR}/tests/assets/test_builtin_asset_package.py
)
set_tests_properties(
    test_builtin_asset_package
    test_builtin_asset_package_fail_closed
    PROPERTIES LABELS "assets;contract;offline"
)
