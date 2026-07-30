add_executable(hy-service-engineering-deployment
    src/main.cpp
    src/DeploymentServiceImpl.cpp
    src/DeploymentRepository.cpp
)

target_include_directories(hy-service-engineering-deployment PRIVATE src)
target_link_libraries(hy-service-engineering-deployment PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    hy_foundation
    Threads::Threads
)
target_compile_features(hy-service-engineering-deployment PRIVATE cxx_std_20)

install(TARGETS hy-service-engineering-deployment
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-deployment
    )
endif()

if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_engineering_deployment_service
        tests/unit/test_DeploymentService.cpp
        src/DeploymentServiceImpl.cpp
        src/DeploymentRepository.cpp
    )
    target_include_directories(test_engineering_deployment_service PRIVATE src)
    if(NOT WIN32)
        target_include_directories(test_engineering_deployment_service PRIVATE
            ${CMAKE_SOURCE_DIR}/tests/support/posix
        )
    endif()
    target_link_libraries(test_engineering_deployment_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_deployment_service PRIVATE cxx_std_20)
    add_test(NAME test_engineering_deployment_service
        COMMAND test_engineering_deployment_service
    )

    add_executable(test_engineering_deployment_domain
        tests/unit/test_DeploymentDomain.cpp
    )
    target_include_directories(test_engineering_deployment_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_engineering_deployment_domain PRIVATE cxx_std_20)
    add_test(NAME test_engineering_deployment_domain
        COMMAND test_engineering_deployment_domain
    )
endif()
