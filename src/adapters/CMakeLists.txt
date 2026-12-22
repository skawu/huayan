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
    target_link_libraries(hy_adapters PRIVATE ${PAHO_C_TARGET})
    target_compile_definitions(hy_adapters PRIVATE HUAYAN_MQTT_ADAPTER=1)
else()
    # Without the protocol library the boundary is not built; the Runtime then
    # fails closed on connect (no fabricated data).
    target_compile_definitions(hy_adapters PRIVATE HUAYAN_MQTT_ADAPTER=0)
endif()

target_compile_features(hy_adapters PUBLIC cxx_std_20)

# Designer's explicit read-only diagnostics and the MQTT service consume the
# SAME repository/connection implementation. Keep the Runtime Async boundary
# separate: enabling Designer diagnostics must not activate Runtime-only tests.
if(_huayan_wants_designer OR (HUAYAN_BUILD_SERVICE_SKELETONS AND HUAYAN_BUILD_MQTT))
    include("${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake")
    if(TARGET paho-mqtt3c-static)
        set(_huayan_paho_sync paho-mqtt3c-static)
    elseif(TARGET paho-mqtt3c)
        set(_huayan_paho_sync paho-mqtt3c)
    else()
        message(FATAL_ERROR "MQTT observation requires the Paho synchronous target")
    endif()
    set(_huayan_mqtt_repo_dir "${CMAKE_SOURCE_DIR}/services/hy-service-adapter-mqtt/src")
    add_library(hy_mqtt_observer STATIC "${_huayan_mqtt_repo_dir}/MqttRepository.cpp")
    set_target_properties(hy_mqtt_observer PROPERTIES
        POSITION_INDEPENDENT_CODE ON AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(hy_mqtt_observer PUBLIC "${_huayan_mqtt_repo_dir}")
    target_link_libraries(hy_mqtt_observer PUBLIC hy_domain ${_huayan_paho_sync})
    target_compile_features(hy_mqtt_observer PUBLIC cxx_std_20)
endif()
