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
huayan_add_unit_test(test_datasourcenode test_datasourcenode.cpp)
huayan_add_unit_test(test_tagquality test_tagquality.cpp)
if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_modbusadapter test_modbusadapter.cpp)
endif()
huayan_add_unit_test(test_alarmservice test_alarmservice.cpp)

# hy-tag-service unit test: standalone target that does NOT depend on HuayanShared
# (HuayanShared requires modbus which cannot be built in this environment)
add_executable(test_hytagservice test_hytagservice.cpp)
target_link_libraries(test_hytagservice PRIVATE hy_tags hy_messaging Qt6::Test)
target_include_directories(test_hytagservice PRIVATE ${CMAKE_SOURCE_DIR}/src ${CMAKE_SOURCE_DIR}/src/platform/common)
target_compile_features(test_hytagservice PRIVATE cxx_std_20)
add_test(NAME test_hytagservice COMMAND test_hytagservice)
set_tests_properties(test_hytagservice PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

huayan_add_unit_test(test_memorytrendservice test_memorytrendservice.cpp)
huayan_add_unit_test(test_projectvalidator test_projectvalidator.cpp)
huayan_add_unit_test(test_historyservice test_historyservice.cpp)

if(HUAYAN_BUILD_MODBUS)
    huayan_add_unit_test(test_datasourcemanager test_datasourcemanager.cpp)
endif()

huayan_add_unit_test(test_mockadapter test_mockadapter.cpp)

huayan_add_unit_test(test_runtimeauditlog test_runtimeauditlog.cpp)

# SIFB 注册表测试：额外链接 huayan_iec61499_model
huayan_add_unit_test(test_sifb test_sifb.cpp)
target_link_libraries(test_sifb PRIVATE huayan_iec61499_model)

# 消息总线 + Sparkplug 测试（独立目标，编译仅需要的源文件，避免预存依赖问题）
add_executable(test_hy_messaging
    test_hy_messaging.cpp
    ${CMAKE_SOURCE_DIR}/src/messaging/bus/HyEmbeddedBus.cpp
    ${CMAKE_SOURCE_DIR}/src/messaging/sparkplug/topic/SparkplugTopic.cpp
)
target_link_libraries(test_hy_messaging
    PRIVATE
    Qt6::Test
    hy_common
)
target_include_directories(test_hy_messaging
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/messaging
)
target_compile_features(test_hy_messaging PRIVATE cxx_std_20)
add_test(NAME test_hy_messaging COMMAND test_hy_messaging)
set_tests_properties(test_hy_messaging
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# Sparkplug B codec test
add_executable(test_sparkplugcodec test_sparkplugcodec.cpp)
target_link_libraries(test_sparkplugcodec
    PRIVATE
    hy_messaging
    Qt6::Test
)
target_include_directories(test_sparkplugcodec
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/messaging
    ${CMAKE_BINARY_DIR}/src/messaging
)
target_compile_features(test_sparkplugcodec PRIVATE cxx_std_20)
add_test(NAME test_sparkplugcodec COMMAND test_sparkplugcodec)
set_tests_properties(test_sparkplugcodec
    PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

# MQTT client test (requires Paho MQTT)
if(HUAYAN_BUILD_MQTT)
    huayan_add_unit_test(test_mqttclient test_mqttclient.cpp)
    target_link_libraries(test_mqttclient PRIVATE hy_messaging)
endif()
