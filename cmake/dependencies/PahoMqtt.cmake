include_guard(GLOBAL)

# huayan_resolve_paho_mqtt(<out-target>)
# Returns the name of the built Paho MQTT C target so callers (e.g.
# apps/runtime) can link it without hard-coding the static/shared variant.
function(huayan_resolve_paho_mqtt out_target)
    if(TARGET paho-mqtt3c-static)
        set(${out_target} paho-mqtt3c-static PARENT_SCOPE)
    else()
        set(${out_target} paho-mqtt3c PARENT_SCOPE)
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
