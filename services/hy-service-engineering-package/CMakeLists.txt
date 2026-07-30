add_executable(hy-service-engineering-package
    src/main.cpp
    src/PackageServiceImpl.cpp
    src/PackageRepository.cpp
)

target_include_directories(hy-service-engineering-package PRIVATE src)
target_link_libraries(hy-service-engineering-package PRIVATE
    hy_application
    hy_domain
    hy_infrastructure
    hy_foundation
    Threads::Threads
)
target_compile_features(hy-service-engineering-package PRIVATE cxx_std_20)

install(TARGETS hy-service-engineering-package
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-engineering-package
    )
endif()

if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(test_engineering_package_service
        tests/unit/test_PackageService.cpp
        src/PackageServiceImpl.cpp
        src/PackageRepository.cpp
    )
    target_include_directories(test_engineering_package_service PRIVATE src)
    target_link_libraries(test_engineering_package_service PRIVATE
        hy_application
        hy_domain
        hy_infrastructure
    )
    target_compile_features(test_engineering_package_service PRIVATE cxx_std_20)
    add_test(NAME test_engineering_package_service
        COMMAND test_engineering_package_service
    )

    add_executable(test_engineering_package_domain
        tests/unit/test_PackageDomain.cpp
    )
    target_include_directories(test_engineering_package_domain PRIVATE
        src
        ${CMAKE_SOURCE_DIR}/src/application/include
        ${CMAKE_SOURCE_DIR}/src/domain/include
        ${CMAKE_SOURCE_DIR}/src/foundation/include
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
    )
    target_compile_features(test_engineering_package_domain PRIVATE cxx_std_20)
    add_test(NAME test_engineering_package_domain
        COMMAND test_engineering_package_domain
    )
endif()
