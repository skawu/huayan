huayan_hy_service_executable(hy-service-engineering-release
    SOURCES
        src/main.cpp
        src/ReleaseServiceImpl.cpp
        src/ReleaseRepository.cpp
    LINK hy_application hy_domain hy_infrastructure Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_release_service
        tests/unit/test_ReleaseService.cpp
        SOURCES src/ReleaseServiceImpl.cpp src/ReleaseRepository.cpp
        LINK hy_application hy_domain hy_infrastructure)
    huayan_hy_service_test(test_engineering_release_domain
        tests/unit/test_ReleaseDomain.cpp)
endif()
