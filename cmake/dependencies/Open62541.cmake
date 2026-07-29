include_guard(GLOBAL)

# open62541 第三方 OPC UA 协议库（bundled submodule）。
# 集中管理其 CMake 选项，避免散落在各业务服务里用 CACHE FORCE 写死，
# 导致后续新服务重复引入时发生选项冲突。
#
# 选项采用"可覆盖默认值"：任意上层 CMakeLists 或命令行 -D UA_xxx=...
# 均可在本模块 include 之前覆盖，满足不同服务（如需要 server/subscription）的差异化需求。
#
# 全局守卫：open62541 一旦被 add_subdirectory 构建，后续任何服务 include 本模块
# 都将直接 return，复用同一个 target，不会重复构建或冲突。

if(TARGET open62541 OR TARGET open62541::open62541)
    return()
endif()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/dependence/open62541/CMakeLists.txt")
    message(FATAL_ERROR
        "open62541 submodule is not initialized at "
        "${CMAKE_SOURCE_DIR}/dependence/open62541. "
        "Run: git submodule update --init --recursive")
endif()

# 默认仅构建 client、MINIMAL 命名空间。
# 注意：MINIMAL 命名空间下必须关闭 PUBSUB；必须开启 DISCOVERY 才能将 client 源编入静态库。
if(NOT DEFINED UA_BUILD_SERVER)
    set(UA_BUILD_SERVER OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_BUILD_CLIENT)
    set(UA_BUILD_CLIENT ON CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_NAMESPACE_ZERO)
    set(UA_NAMESPACE_ZERO "MINIMAL" CACHE STRING "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_ENCRYPTION)
    set(UA_ENABLE_ENCRYPTION "OFF" CACHE STRING "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_SUBSCRIPTIONS)
    set(UA_ENABLE_SUBSCRIPTIONS OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_METHODCALLS)
    set(UA_ENABLE_METHODCALLS OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_NODEMANAGEMENT)
    set(UA_ENABLE_NODEMANAGEMENT OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_DIAGNOSTICS)
    set(UA_ENABLE_DIAGNOSTICS OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_JSON_ENCODING)
    set(UA_ENABLE_JSON_ENCODING OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_XML_ENCODING)
    set(UA_ENABLE_XML_ENCODING OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_DISCOVERY)
    set(UA_ENABLE_DISCOVERY ON CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_HISTORIZING)
    set(UA_ENABLE_HISTORIZING OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_DA)
    set(UA_ENABLE_DA OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_PUBSUB)
    set(UA_ENABLE_PUBSUB OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_MULTITHREADING)
    set(UA_MULTITHREADING 0 CACHE STRING "" FORCE)
endif()
if(NOT DEFINED UA_LOGLEVEL)
    set(UA_LOGLEVEL 600 CACHE STRING "" FORCE)
endif()
if(NOT DEFINED BUILD_SHARED_LIBS)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
endif()
if(NOT DEFINED UA_ENABLE_AMALGAMATION)
    set(UA_ENABLE_AMALGAMATION OFF CACHE BOOL "" FORCE)
endif()

add_subdirectory(${CMAKE_SOURCE_DIR}/dependence/open62541
                 ${CMAKE_BINARY_DIR}/_deps/open62541)
