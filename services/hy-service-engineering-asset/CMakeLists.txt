# B1 production codec, independent of filesystem/authorization and product acceptance.
add_library(hy_asset_physical_manifest STATIC src/hyphysicalmanifest.cpp)
target_compile_features(hy_asset_physical_manifest PUBLIC cxx_std_20)
target_include_directories(hy_asset_physical_manifest PUBLIC src)
target_link_libraries(hy_asset_physical_manifest PRIVATE rapidjson OpenSSL::Crypto)

# Internal DEV physical preflight; no PROD or Designer transport/authorization.
add_library(hy_asset_physical_preflight STATIC
    src/hyphysicalauthority.cpp
    src/hyrootedphysicalreader.cpp
    src/hyphysicalpreflight.cpp)
target_compile_features(hy_asset_physical_preflight PUBLIC cxx_std_20)
target_include_directories(hy_asset_physical_preflight PUBLIC src)
target_link_libraries(hy_asset_physical_preflight PRIVATE hy_asset_physical_manifest hy_foundation rapidjson OpenSSL::Crypto)

huayan_hy_service_executable(hy-service-engineering-asset
    SOURCES
        src/main.cpp
        src/schema_wiring.cpp
        src/AssetServiceImpl.cpp
        src/AssetRepository.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation hy_asset_physical_preflight Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_asset_physical_manifest
        tests/unit/test_PhysicalManifest.cpp
        LINK hy_asset_physical_manifest rapidjson
        DEFINITIONS HUAYAN_ASSET_FIXTURE_ROOT="${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    huayan_hy_service_test(test_engineering_asset_physical_preflight
        tests/unit/test_PhysicalPreflight.cpp
        SOURCES src/AssetServiceImpl.cpp src/AssetRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_asset_physical_preflight hy_asset_physical_manifest rapidjson OpenSSL::Crypto
        DEFINITIONS HUAYAN_ASSET_REPO_ROOT="${CMAKE_SOURCE_DIR}")
    # Explicit test-only Linux qualification executable. Not an automatic
    # CTest: requires three independently configured unprivileged identities,
    # trusted read-only assembly and verified VM storage. Never install.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        add_executable(test_engineering_asset_physical_qualification EXCLUDE_FROM_ALL
            tests/unit/test_PhysicalQualification.cpp
            src/AssetServiceImpl.cpp src/AssetRepository.cpp)
        target_include_directories(test_engineering_asset_physical_qualification PRIVATE
            src
            ${CMAKE_SOURCE_DIR}/src/application/include
            ${CMAKE_SOURCE_DIR}/src/domain/include
            ${CMAKE_SOURCE_DIR}/src/foundation/include
            ${CMAKE_SOURCE_DIR}/src/infrastructure/include)
        target_compile_features(test_engineering_asset_physical_qualification PRIVATE cxx_std_20)
        target_link_libraries(test_engineering_asset_physical_qualification PRIVATE
            hy_application hy_domain hy_infrastructure hy_asset_physical_preflight
            hy_asset_physical_manifest rapidjson OpenSSL::Crypto)
        target_compile_definitions(test_engineering_asset_physical_qualification PRIVATE
            HUAYAN_ASSET_REPO_ROOT="${CMAKE_SOURCE_DIR}")
    endif()
    huayan_hy_service_test(test_engineering_asset_service
        tests/unit/test_AssetService.cpp
        SOURCES src/AssetServiceImpl.cpp src/AssetRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_asset_physical_preflight
        DEFINITIONS HUAYAN_ASSET_FIXTURE_ROOT="${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    huayan_hy_service_test(test_engineering_asset_domain
        tests/unit/test_AssetDomain.cpp)
    huayan_hy_service_schema_test(test_engineering_asset_schema_wiring)
endif()
