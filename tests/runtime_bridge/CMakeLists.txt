find_package(Qt6 6.8 REQUIRED COMPONENTS Core Test)

add_executable(hy_runtime_bridge_test
    runtime_bridge_test.cpp
    ../../apps/runtime/src/bridge/HyRuntimeBridge.h
    ../../apps/runtime/src/bridge/HyRuntimeBridge.cpp
)

target_include_directories(hy_runtime_bridge_test PRIVATE
    ../../apps/runtime/src
)

target_link_libraries(hy_runtime_bridge_test PRIVATE
    Qt6::Core
    Qt6::Test
    hy_foundation
    hy_binding
)

target_compile_features(hy_runtime_bridge_test PRIVATE cxx_std_20)

add_test(NAME hy_runtime_bridge_test COMMAND hy_runtime_bridge_test)
