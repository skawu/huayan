add_executable(hy-service-governance-version
    src/main.cpp
    src/VersionServiceImpl.cpp
    src/VersionRepository.cpp
)

target_include_directories(hy-service-governance-version PRIVATE src)
target_link_libraries(hy-service-governance-version PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    Threads::Threads
)
target_compile_features(hy-service-governance-version PRIVATE cxx_std_20)

install(TARGETS hy-service-governance-version
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-governance-version
    )
endif()

if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_governance_version_service
        tests/unit/test_VersionService.cpp
        src/VersionServiceImpl.cpp
        src/VersionRepository.cpp
    )
    target_include_directories(test_governance_version_service PRIVATE src)
    target_link_libraries(test_governance_version_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_governance_version_service PRIVATE cxx_std_20)
    add_test(NAME test_governance_version_service
        COMMAND test_governance_version_service
    )

    add_executable(test_governance_version_domain
        tests/unit/test_VersionDomain.cpp
    )
    target_include_directories(test_governance_version_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_governance_version_domain PRIVATE cxx_std_20)
    add_test(NAME test_governance_version_domain
        COMMAND test_governance_version_domain
    )
endif()
