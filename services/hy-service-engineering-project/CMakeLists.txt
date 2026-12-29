huayan_hy_service_executable(hy-service-engineering-project
    SOURCES
        src/main.cpp
        src/ProjectServiceImpl.cpp
        src/ProjectRepository.cpp
        src/LegacyProjectConverter.cpp
        src/schema_wiring.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation
         hy_infrastructure_storage Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_project_service
        tests/unit/test_ProjectService.cpp
        SOURCES src/ProjectServiceImpl.cpp src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_infrastructure_storage)
    huayan_hy_service_test(test_engineering_project_domain
        tests/unit/test_ProjectRepository.cpp)
    huayan_hy_service_test(test_engineering_project_compat
        tests/unit/test_ProjectRepositoryCompat.cpp
        SOURCES src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_infrastructure_storage
        TIMEOUT 60)
    huayan_hy_service_test(test_engineering_project_legacy_converter
        tests/unit/test_LegacyProjectConverter.cpp
        SOURCES src/LegacyProjectConverter.cpp src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage
        TIMEOUT 60)
    huayan_hy_service_test(test_engineering_project_reader
        tests/unit/test_CanonicalProjectReader.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage)
    huayan_hy_service_test(test_engineering_project_physical_commit
        tests/unit/test_PhysicalFileCommit.cpp
        LINK hy_infrastructure hy_foundation Threads::Threads hy_infrastructure_storage
        TIMEOUT 60)
    huayan_hy_service_test(test_engineering_project_backup_restore
        tests/unit/test_ProjectBackupRestore.cpp
        SOURCES src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage Threads::Threads
        DEFINITIONS
            FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/contracts/project-document/candidate-1.0.0"
        TIMEOUT 60)
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        huayan_hy_service_test(test_engineering_project_backup_publish_outcome
            tests/unit/test_ProjectBackupPublishOutcome.cpp
            SOURCES src/ProjectRepository.cpp
            LINK hy_application hy_domain hy_infrastructure hy_foundation
                 hy_infrastructure_storage Threads::Threads
            DEFINITIONS
                FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/contracts/project-document/candidate-1.0.0"
            TIMEOUT 60)
        target_link_options(test_engineering_project_backup_publish_outcome PRIVATE "-Wl,--wrap=linkat")
    endif()
    huayan_hy_service_test(test_engineering_project_atomic_commit
        tests/unit/test_ProjectRepositoryAtomicCommit.cpp
        SOURCES src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage
        TIMEOUT 60)
    # ZT#75: actual separate-process death at the real stage fsync boundary;
    # wrap only this Linux test executable, never the production library.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_definitions(test_engineering_project_atomic_commit PRIVATE
            HUAYAN_TEST_LINUX_CRASH_RECOVERY
            HUAYAN_ZT75_FIXTURE="${CMAKE_SOURCE_DIR}/examples/projects/dual-pump-monitoring-canonical.hy")
        target_include_directories(test_engineering_project_atomic_commit PRIVATE
            "${CMAKE_SOURCE_DIR}/tests/assets/support")
        target_link_options(test_engineering_project_atomic_commit PRIVATE "-Wl,--wrap=fsync")
    endif()
    # #2199/#1177: canonical Reader enforces nested metadata/revision contracts.
    huayan_hy_service_test(test_engineering_project_nested_fields
        tests/unit/test_CanonicalNestedFields.cpp
        SOURCES src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage
        DEFINITIONS
            FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/contracts/project-document/candidate-1.0.0"
        TIMEOUT 60)
    huayan_hy_service_schema_test(test_engineering_project_schema_wiring)
    huayan_hy_service_test(test_engineering_project_document_schema
        tests/unit/test_project_document_schema.cpp
        SOURCES src/ProjectRepository.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
             hy_infrastructure_storage
        EXTRA_INCLUDES $<$<NOT:$<PLATFORM_ID:Windows>>:${CMAKE_SOURCE_DIR}/tests/support/posix>
        DEFINITIONS
            SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas"
            FIXTURE_DIR="${CMAKE_SOURCE_DIR}/tests/contracts/project-document/candidate-1.0.0")
endif()
