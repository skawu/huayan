# Huayan Gateway Layer
#
# Standard C++ gateway framework. No Qt dependency.
# External protocol dependencies must pass license review before being added.

add_library(hy_gateway_core INTERFACE)

target_include_directories(hy_gateway_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_gateway_core INTERFACE hy_application hy_protocols)
target_compile_features(hy_gateway_core INTERFACE cxx_std_20)

add_library(hy_gateway ${HUAYAN_LIB_TYPE}
    core/hy_gateway_registry.cpp
    core/hy_gateway_runtime.cpp
    bus/hy_gateway_bus_bridge.cpp
    adapters/mqtt/hy_mqtt_adapter.cpp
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

# ── 协议网关子目录接入（#2718 / TD-14 WBS-02）─────────────────────────────
# 事实：TD-02 目标清单把 `huayan_modbus_gateway` / `huayan_opcua_gateway` 登记为
# EXISTING_KEEP(PRODUCT)，但父级此前从未 add_subdirectory(modbus|opcua)，
# 这两个"已声明"的目标在主构建中因此**不可达**（孤儿目标）。
# 这里按审批选项接入：选项默认 OFF ⇒ 默认/离线构建不产生协议可执行文件；
# 打开任一协议选项时必须同时打开 MQTT（两个网关都经 MQTT 总线对外发布），
# 否则 fail-closed，而不是静默链接一个不存在的 paho 目标。
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/PahoMqtt.cmake)

if(HUAYAN_BUILD_MODBUS OR HUAYAN_BUILD_OPCUA)
    if(NOT HUAYAN_BUILD_MQTT)
        message(FATAL_ERROR
            "HUAYAN_BUILD_MODBUS/HUAYAN_BUILD_OPCUA=ON 需要 HUAYAN_BUILD_MQTT=ON："
            "协议网关通过 MQTT 总线对外发布（paho async 目标由集中解析器提供）。")
    endif()
    huayan_resolve_paho_mqtt(HUAYAN_GATEWAY_PAHO_TARGET)
endif()

if(HUAYAN_BUILD_MODBUS)
    add_subdirectory(modbus)
endif()

if(HUAYAN_BUILD_OPCUA)
    add_subdirectory(opcua)
endif()
