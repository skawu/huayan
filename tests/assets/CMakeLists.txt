add_executable(test_asset_registry_smoke asset_registry_smoke.cpp)

target_link_libraries(test_asset_registry_smoke PRIVATE hy_runtime_core)

target_compile_features(test_asset_registry_smoke PRIVATE cxx_std_20)

target_compile_options(test_asset_registry_smoke PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

add_test(NAME test_asset_registry_smoke COMMAND test_asset_registry_smoke)
