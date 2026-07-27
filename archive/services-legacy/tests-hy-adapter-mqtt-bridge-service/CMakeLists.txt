add_executable(hy_adapter_mqtt_bridge_service_test
    mqtt_bridge_service_test.cpp
)

target_link_libraries(hy_adapter_mqtt_bridge_service_test PRIVATE
    hy_common
    hy_project_model
    hy_messaging
    hy_gateway
    hy_tags
    hy_binding
    hy_adapter_mqtt_bridge_service_lib
)

target_compile_features(hy_adapter_mqtt_bridge_service_test PRIVATE cxx_std_20)

add_test(NAME hy_adapter_mqtt_bridge_service_test COMMAND hy_adapter_mqtt_bridge_service_test)
