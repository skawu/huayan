add_executable(hy_v0_2_minimal_runtime_flow_test
    minimal_runtime_flow_test.cpp
)

target_link_libraries(hy_v0_2_minimal_runtime_flow_test PRIVATE
    hy_common
    hy_project_model
    hy_messaging
    hy_adapters
    hy_tags
    hy_binding
)

target_compile_features(hy_v0_2_minimal_runtime_flow_test PRIVATE cxx_std_20)

add_test(NAME hy_v0_2_minimal_runtime_flow_test COMMAND hy_v0_2_minimal_runtime_flow_test)

# foundation 配置加载器（rapidjson）单元测试
add_executable(hy_foundation_config_test
    config_loader_test.cpp
)

target_link_libraries(hy_foundation_config_test PRIVATE
    hy_foundation
)

target_compile_features(hy_foundation_config_test PRIVATE cxx_std_20)

add_test(NAME hy_foundation_config_test COMMAND hy_foundation_config_test)
