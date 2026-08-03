include_guard(GLOBAL)

# huayan_resolve_paho_mqtt(<out-target>)
# 返回 **同步** Paho MQTT C 客户端 target（MQTTClient_* API）。
# 仅供使用同步 API 的消费者（例如 services/hy-service-adapter-mqtt）调用。
function(huayan_resolve_paho_mqtt out_target)
    if(TARGET paho-mqtt3c-static)
        set(${out_target} paho-mqtt3c-static PARENT_SCOPE)
    elseif(TARGET paho-mqtt3c)
        set(${out_target} paho-mqtt3c PARENT_SCOPE)
    else()
        message(FATAL_ERROR
            "未找到同步 Paho MQTT C target（paho-mqtt3c / paho-mqtt3c-static）。"
            "请确认 dependence/paho.mqtt.c 子模块已初始化且 PAHO_BUILD_SHARED/"
            "PAHO_BUILD_STATIC 至少启用其一。")
    endif()
endfunction()

# huayan_resolve_paho_mqtt_async(<out-target>)
# 返回 **异步** Paho MQTT C 客户端 target（MQTTAsync_* API）。
#
# Issue #1188：src/adapters 的 HyPahoMqttAdapter 使用 MQTTAsync_* API，
# 必须链接异步库；链接同步的 paho-mqtt3c 会在链接期产生未定义符号，
# 或在部分平台上因偶然导出而得到错误的运行期行为。
# 静态优先与同步版保持一致（静态构建时 shared target 不存在）。
function(huayan_resolve_paho_mqtt_async out_target)
    if(TARGET paho-mqtt3a-static)
        set(${out_target} paho-mqtt3a-static PARENT_SCOPE)
    elseif(TARGET paho-mqtt3a)
        set(${out_target} paho-mqtt3a PARENT_SCOPE)
    else()
        message(FATAL_ERROR
            "未找到异步 Paho MQTT C target（paho-mqtt3a / paho-mqtt3a-static）。"
            "HyPahoMqttAdapter 使用 MQTTAsync_* API，必须链接异步客户端。"
            "请确认 dependence/paho.mqtt.c 子模块已初始化。")
    endif()
endfunction()

# paho.mqtt.c 第三方 MQTT 客户端协议库（bundled submodule）。
# 集中管理其 CMake 选项，避免散落在各业务服务里用 CACHE FORCE 写死，
# 导致后续新服务重复引入时发生选项冲突。
#
# 选项采用"可覆盖默认值"：任意上层 CMakeLists 或命令行 -D PAHO_xxx=...
# 均可在本模块 include 之前覆盖。
#
# 全局守卫：paho.mqtt.c 一旦被 add_subdirectory 构建，后续任何服务 include 本模块
# 都将直接 return，复用同一个 target，不会重复构建或冲突。

if(TARGET paho-mqtt3c-static OR TARGET paho-mqtt3c)
    return()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c/CMakeLists.txt")
    message(FATAL_ERROR
        "paho.mqtt.c submodule is not initialized at "
        "${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c. "
        "Run: git submodule update --init --recursive")
endif()

if(NOT DEFINED PAHO_BUILD_SHARED)
    set(PAHO_BUILD_SHARED ON CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_STATIC)
    set(PAHO_BUILD_STATIC OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_WITH_SSL)
    set(PAHO_WITH_SSL OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_ENABLE_TESTING)
    set(PAHO_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_ENABLE_CPACK)
    set(PAHO_ENABLE_CPACK OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_SAMPLES)
    set(PAHO_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED PAHO_BUILD_DOCUMENTATION)
    set(PAHO_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(${CMAKE_SOURCE_DIR}/dependence/paho.mqtt.c
                 ${CMAKE_BINARY_DIR}/_deps/paho-mqtt-c)
