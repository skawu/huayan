# 引入 bundled libmodbus 协议库
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/LibModbus.cmake)
huayan_add_bundled_libmodbus(${CMAKE_SOURCE_DIR}/depends/libmodbus)

set(MBSRC
    src/main.cpp
    src/schema_wiring.cpp
    src/ModbusRepository.cpp
    src/ModbusServiceImpl.cpp)
huayan_hy_service_executable(hy-service-adapter-modbus
    SOURCES ${MBSRC}
    LINK libmodbus::libmodbus hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_modbus_adapter
        tests/unit/test_ModbusAdapter.cpp
        SOURCES src/ModbusRepository.cpp src/ModbusServiceImpl.cpp
        LINK libmodbus::libmodbus)
    huayan_hy_service_schema_test(test_adapter_modbus_schema_wiring)
endif()
