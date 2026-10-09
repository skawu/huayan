add_executable(hy_gateway_mqtt_flow_test
    gateway_mqtt_flow_test.cpp
)

target_link_libraries(hy_gateway_mqtt_flow_test PRIVATE
    hy_foundation
    hy_project_model
    hy_messaging
    hy_gateway
    hy_tags
    hy_binding
)

target_compile_features(hy_gateway_mqtt_flow_test PRIVATE cxx_std_20)

add_test(NAME hy_gateway_mqtt_flow_test COMMAND hy_gateway_mqtt_flow_test)
