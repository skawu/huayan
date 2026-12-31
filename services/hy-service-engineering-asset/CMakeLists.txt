# B1 production codec, independent of filesystem/authorization and product acceptance.
add_library(hy_asset_physical_manifest STATIC src/hyphysicalmanifest.cpp)
target_compile_features(hy_asset_physical_manifest PUBLIC cxx_std_20)
target_include_directories(hy_asset_physical_manifest PUBLIC src)
target_link_libraries(hy_asset_physical_manifest PRIVATE rapidjson OpenSSL::Crypto)

huayan_hy_service_executable(hy-service-engineering-asset
    SOURCES
        src/main.cpp
        src/schema_wiring.cpp
        src/AssetServiceImpl.cpp
        src/AssetRepository.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_asset_physical_manifest
        tests/unit/test_PhysicalManifest.cpp
        LINK hy_asset_physical_manifest rapidjson OpenSSL::Crypto
        DEFINITIONS HUAYAN_ASSET_FIXTURE_ROOT="${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    huayan_hy_service_test(test_engineering_asset_service
        tests/unit/test_AssetService.cpp
        SOURCES src/AssetServiceImpl.cpp src/AssetRepository.cpp
        LINK hy_application hy_domain hy_infrastructure
        DEFINITIONS HUAYAN_ASSET_FIXTURE_ROOT="${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    huayan_hy_service_test(test_engineering_asset_domain
        tests/unit/test_AssetDomain.cpp)
    huayan_hy_service_schema_test(test_engineering_asset_schema_wiring)
endif()
