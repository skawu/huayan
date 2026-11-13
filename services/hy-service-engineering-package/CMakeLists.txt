huayan_hy_service_executable(hy-service-engineering-package
    SOURCES
        src/main.cpp
        src/PackageServiceImpl.cpp
        src/PackageRepository.cpp
        src/ReleaseBaselineFreeze.cpp
        src/FormalRuntimePackageProducer.cpp
        src/runtime_native/RuntimePackageAdmission.cpp
        src/runtime_native/RuntimePackageIntegrity.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_package_service
        tests/unit/test_PackageService.cpp
        SOURCES
            src/PackageServiceImpl.cpp
            src/PackageRepository.cpp
            src/ReleaseBaselineFreeze.cpp
            src/FormalRuntimePackageProducer.cpp
            src/runtime_native/RuntimePackageAdmission.cpp
            src/runtime_native/RuntimePackageIntegrity.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
        DEFINITIONS
            HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
            HUAYAN_SCHEMAS_DIR="${CMAKE_SOURCE_DIR}/schemas")
    # E2: real service-process evidence — the test spawns the production executable.
    target_compile_definitions(test_engineering_package_service PRIVATE
        HUAYAN_PACKAGE_EXE_PATH="$<TARGET_FILE:hy-service-engineering-package>")
    add_dependencies(test_engineering_package_service hy-service-engineering-package)
    huayan_hy_service_test(test_engineering_package_domain
        tests/unit/test_PackageDomain.cpp)
    # P0-D: formal RuntimePackage Producer verified by the NATIVE #2966 RuntimePackageAdmission
    # (single authority). The native RuntimePackageAdmission.cpp/.h are vendored verbatim
    # from #2966 so the package digest + admit() boundary are reused, not reimplemented.
    huayan_hy_service_test(test_formal_runtime_package
        tests/unit/test_FormalRuntimePackage.cpp
        SOURCES
            src/ReleaseBaselineFreeze.cpp
            src/FormalRuntimePackageProducer.cpp
            src/runtime_native/RuntimePackageAdmission.cpp
            src/runtime_native/RuntimePackageIntegrity.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation
        DEFINITIONS
            HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
            HUAYAN_SCHEMAS_DIR="${CMAKE_SOURCE_DIR}/schemas"
            HUAYAN_TMP_DIR="${CMAKE_SOURCE_DIR}/tmp")
endif()
