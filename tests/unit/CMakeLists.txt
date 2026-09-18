# Huayan Unit Tests
#
# Tests use Qt6::Test and link against the shared Huayan core library.

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_unit_test target source)
    add_executable(${target}
        ${source}
    )
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src/common
    )
    add_test(NAME ${target}
        COMMAND ${target}
    )
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

huayan_add_unit_test(test_runtimedatabridge test_runtimedatabridge.cpp)
huayan_add_unit_test(test_bindingengine test_bindingengine.cpp)

# #1187 — Runtime/Adapter MQTT boundary (unit + contract + integration + boundary).
add_executable(test_mqtt_boundary
    test_mqtt_boundary.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/control/ActionExecutor.cpp
    ${CMAKE_SOURCE_DIR}/apps/runtime/src/control/ActionExecutor.h
    ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/HyMqttRuntimeAdapter.cpp
    ${CMAKE_SOURCE_DIR}/src/adapters/mqtt-bridge/HyMqttRuntimeAdapter.h
)
target_link_libraries(test_mqtt_boundary
    PRIVATE
    HuayanShared
    Qt6::Test
    Qt6::Quick
    Qt6::Qml
    hy_messaging
)
target_include_directories(test_mqtt_boundary
    PRIVATE
    ${CMAKE_SOURCE_DIR}/apps/runtime/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_SOURCE_DIR}/src/adapters
)

# #1187 R2-1: the test now exercises the real adapter, so it needs the bundled
# paho.mqtt.**c** async library (the repository vendors paho.mqtt.c only).
if(HUAYAN_BUILD_MQTT)
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    huayan_resolve_paho_mqtt(PAHO_C_TEST_TARGET)
    target_link_libraries(test_mqtt_boundary PRIVATE ${PAHO_C_TEST_TARGET})
    target_compile_definitions(test_mqtt_boundary PRIVATE HUAYAN_MQTT_ADAPTER=1)
else()
    target_compile_definitions(test_mqtt_boundary PRIVATE HUAYAN_MQTT_ADAPTER=0)
endif()

target_compile_definitions(test_mqtt_boundary
    PRIVATE
    HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}"
)
set_target_properties(test_mqtt_boundary PROPERTIES AUTOMOC ON)
add_test(NAME test_mqtt_boundary COMMAND test_mqtt_boundary)
set_tests_properties(test_mqtt_boundary PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
huayan_add_unit_test(test_projectfilereader test_projectfilereader.cpp)
target_compile_definitions(test_projectfilereader PRIVATE TESTDATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test_projectfilereader_data")
huayan_add_unit_test(test_statictagservice test_statictagservice.cpp)
huayan_add_unit_test(test_actionexecutor test_actionexecutor.cpp)
target_link_libraries(test_actionexecutor PRIVATE HuayanUiBridge)
target_include_directories(test_actionexecutor PRIVATE ${CMAKE_SOURCE_DIR}/src)
huayan_add_unit_test(test_datasourcenode test_datasourcenode.cpp)
huayan_add_unit_test(test_tagquality test_tagquality.cpp)
if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_modbusadapter test_modbusadapter.cpp)
endif()
huayan_add_unit_test(test_alarmservice test_alarmservice.cpp)
huayan_add_unit_test(test_memorytrendservice test_memorytrendservice.cpp)
huayan_add_unit_test(test_projectvalidator test_projectvalidator.cpp)
huayan_add_unit_test(test_historyservice test_historyservice.cpp)

if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_datasourcemanager test_datasourcemanager.cpp)
endif()

huayan_add_unit_test(test_mockadapter test_mockadapter.cpp)

huayan_add_unit_test(test_runtimeauditlog test_runtimeauditlog.cpp)

add_executable(test_hy_embedded_bus test_hy_embedded_bus.cpp)
target_link_libraries(test_hy_embedded_bus
    PRIVATE
    hy_messaging
    Qt6::Test
)
target_include_directories(test_hy_embedded_bus
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/messaging
)
target_compile_features(test_hy_embedded_bus PRIVATE cxx_std_20)
add_test(NAME test_hy_embedded_bus COMMAND test_hy_embedded_bus)
set_tests_properties(test_hy_embedded_bus PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# SIFB 注册表测试：额外链接 huayan_iec61499_model
huayan_add_unit_test(test_sifb test_sifb.cpp)
target_link_libraries(test_sifb PRIVATE huayan_iec61499_model)

# Engineering canonical contract (#2714): compile-time proof that ALL canonical engineering
# headers coexist in one TU (a re-appearing duplicate definition breaks the build), plus
# canonical semantic locking (validation pass criteria, ProjectStatus::Frozen, defaults).
huayan_add_unit_test(test_engineering_canonical_contract test_engineering_canonical_contract.cpp)
target_include_directories(test_engineering_canonical_contract PRIVATE
    ${CMAKE_SOURCE_DIR}/src/domain/include)
