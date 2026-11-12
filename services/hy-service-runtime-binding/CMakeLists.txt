huayan_hy_service_executable(hy-service-runtime-binding
    SOURCES
        src/main.cpp
        src/BindingRepository.cpp
        src/BindingServiceImpl.cpp
        src/BindingPortService.cpp
    LINK hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_runtime_binding_domain
        tests/unit/test_RuntimeBindingDomain.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_runtime_binding_service
        tests/unit/test_RuntimeBindingService.cpp
        SOURCES src/BindingRepository.cpp src/BindingServiceImpl.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_binding_port_service
        tests/unit/test_BindingPortService.cpp
        SOURCES src/BindingRepository.cpp src/BindingPortService.cpp
        LINK hy_foundation)
endif()
