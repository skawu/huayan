# ── 集成 paho.mqtt.c（第三方协议库，选项集中在 cmake/dependencies/PahoMqtt.cmake） ──
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake)
if(TARGET paho-mqtt3c-static)
    set(PAHO_LINK paho-mqtt3c-static)
else()
    set(PAHO_LINK paho-mqtt3c)
endif()

set(SRC
    src/main.cpp
    src/schema_wiring.cpp
    src/MqttRepository.cpp
    src/MqttServiceImpl.cpp)
huayan_hy_service_executable(hy-service-adapter-mqtt
    SOURCES ${SRC}
    LINK ${PAHO_LINK} hy_foundation
    CONFIG config/default.json)

if(HUAYAN_BUILD_TESTS)
    huayan_hy_service_test(test_mqtt_adapter
        tests/unit/test_MqttAdapter.cpp
        SOURCES src/MqttRepository.cpp src/MqttServiceImpl.cpp
        LINK ${PAHO_LINK})
    huayan_hy_service_schema_test(test_adapter_mqtt_schema_wiring)
endif()
