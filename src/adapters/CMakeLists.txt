add_library(hy_adapters ${HUAYAN_LIB_TYPE}
    mock-sparkplug/HyMockSparkplugAdapter.cpp
)

target_include_directories(hy_adapters PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(hy_adapters PUBLIC hy_messaging)

target_compile_features(hy_adapters PUBLIC cxx_std_20)

# ── MQTT Adapter（Issue #1187 / #1188）──────────────────────────
#
# 依赖方向：paho.mqtt.c -> hy_adapters -> hy_messaging -> Runtime Qt 投影 -> QML。
#
# paho.mqtt.c 与 rapidjson 一律 PRIVATE 链接/包含：协议头文件不向上游传播，
# Runtime Qt 层因此无法（也不得）看到任何 MQTT 客户端类型。
#
# Issue #1188：HyPahoMqttAdapter 使用 MQTTAsync_* API，必须链接 **异步**
# Paho 客户端（paho-mqtt3a / paho-mqtt3a-static），不得链接同步 paho-mqtt3c。
if(HUAYAN_BUILD_MQTT)
    include("${CMAKE_SOURCE_DIR}/cmake/Dependencies.cmake")
    huayan_resolve_paho_mqtt_async(HUAYAN_PAHO_ASYNC_TARGET)

    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include")
        message(FATAL_ERROR
            "MQTT Adapter 需要 rapidjson 子模块: "
            "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include 不存在。"
            "请执行 git submodule update --init --recursive")
    endif()

    target_sources(hy_adapters PRIVATE
        mqtt/HyMqttPayloadCodec.cpp
        mqtt/HyPahoMqttAdapter.cpp
    )

    target_include_directories(hy_adapters PRIVATE
        "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c/src"
        "${CMAKE_SOURCE_DIR}/dependence/rapidjson/include"
    )

    target_link_libraries(hy_adapters PRIVATE ${HUAYAN_PAHO_ASYNC_TARGET})

    # ── 机械检查 1：解析出的 target 必须是异步客户端 ────────────
    if(NOT HUAYAN_PAHO_ASYNC_TARGET MATCHES "^paho-mqtt3a(-static)?$")
        message(FATAL_ERROR
            "hy_adapters 必须链接异步 Paho 客户端，实际解析到: "
            "${HUAYAN_PAHO_ASYNC_TARGET}。HyPahoMqttAdapter 使用 MQTTAsync_* API。")
    endif()

    # ── 机械检查 2：hy_adapters 链接列表中必须真实出现异步 target ──
    get_target_property(_huayan_adapters_links hy_adapters LINK_LIBRARIES)
    if(NOT "${_huayan_adapters_links}" MATCHES "paho-mqtt3a")
        message(FATAL_ERROR
            "hy_adapters 的 LINK_LIBRARIES 中未出现异步 Paho target: "
            "${_huayan_adapters_links}")
    endif()
    if("${_huayan_adapters_links}" MATCHES "paho-mqtt3c")
        message(FATAL_ERROR
            "hy_adapters 不得链接同步 Paho target paho-mqtt3c: "
            "${_huayan_adapters_links}")
    endif()
    unset(_huayan_adapters_links)

    # ── 机械检查 3：把实际链接的 target 名固化成生成头，供 CTest 断言 ──
    # 该头只含字符串常量，不泄漏任何 paho 类型，可安全 PUBLIC 暴露。
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/mqtt/HyMqttLinkInfo.h.in"
        "${CMAKE_CURRENT_BINARY_DIR}/generated/HyMqttLinkInfo.h"
        @ONLY)
    target_include_directories(hy_adapters PUBLIC "${CMAKE_CURRENT_BINARY_DIR}/generated")

    # 组合根据此判断 MQTT Adapter 是否可用；不改变对外契约。
    target_compile_definitions(hy_adapters PUBLIC HUAYAN_HAS_MQTT_ADAPTER=1)
endif()
