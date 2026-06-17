# Huayan Gateway Layer
#
# Standard C++ gateway framework. No Qt dependency.
# External protocol dependencies must pass license review before being added.

add_library(hy_gateway STATIC
    core/HyGatewayRegistry.cpp
    core/HyGatewayRuntime.cpp
    bus/HyGatewayBusBridge.cpp
    adapters/mqtt/HyMqttAdapter.cpp
)

target_include_directories(hy_gateway
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_gateway PUBLIC
    hy_common
    hy_messaging
)

target_compile_features(hy_gateway PUBLIC cxx_std_20)
