huayan_hy_service_executable(hy-service-runtime-engine
    SOURCES
        src/main.cpp
        src/schema_wiring.cpp
        src/RuntimeServiceImpl.cpp
        src/RuntimePortService.cpp
    LINK hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_runtime_engine_domain
        tests/unit/test_RuntimeEngineDomain.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_runtime_engine_service
        tests/unit/test_RuntimeEngineService.cpp
        SOURCES src/RuntimeServiceImpl.cpp
        LINK hy_foundation)
    huayan_hy_service_test(test_runtime_port_service
        tests/unit/test_RuntimePortService.cpp
        SOURCES src/RuntimePortService.cpp
        LINK hy_foundation)
    huayan_hy_service_schema_test(test_runtime_engine_schema_wiring)
endif()
