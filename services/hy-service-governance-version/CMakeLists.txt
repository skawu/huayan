huayan_hy_service_executable(hy-service-governance-version
    SOURCES
        src/main.cpp
        src/VersionServiceImpl.cpp
        src/VersionRepository.cpp
    LINK hy_application hy_domain hy_infrastructure Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_governance_version_service
        tests/unit/test_VersionService.cpp
        SOURCES src/VersionServiceImpl.cpp src/VersionRepository.cpp
        LINK hy_application hy_domain hy_infrastructure)
    huayan_hy_service_test(test_governance_version_domain
        tests/unit/test_VersionDomain.cpp)
endif()
