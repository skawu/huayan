# ── 集成 open62541（第三方协议库，选项集中在 cmake/dependencies/Open62541.cmake） ──
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Open62541.cmake)
if(TARGET open62541::open62541)
    set(OPCUA_LINK open62541::open62541)
else()
    set(OPCUA_LINK open62541)
endif()

set(SRC
    src/main.cpp
    src/schema_wiring.cpp
    src/OpcuaRepository.cpp
    src/OpcuaServiceImpl.cpp)
huayan_hy_service_executable(hy-service-adapter-opcua
    SOURCES ${SRC}
    LINK ${OPCUA_LINK} hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_opcua_adapter
        tests/unit/test_OpcuaAdapter.cpp
        SOURCES src/OpcuaRepository.cpp src/OpcuaServiceImpl.cpp
        LINK ${OPCUA_LINK})
    huayan_hy_service_schema_test(test_adapter_opcua_schema_wiring)
endif()
