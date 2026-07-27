set(HY_ASSET_SOURCES
    src/main.cpp
    src/AssetCatalogProvider.cpp
)

add_executable(hy-asset-service ${HY_ASSET_SOURCES})

target_include_directories(hy-asset-service PRIVATE src)
target_link_libraries(hy-asset-service PRIVATE Qt6::Core)
target_compile_features(hy-asset-service PRIVATE cxx_std_20)

install(TARGETS hy-asset-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# Unit test target
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    add_executable(test_asset_catalog_provider
        tests/unit/test_asset_catalog_provider.cpp
        src/AssetCatalogProvider.cpp
    )
    target_include_directories(test_asset_catalog_provider PRIVATE src)
    target_link_libraries(test_asset_catalog_provider PRIVATE Qt6::Core Qt6::Test)
    target_compile_features(test_asset_catalog_provider PRIVATE cxx_std_20)
    add_test(NAME test_asset_catalog_provider COMMAND test_asset_catalog_provider)
endif()
