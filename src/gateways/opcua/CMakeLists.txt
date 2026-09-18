# Huayan V0.4.1.0 — OPC UA Gateway
# Standalone C++20 executable — no Qt dependency.
# paho-mqtt-cpp is configured by parent src/gateways/CMakeLists.txt.

cmake_minimum_required(VERSION 3.22)

# ── open62541：走仓库集中解析模块（#2718 scope 3/5）─────────────────
# 旧实现自行 `FetchContent(GIT_REPOSITORY https://github.com/open62541/open62541.git)`
# 联网获取，违反离线/仓库受控依赖策略。改为既有集中模块：它消费 vendored
# dependence/open62541 子模块、集中管理 UA_* 选项并带全局守卫（不重复构建/不冲突）。
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Open62541.cmake)

# ── paho MQTT：显式 fail-closed（#2718）───────────────────────────────
# 与 Modbus 网关同理：源码使用 paho.mqtt.cpp 头，而仓库仅 vendored paho.mqtt.c；
# 旧实现链接未定义的 `${PAHO_CPP_TARGET}`（静默空链接）。这里显式检查并 fail-closed。
find_path(HUAYAN_PAHO_CPP_INCLUDE_DIR mqtt/async_client.h)
if(NOT HUAYAN_PAHO_CPP_INCLUDE_DIR)
    message(FATAL_ERROR
        "huayan_opcua_gateway 的源码需要 paho.mqtt.cpp 头（<mqtt/async_client.h>），"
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
        "huayan_opcua_gateway 需要 paho.mqtt.cpp 目标（paho-mqttpp3[-static]），"
        "当前配置未提供；不得静默链接空目标。")
endif()

# ── spdlog (structured JSON logging) ──────────────────────────
# 统一走集中解析器：默认消费 dependence/spdlog 子模块（锁文件 v1.17.0），
# 不再无条件联网 FetchContent。
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Spdlog.cmake)
huayan_resolve_spdlog()

# ── huayan_opcua_gateway executable ──────────────────────────────
add_executable(huayan_opcua_gateway
    src/opcua_gateway.cpp
)

target_link_libraries(huayan_opcua_gateway PRIVATE
    ${HUAYAN_GATEWAY_PAHO_TARGET}
    ${HUAYAN_PAHO_CPP_LINK}
    open62541::open62541
    spdlog::spdlog_header_only
)

target_include_directories(huayan_opcua_gateway PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
    ${CMAKE_SOURCE_DIR}/dependence/open62541/plugins/include
)

target_compile_features(huayan_opcua_gateway PRIVATE cxx_std_20)

target_compile_options(huayan_opcua_gateway PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wno-attributes>
    $<$<CXX_COMPILER_ID:Clang>:-Wno-attributes>
)

install(TARGETS huayan_opcua_gateway RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
