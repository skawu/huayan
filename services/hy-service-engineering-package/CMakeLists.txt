huayan_hy_service_executable(hy-service-engineering-package
    SOURCES
        src/main.cpp
        src/PackageServiceImpl.cpp
        src/PackageRepository.cpp
        src/ReleaseBaselineFreeze.cpp
        src/ReleaseAuthority.cpp
        src/FormalRuntimePackageProducer.cpp
    LINK
        hy_application hy_domain hy_infrastructure hy_foundation
        hy_runtime_package_native
        Threads::Threads
    CONFIG config/default.json)
# G1.1: bundled canonical schema so normal users publish without manual env var.
target_compile_definitions(hy-service-engineering-package PRIVATE
    HUAYAN_DEFAULT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")

# B1 (P0-G): copy OpenSSL DLL next to the service exe so release signing can load it.
# The PRIVATE signing key is provided at sign time only, never shipped.
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
    add_custom_command(TARGET hy-service-engineering-package POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                "$<TARGET_FILE_DIR:hy-service-engineering-package>/libcrypto-3-x64.dll"
        COMMENT "Copying OpenSSL libcrypto DLL next to hy-service-engineering-package")
endif()

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_package_service
        tests/unit/test_PackageService.cpp
        SOURCES
            src/PackageServiceImpl.cpp
            src/PackageRepository.cpp
            src/ReleaseBaselineFreeze.cpp
            src/ReleaseAuthority.cpp
            src/FormalRuntimePackageProducer.cpp
        LINK
            hy_application hy_domain hy_infrastructure hy_foundation
            hy_runtime_package_native
        DEFINITIONS
            HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
            HUAYAN_SCHEMAS_DIR="${CMAKE_SOURCE_DIR}/schemas"
            HUAYAN_DEFAULT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    # E2: real service-process evidence — the test spawns the production executable.
    target_compile_definitions(test_engineering_package_service PRIVATE
        HUAYAN_PACKAGE_EXE_PATH="$<TARGET_FILE:hy-service-engineering-package>")
    add_dependencies(test_engineering_package_service hy-service-engineering-package)
    huayan_hy_service_test(test_engineering_package_domain
        tests/unit/test_PackageDomain.cpp)
    # P0-D/E1: formal RuntimePackage Producer verified by the NATIVE #2966
    # RuntimePackageAdmission (single authority, single library).
    huayan_hy_service_test(test_formal_runtime_package
        tests/unit/test_FormalRuntimePackage.cpp
        SOURCES
            src/ReleaseBaselineFreeze.cpp
            src/ReleaseAuthority.cpp
            src/FormalRuntimePackageProducer.cpp
        LINK
            hy_application hy_domain hy_infrastructure hy_foundation
            hy_runtime_package_native
        DEFINITIONS
            HUAYAN_EXAMPLES_DIR="${CMAKE_SOURCE_DIR}/examples/projects"
            HUAYAN_SCHEMAS_DIR="${CMAKE_SOURCE_DIR}/schemas"
            HUAYAN_DEFAULT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas"
            HUAYAN_TMP_DIR="${CMAKE_SOURCE_DIR}/tmp")

    # B1 (P0-G): copy OpenSSL DLL next to the test exe for release-authority EC verify.
    if(OpenSSL_FOUND AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
        add_custom_command(TARGET test_formal_runtime_package POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                    "$<TARGET_FILE_DIR:test_formal_runtime_package>/libcrypto-3-x64.dll"
            COMMENT "Copying OpenSSL libcrypto DLL next to test_formal_runtime_package")
    endif()

    # B2: controlled environment binding + fail-closed activation/recovery (native, Qt-free).
    huayan_hy_service_test(test_runtime_activation_native
        tests/unit/test_RuntimeActivationNative.cpp
        LINK
            hy_runtime_package_native
        EXTRA_INCLUDES
            ${CMAKE_SOURCE_DIR}/src/runtime)
endif()
