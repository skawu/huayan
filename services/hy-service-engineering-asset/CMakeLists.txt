add_executable(hy-service-engineering-asset
    src/main.cpp
    src/schema_wiring.cpp
    src/AssetServiceImpl.cpp
    src/AssetRepository.cpp
)

target_include_directories(hy-service-engineering-asset PRIVATE src)
target_link_libraries(hy-service-engineering-asset PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    hy_foundation
    Threads::Threads
)
target_compile_features(hy-service-engineering-asset PRIVATE cxx_std_20)

install(TARGETS hy-service-engineering-asset
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-asset
    )
endif()

if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_engineering_asset_service
        tests/unit/test_AssetService.cpp
        src/AssetServiceImpl.cpp
        src/AssetRepository.cpp
    )
    target_include_directories(test_engineering_asset_service PRIVATE src)
    target_link_libraries(test_engineering_asset_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_asset_service PRIVATE cxx_std_20)
    add_test(NAME test_engineering_asset_service
        COMMAND test_engineering_asset_service
    )

    add_executable(test_engineering_asset_domain
        tests/unit/test_AssetDomain.cpp
    )
    target_include_directories(test_engineering_asset_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_engineering_asset_domain PRIVATE cxx_std_20)
    add_test(NAME test_engineering_asset_domain
        COMMAND test_engineering_asset_domain
    )
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_engineering_asset_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_engineering_asset_schema_wiring PRIVATE src)
    target_link_libraries(test_engineering_asset_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_engineering_asset_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_engineering_asset_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_engineering_asset_schema_wiring
        COMMAND test_engineering_asset_schema_wiring
    )
endif()
