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

# 受控运行契约严格失败关闭测试（Issue #1188），不依赖 MQTT 构建开关。
add_executable(test_hy_runtime_contracts test_hy_runtime_contracts.cpp)
target_link_libraries(test_hy_runtime_contracts
    PRIVATE
    hy_messaging
    Qt6::Test
)
target_include_directories(test_hy_runtime_contracts
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/messaging
)
target_compile_features(test_hy_runtime_contracts PRIVATE cxx_std_20)
add_test(NAME test_hy_runtime_contracts COMMAND test_hy_runtime_contracts)
set_tests_properties(test_hy_runtime_contracts PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

# SIFB 注册表测试：额外链接 huayan_iec61499_model
huayan_add_unit_test(test_sifb test_sifb.cpp)
target_link_libraries(test_sifb PRIVATE huayan_iec61499_model)

# ── Issue #1187：MQTT Adapter 边界 ──────────────────────────────

# 架构边界扫描：src/adapters 不得依赖 Qt；apps/runtime 不得出现 paho-mqtt-cpp。
# 纯文本扫描，不依赖 MQTT 构建开关。
add_executable(test_runtime_mqtt_boundary test_runtime_mqtt_boundary.cpp)
target_link_libraries(test_runtime_mqtt_boundary PRIVATE Qt6::Test)
target_compile_definitions(test_runtime_mqtt_boundary
    PRIVATE HUAYAN_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
target_compile_features(test_runtime_mqtt_boundary PRIVATE cxx_std_20)
add_test(NAME test_runtime_mqtt_boundary COMMAND test_runtime_mqtt_boundary)
set_tests_properties(test_runtime_mqtt_boundary
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

if(HUAYAN_BUILD_MQTT)
    # MQTT C Adapter：连接失败、断开、消息到达、发布失败。
    add_executable(test_hy_mqtt_adapter test_hy_mqtt_adapter.cpp)
    target_link_libraries(test_hy_mqtt_adapter PRIVATE hy_adapters hy_messaging Qt6::Test)
    target_include_directories(test_hy_mqtt_adapter PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_compile_features(test_hy_mqtt_adapter PRIVATE cxx_std_20)
    add_test(NAME test_hy_mqtt_adapter COMMAND test_hy_mqtt_adapter)
    set_tests_properties(test_hy_mqtt_adapter
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # Adapter → 受控端口 → Qt 投影：数据传递与 mock 规则。
    add_executable(test_runtime_projection
        test_runtime_projection.cpp
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.h
        ${CMAKE_SOURCE_DIR}/apps/runtime/src/dashboard/MqttDataBridge.cpp
    )
    target_link_libraries(test_runtime_projection PRIVATE hy_adapters hy_messaging Qt6::Test)
    target_include_directories(test_runtime_projection
        PRIVATE
        ${CMAKE_SOURCE_DIR}/src
        ${CMAKE_SOURCE_DIR}/apps/runtime/src
    )
    target_compile_features(test_runtime_projection PRIVATE cxx_std_20)
    add_test(NAME test_runtime_projection COMMAND test_runtime_projection)
    set_tests_properties(test_runtime_projection
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
