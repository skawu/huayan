# hy-asset-service — 标准 C++ 资产目录 CLI（无 Qt 依赖）
# 复用 huayan::application::assets 资产层（hy_application → hy_domain → hy_foundation）。
# 替代原先基于 Qt6::Core 的 AssetCatalogProvider；满足"非界面进程禁用 Qt，使用标准 C++"约束。

set(HY_ASSET_SOURCES
    src/main.cpp
)

add_executable(hy-asset-service ${HY_ASSET_SOURCES})

target_link_libraries(hy-asset-service PRIVATE hy_application)
target_compile_features(hy-asset-service PRIVATE cxx_std_20)

install(TARGETS hy-asset-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# 单元测试：标准 C++ 资产层（无 Qt6::Test，使用手写 main + <cassert> 范式，
# 与 tests/assets/asset_registry_smoke.cpp 保持一致）
if(BUILD_TESTING)
    add_executable(test_asset_catalog_provider
        tests/unit/test_asset_catalog_provider.cpp
    )
    target_link_libraries(test_asset_catalog_provider PRIVATE hy_application)
    target_compile_features(test_asset_catalog_provider PRIVATE cxx_std_20)
    add_test(NAME test_asset_catalog_provider COMMAND test_asset_catalog_provider)
endif()
