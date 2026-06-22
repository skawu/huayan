# Huayan messaging library: embedded bus, MQTT client, Sparkplug B topic and optional codec.

# ── Resolve dependencies ───────────────────────────
set(_HUAYAN_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
include("${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")

add_library(hy_messaging STATIC
    bus/HyEmbeddedBus.cpp
    sparkplug/topic/SparkplugTopic.cpp
)

huayan_resolve_protobuf(HUAYAN_PROTOBUF_AVAILABLE)
if(HUAYAN_PROTOBUF_AVAILABLE)
    target_sources(hy_messaging PRIVATE
        sparkplug/codec/SparkplugCodec.cpp
    )

    target_link_libraries(hy_messaging PUBLIC protobuf::libprotobuf)

    protobuf_generate(
        LANGUAGE cpp
        PROTOS sparkplug/proto/sparkplug_b.proto
        OUT_VAR PROTO_SRCS
    )
    target_sources(hy_messaging PRIVATE ${PROTO_SRCS})
    target_compile_definitions(hy_messaging PUBLIC HUAYAN_BUILD_SPARKPLUG_PROTOBUF=1)
else()
    message(STATUS "Skipping Sparkplug protobuf codec because Protobuf is not available")
endif()

if(HUAYAN_BUILD_MQTT)
    target_sources(hy_messaging PRIVATE
        mqtt/client/HyMqttPahoClient.cpp
    )
endif()

target_include_directories(hy_messaging
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
)

# ── Platform core dependency ───────────────────────
target_link_libraries(hy_messaging PUBLIC hy_common)

# ── Paho MQTT (optional, gated by HUAYAN_BUILD_MQTT) ─
if(HUAYAN_BUILD_MQTT)
    huayan_resolve_paho_mqtt(HY_PAHO_TARGET)
    target_link_libraries(hy_messaging PUBLIC ${HY_PAHO_TARGET})
    target_compile_definitions(hy_messaging PUBLIC HUAYAN_BUILD_MQTT=1)
endif()

target_compile_features(hy_messaging PUBLIC cxx_std_20)
