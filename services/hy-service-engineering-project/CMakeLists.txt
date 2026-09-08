add_executable(hy-service-engineering-project
    src/main.cpp
    src/ProjectServiceImpl.cpp
    src/ProjectRepository.cpp
    src/schema_wiring.cpp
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
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-project
    )
endif()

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

    # ── schema 接线自检（T6-4）─────────────────────────────
    add_executable(test_engineering_project_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_engineering_project_schema_wiring PRIVATE src)
    target_link_libraries(test_engineering_project_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_engineering_project_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_engineering_project_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_engineering_project_schema_wiring
        COMMAND test_engineering_project_schema_wiring
    )

    # ── 真实数据 schema 校验打通（T6-4）────────────────────
    add_executable(test_engineering_project_document_schema
        tests/unit/test_project_document_schema.cpp
        src/ProjectRepository.cpp
    )
    target_include_directories(test_engineering_project_document_schema PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    if(NOT WIN32)
        target_include_directories(test_engineering_project_document_schema PRIVATE
            ${CMAKE_SOURCE_DIR}/tests/support/posix
        )
    endif()
    target_link_libraries(test_engineering_project_document_schema PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
    )
    target_compile_features(test_engineering_project_document_schema PRIVATE cxx_std_20)
    target_compile_definitions(test_engineering_project_document_schema PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas"
        FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/contracts/project-document/candidate-1.0.0")
    add_test(NAME test_engineering_project_document_schema
        COMMAND test_engineering_project_document_schema
    )

endif()
