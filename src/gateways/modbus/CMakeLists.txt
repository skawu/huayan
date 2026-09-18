# Huayan V0.4.1.0 — Modbus TCP Gateway
# Standalone C++20 executable — no Qt dependency.
# paho-mqtt-cpp is configured by parent src/gateways/CMakeLists.txt.

cmake_minimum_required(VERSION 3.22)

# ── libmodbus：唯一依赖所有者是根构建（#2718 scope 3/5）──────────────
# 根 CMakeLists 在 HUAYAN_BUILD_MODBUS=ON 时已按**仓库受控路径**提供 `libmodbus`
# 目标（system 导入目标，或 dependence/libmodbus 的 bundled 构建），见
# cmake/dependencies/LibModbus.cmake。
# 旧实现自行 `FetchContent(GIT_REPOSITORY https://github.com/stephane/libmodbus.git)`
# 联网获取，违反离线/仓库受控依赖策略且与既有 vendored libmodbus 重复 ⇒ 已移除。
# 本文件只消费既有目标，不再拥有依赖获取逻辑（不引入第二依赖解析器）。
if(NOT TARGET libmodbus)
    message(FATAL_ERROR
        "huayan_modbus_gateway 需要根构建提供的 libmodbus 目标；"
        "请以 HUAYAN_BUILD_MODBUS=ON 配置（离线路径：dependence/libmodbus 或显式系统库）。")
endif()

# ── paho MQTT：显式 fail-closed（#2718）───────────────────────────────
# 本网关源码使用 paho.mqtt.cpp 头（`#include <mqtt/async_client.h>`），而仓库仅
# vendored dependence/paho.mqtt.c（C API）；#1187 亦已冻结 MQTT 会话边界为
# C async API。旧实现链接 `${PAHO_CPP_TARGET}`——该变量在仓库内**没有任何定义处**，
# 等于静默链接空目标。这里改为显式检查并 fail-closed，把缺口暴露在配置期。
find_path(HUAYAN_PAHO_CPP_INCLUDE_DIR mqtt/async_client.h)
if(NOT HUAYAN_PAHO_CPP_INCLUDE_DIR)
    message(FATAL_ERROR
        "huayan_modbus_gateway 的源码需要 paho.mqtt.cpp 头（<mqtt/async_client.h>），"
        "但仓库仅 vendored dependence/paho.mqtt.c，且 #1187 冻结 MQTT 会话边界为 C async API。"
        "启用本目标前必须先裁决：vendored paho.mqtt.cpp，或把网关移植到 C async 边界"
        "（属协议语义变更，不在本任务范围内）。")
endif()
if(TARGET paho-mqttpp3-static)
    set(HUAYAN_PAHO_CPP_LINK paho-mqttpp3-static)
elseif(TARGET paho-mqttpp3)
    set(HUAYAN_PAHO_CPP_LINK paho-mqttpp3)
else()
    message(FATAL_ERROR
        "huayan_modbus_gateway 需要 paho.mqtt.cpp 目标（paho-mqttpp3[-static]），"
        "当前配置未提供；不得静默链接空目标。")
endif()

# ── spdlog (structured JSON logging) ──────────────────────────
# 统一走集中解析器：默认消费 dependence/spdlog 子模块（锁文件 v1.17.0），
# 不再无条件联网 FetchContent。
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Spdlog.cmake)
huayan_resolve_spdlog()

# ── huayan_modbus_gateway executable ─────────────────────────────
add_executable(huayan_modbus_gateway
    src/modbus_gateway.cpp
)

target_link_libraries(huayan_modbus_gateway PRIVATE
    ${HUAYAN_GATEWAY_PAHO_TARGET}
    ${HUAYAN_PAHO_CPP_LINK}
    libmodbus
    spdlog::spdlog_header_only
)

target_include_directories(huayan_modbus_gateway PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
)

target_compile_features(huayan_modbus_gateway PRIVATE cxx_std_20)

install(TARGETS huayan_modbus_gateway RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

