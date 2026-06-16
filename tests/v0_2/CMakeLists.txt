find_package(Qt6 6.8 REQUIRED COMPONENTS Core Test)

add_executable(hy_v0_2_minimal_runtime_flow_test
    minimal_runtime_flow_test.cpp
)

target_link_libraries(hy_v0_2_minimal_runtime_flow_test
    PRIVATE
        Qt6::Core
        Qt6::Test
        hy_project_model
        hy_messaging
        hy_adapters
        hy_tags
        hy_binding
)

target_compile_features(hy_v0_2_minimal_runtime_flow_test PRIVATE cxx_std_20)

add_test(NAME hy_v0_2_minimal_runtime_flow_test COMMAND hy_v0_2_minimal_runtime_flow_test)
