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
endif()
