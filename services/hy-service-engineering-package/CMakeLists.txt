huayan_hy_service_executable(hy-service-engineering-package
    SOURCES
        src/main.cpp
        src/PackageServiceImpl.cpp
        src/PackageRepository.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_package_service
        tests/unit/test_PackageService.cpp
        SOURCES src/PackageServiceImpl.cpp src/PackageRepository.cpp
        LINK hy_application hy_domain hy_infrastructure)
    huayan_hy_service_test(test_engineering_package_domain
        tests/unit/test_PackageDomain.cpp)

    # Formal RuntimePackage: Producer + SHA-256 admission + activation/recovery.
    # Delivers the Designer -> formal RuntimePackage -> independent Runtime closed loop
    # (NOT the S0 Trial bundle). Verified on a real pump project and a non-pump tank
    # project; tamper and environment-mismatch are rejected.
    huayan_hy_service_test(test_formal_runtime_package
        tests/unit/test_FormalRuntimePackage.cpp
        SOURCES
            src/FormalRuntimePackageProducer.cpp
            src/FormalRuntimePackageAdmission.cpp
            src/sha256_util.cpp
        LINK hy_application hy_domain hy_infrastructure hy_foundation)
    target_compile_definitions(test_formal_runtime_package PRIVATE
        HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
        HUAYAN_TMP_DIR="${CMAKE_SOURCE_DIR}/tmp")
endif()
