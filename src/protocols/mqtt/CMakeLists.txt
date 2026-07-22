# MQTT 协议适配器（ADR-006）
#
# PahoMqttAdapter 实现 src/protocols 的 canonical 契约 huayan::protocols::IProtocolAdapter，
# 底层 wrapper over hy_gateway 的 HyMqttAdapter（真实传输）。

add_library(hy_protocols_mqtt STATIC
    PahoMqttAdapter.h
    PahoMqttAdapter.cpp
)

target_include_directories(hy_protocols_mqtt
    PUBLIC
    ${CMAKE_SOURCE_DIR}/src/protocols/include
)

target_link_libraries(hy_protocols_mqtt
    PUBLIC
    hy_protocols
    hy_gateway
    hy_common
)

target_compile_features(hy_protocols_mqtt PUBLIC cxx_std_20)
