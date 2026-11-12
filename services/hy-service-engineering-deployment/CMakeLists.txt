huayan_hy_service_executable(hy-service-engineering-deployment
    SOURCES
        src/main.cpp
        src/DeploymentServiceImpl.cpp
        src/DeploymentRepository.cpp
    LINK hy_application hy_domain hy_infrastructure hy_foundation Threads::Threads
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_engineering_deployment_service
        tests/unit/test_DeploymentService.cpp
        SOURCES src/DeploymentServiceImpl.cpp src/DeploymentRepository.cpp
        EXTRA_INCLUDES $<$<NOT:$<PLATFORM_ID:Windows>>:${CMAKE_SOURCE_DIR}/tests/support/posix>
        LINK hy_application hy_domain hy_infrastructure)
    huayan_hy_service_test(test_engineering_deployment_domain
        tests/unit/test_DeploymentDomain.cpp)
endif()
