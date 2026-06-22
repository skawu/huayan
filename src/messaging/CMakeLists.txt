# Huayan messaging library: embedded bus, MQTT client, Sparkplug B codec.

# ── Resolve dependencies ───────────────────────────
set(_HUAYAN_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
include("${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")

add_library(hy_messaging STATIC
    bus/HyEmbeddedBus.cpp
    sparkplug/codec/SparkplugCodec.cpp
)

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

# ── Protobuf for Sparkplug B ───────────────────────
find_package(Protobuf REQUIRED)
target_link_libraries(hy_messaging PUBLIC protobuf::libprotobuf)

# Generate C++ sources from sparkplug_b.proto
protobuf_generate(
    LANGUAGE cpp
    PROTOS sparkplug/proto/sparkplug_b.proto
    OUT_VAR PROTO_SRCS
)
target_sources(hy_messaging PRIVATE ${PROTO_SRCS})

# ── Paho MQTT (optional, gated by HUAYAN_BUILD_MQTT) ─
if(HUAYAN_BUILD_MQTT)
    huayan_resolve_paho_mqtt(HY_PAHO_TARGET)
    target_link_libraries(hy_messaging PUBLIC ${HY_PAHO_TARGET})
    target_compile_definitions(hy_messaging PUBLIC HUAYAN_BUILD_MQTT=1)
endif()

target_compile_features(hy_messaging PUBLIC cxx_std_20)
