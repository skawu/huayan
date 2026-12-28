huayan_hy_service_executable(hy-service-engineering-asset
    SOURCES
        src/main.cpp
        src/schema_wiring.cpp
        src/AssetServiceImpl.cpp
        src/AssetRepository.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_asset_service
        tests/unit/test_AssetService.cpp
        SOURCES src/AssetServiceImpl.cpp src/AssetRepository.cpp
        LINK hy_application hy_domain hy_infrastructure
        DEFINITIONS HUAYAN_ASSET_FIXTURE_ROOT="${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    huayan_hy_service_test(test_engineering_asset_domain
        tests/unit/test_AssetDomain.cpp)
    huayan_hy_service_schema_test(test_engineering_asset_schema_wiring)
endif()
