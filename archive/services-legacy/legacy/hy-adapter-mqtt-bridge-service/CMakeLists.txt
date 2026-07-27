add_library(hy_adapter_mqtt_bridge_service_lib STATIC
    src/HyMqttBridgeService.cpp
)

target_include_directories(hy_adapter_mqtt_bridge_service_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(hy_adapter_mqtt_bridge_service_lib PUBLIC
    hy_common
    hy_messaging
    hy_gateway
)

target_compile_features(hy_adapter_mqtt_bridge_service_lib PUBLIC cxx_std_20)

add_executable(hy-adapter-mqtt-bridge-service
    src/main.cpp
)

target_link_libraries(hy-adapter-mqtt-bridge-service PRIVATE
    hy_adapter_mqtt_bridge_service_lib
)

target_compile_features(hy-adapter-mqtt-bridge-service PRIVATE cxx_std_20)

install(TARGETS hy-adapter-mqtt-bridge-service
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
