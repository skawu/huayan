add_library(hy_adapters ${HUAYAN_LIB_TYPE}
    mock-sparkplug/hy_mock_sparkplug_adapter.cpp
    mqtt-bridge/hy_mqtt_runtime_adapter.cpp
)

target_include_directories(hy_adapters PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(hy_adapters PUBLIC hy_messaging)

# #1187: the MQTT session boundary owns the protocol client.  It links the
# bundled paho.mqtt.**c** library (the repository vendors paho.mqtt.c, not
# paho.mqtt.cpp).  Resolution is centralised in cmake/dependencies/PahoMqtt.cmake.
if(HUAYAN_BUILD_MQTT)
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    huayan_resolve_paho_mqtt(PAHO_C_TARGET)
    # Scoped Runtime sample admission uses the existing locked header-only
    # JSON parser, without changing the Qt-free protocol boundary.
    if(NOT TARGET rapidjson)
        message(FATAL_ERROR "Scoped MQTT tag admission requires the locked RapidJSON headers.")
    endif()
    target_link_libraries(hy_adapters PRIVATE ${PAHO_C_TARGET} rapidjson)
    target_compile_definitions(hy_adapters PRIVATE HUAYAN_MQTT_ADAPTER=1)
else()
    # Without the protocol library the boundary is not built; the Runtime then
    # fails closed on connect (no fabricated data).
    target_compile_definitions(hy_adapters PRIVATE HUAYAN_MQTT_ADAPTER=0)
endif()

target_compile_features(hy_adapters PUBLIC cxx_std_20)
