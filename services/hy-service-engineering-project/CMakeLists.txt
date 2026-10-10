add_executable(hy-service-engineering-project
    src/main.cpp
    src/ProjectServiceImpl.cpp
    src/ProjectRepository.cpp
    src/LegacyProjectConverter.cpp
    src/schema_wiring.cpp
    ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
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
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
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

    # ── #2665 Phase D：canonical opaque content 兼容推导的有界回归 ────────
    # 终止性由 ctest TIMEOUT 机械保证：若实现退化为非前进（游标不前进的
    # 旋转），该测试不会返回，TIMEOUT 判定失败 —— 无需人工/结构性推理。
    add_executable(test_engineering_project_compat
        tests/unit/test_ProjectRepositoryCompat.cpp
        src/ProjectRepository.cpp
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
    )
    target_include_directories(test_engineering_project_compat PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_link_libraries(test_engineering_project_compat PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_project_compat PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_compat
        COMMAND test_engineering_project_compat
    )
    set_tests_properties(test_engineering_project_compat PROPERTIES TIMEOUT 60)

    # ── #960：LegacyProjectV0 -> canonical ProjectDocument 转换矩阵 ───────
    add_executable(test_engineering_project_legacy_converter
        tests/unit/test_LegacyProjectConverter.cpp
        src/LegacyProjectConverter.cpp
        src/ProjectRepository.cpp
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
    )
    target_include_directories(test_engineering_project_legacy_converter PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_link_libraries(test_engineering_project_legacy_converter PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
    )
    target_compile_features(test_engineering_project_legacy_converter PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_legacy_converter
        COMMAND test_engineering_project_legacy_converter
    )
    # 有界执行护栏：转换必须在 deadline 内返回（非前进实现由 ctest 机械捕获）
    set_tests_properties(test_engineering_project_legacy_converter PROPERTIES TIMEOUT 60)

    # ── #973（TD-03）：canonical content.data -> 运行时结构化读取回归 ────────
    add_executable(test_engineering_project_reader
        tests/unit/test_CanonicalProjectReader.cpp
    )
    target_include_directories(test_engineering_project_reader PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_link_libraries(test_engineering_project_reader PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
    )
    target_compile_features(test_engineering_project_reader PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_reader
        COMMAND test_engineering_project_reader
    )

    # ── #2684：物理原子提交聚焦回归矩阵（TD-11 WBS-04）────────────────────
    add_executable(test_engineering_project_physical_commit
        tests/unit/test_PhysicalFileCommit.cpp
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
    )
    target_include_directories(test_engineering_project_physical_commit PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
    )
    target_link_libraries(test_engineering_project_physical_commit PRIVATE
        hy_infrastructure
        hy_foundation
        Threads::Threads
    )
    target_compile_features(test_engineering_project_physical_commit PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_physical_commit
        COMMAND test_engineering_project_physical_commit
    )
    set_tests_properties(test_engineering_project_physical_commit PROPERTIES TIMEOUT 60)

    # ── #2684 R6：repository memory-ordering 回归（TD-11 WBS-04）──────────
    add_executable(test_engineering_project_atomic_commit
        tests/unit/test_ProjectRepositoryAtomicCommit.cpp
        src/ProjectRepository.cpp
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
    )
    target_include_directories(test_engineering_project_atomic_commit PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_link_libraries(test_engineering_project_atomic_commit PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
    )
    target_compile_features(test_engineering_project_atomic_commit PRIVATE cxx_std_20)
    add_test(NAME test_engineering_project_atomic_commit
        COMMAND test_engineering_project_atomic_commit
    )
    set_tests_properties(test_engineering_project_atomic_commit PROPERTIES TIMEOUT 60)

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
        ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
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
