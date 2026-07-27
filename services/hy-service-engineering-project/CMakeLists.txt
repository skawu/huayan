add_executable(hy-service-engineering-project
    src/main.cpp
    src/ProjectServiceImpl.cpp
    src/ProjectRepository.cpp
)

target_include_directories(hy-service-engineering-project PRIVATE src)
target_link_libraries(hy-service-engineering-project PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    hy_foundation
    Threads::Threads
)
target_compile_features(hy-service-engineering-project PRIVATE cxx_std_20)

install(TARGETS hy-service-engineering-project
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES config/default.json
    DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-project
)

# ── 单元测试 ──────────────────────────────────────────────
if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_engineering_project_service
        tests/unit/test_ProjectService.cpp
        src/ProjectServiceImpl.cpp
        src/ProjectRepository.cpp
    )
    target_include_directories(test_engineering_project_service PRIVATE src)
    target_link_libraries(test_engineering_project_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_project_service PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_service
        COMMAND test_engineering_project_service
    )

    add_executable(test_engineering_project_domain
        tests/unit/test_ProjectRepository.cpp
    )
    target_include_directories(test_engineering_project_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_engineering_project_domain PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_domain
        COMMAND test_engineering_project_domain
    )
endif()
