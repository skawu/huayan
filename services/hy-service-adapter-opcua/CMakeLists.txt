set(SRC src/main.cpp
    src/schema_wiring.cpp src/OpcuaRepository.cpp src/OpcuaServiceImpl.cpp)
set(LIB_SRC src/OpcuaRepository.cpp src/OpcuaServiceImpl.cpp)

# ── 集成 open62541（第三方协议库，选项集中在 cmake/dependencies/Open62541.cmake） ──
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Open62541.cmake)
if(TARGET open62541::open62541)
    set(OPCUA_LINK open62541::open62541)
else()
    set(OPCUA_LINK open62541)
endif()

add_executable(hy-service-adapter-opcua ${SRC})
target_include_directories(hy-service-adapter-opcua PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-adapter-opcua PRIVATE cxx_std_20)
target_link_libraries(hy-service-adapter-opcua PRIVATE ${OPCUA_LINK} hy_foundation)
install(TARGETS hy-service-adapter-opcua RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-adapter-opcua)
endif()
if(HUAYAN_BUILD_TESTS)
  add_executable(test_opcua_adapter tests/unit/test_OpcuaAdapter.cpp ${LIB_SRC})
  target_include_directories(test_opcua_adapter PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_opcua_adapter PRIVATE cxx_std_20)
  target_link_libraries(test_opcua_adapter PRIVATE ${OPCUA_LINK})
  add_test(NAME test_opcua_adapter COMMAND test_opcua_adapter)
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_adapter_opcua_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_adapter_opcua_schema_wiring PRIVATE src)
    target_link_libraries(test_adapter_opcua_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_adapter_opcua_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_adapter_opcua_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_adapter_opcua_schema_wiring
        COMMAND test_adapter_opcua_schema_wiring
    )
endif()
