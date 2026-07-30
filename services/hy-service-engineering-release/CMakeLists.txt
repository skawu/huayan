add_executable(hy-service-engineering-release
    src/main.cpp
    src/ReleaseServiceImpl.cpp
    src/ReleaseRepository.cpp
)

target_include_directories(hy-service-engineering-release PRIVATE src)
target_link_libraries(hy-service-engineering-release PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    Threads::Threads
)
target_compile_features(hy-service-engineering-release PRIVATE cxx_std_20)

install(TARGETS hy-service-engineering-release
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-release
    )
endif()

if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_engineering_release_service
        tests/unit/test_ReleaseService.cpp
        src/ReleaseServiceImpl.cpp
        src/ReleaseRepository.cpp
    )
    target_include_directories(test_engineering_release_service PRIVATE src)
    target_link_libraries(test_engineering_release_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_release_service PRIVATE cxx_std_20)
    add_test(NAME test_engineering_release_service
        COMMAND test_engineering_release_service
    )

    add_executable(test_engineering_release_domain
        tests/unit/test_ReleaseDomain.cpp
    )
    target_include_directories(test_engineering_release_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_engineering_release_domain PRIVATE cxx_std_20)
    add_test(NAME test_engineering_release_domain
        COMMAND test_engineering_release_domain
    )
endif()
