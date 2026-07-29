# Huayan Gateway Layer
#
# Standard C++ gateway framework. No Qt dependency.
# External protocol dependencies must pass license review before being added.

add_library(hy_gateway_core INTERFACE)

target_include_directories(hy_gateway_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_gateway_core INTERFACE hy_application hy_protocols)
target_compile_features(hy_gateway_core INTERFACE cxx_std_20)

add_library(hy_gateway ${HUAYAN_LIB_TYPE}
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
