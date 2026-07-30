set(MBSRC src/main.cpp
    src/schema_wiring.cpp src/ModbusRepository.cpp src/ModbusServiceImpl.cpp)
set(MB_LIB_SRC src/ModbusRepository.cpp src/ModbusServiceImpl.cpp)

# 引入 bundled libmodbus 协议库
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/LibModbus.cmake)
huayan_add_bundled_libmodbus(${CMAKE_SOURCE_DIR}/dependence/libmodbus)

add_executable(hy-service-adapter-modbus ${MBSRC})
target_include_directories(hy-service-adapter-modbus PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-adapter-modbus PRIVATE cxx_std_20)
target_link_libraries(hy-service-adapter-modbus PRIVATE libmodbus::libmodbus hy_foundation)
install(TARGETS hy-service-adapter-modbus RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-adapter-modbus)
endif()
if(HUAYAN_BUILD_TESTS)
  add_executable(test_modbus_adapter tests/unit/test_ModbusAdapter.cpp ${MB_LIB_SRC})
  target_include_directories(test_modbus_adapter PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_modbus_adapter PRIVATE cxx_std_20)
  target_link_libraries(test_modbus_adapter PRIVATE libmodbus::libmodbus)
  add_test(NAME test_modbus_adapter COMMAND test_modbus_adapter)
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_adapter_modbus_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_adapter_modbus_schema_wiring PRIVATE src)
    target_link_libraries(test_adapter_modbus_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_adapter_modbus_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_adapter_modbus_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_adapter_modbus_schema_wiring
        COMMAND test_adapter_modbus_schema_wiring
    )
endif()
