# Huayan V0.4.1.0 — OPC UA Gateway
# Standalone C++20 executable — no Qt dependency.
# paho-mqtt-cpp is configured by parent src/gateways/CMakeLists.txt.

cmake_minimum_required(VERSION 3.22)

# ── open62541 ────────────────────────────────────────────────────
find_package(open62541 QUIET)

if(NOT open62541_FOUND)
    include(FetchContent)
    FetchContent_Declare(open62541
        GIT_REPOSITORY https://github.com/open62541/open62541.git
        GIT_TAG v1.4.7
        GIT_SHALLOW ON
    )
    set(UA_ENABLE_AMALGAMATION OFF CACHE BOOL "" FORCE)
    set(UA_ENABLE_DISCOVERY OFF CACHE BOOL "" FORCE)
    set(UA_ENABLE_DISCOVERY_MULTICAST OFF CACHE BOOL "" FORCE)
    set(UA_ENABLE_ENCRYPTION OFF CACHE BOOL "" FORCE)
    set(UA_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(UA_BUILD_UNIT_TESTS OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(open62541)
endif()

# ── spdlog (structured JSON logging) ──────────────────────────
include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(spdlog)

# ── huayan_opcua_gateway executable ──────────────────────────────
add_executable(huayan_opcua_gateway
    src/opcua_gateway.cpp
)

target_link_libraries(huayan_opcua_gateway PRIVATE
    ${PAHO_CPP_TARGET}
    open62541::open62541
    spdlog::spdlog_header_only
)

target_include_directories(huayan_opcua_gateway PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
    ${open62541_SOURCE_DIR}/plugins/include
)

target_compile_features(huayan_opcua_gateway PRIVATE cxx_std_20)

target_compile_options(huayan_opcua_gateway PRIVATE
    $<$<CXX_COMPILER_ID:GNU>:-Wno-attributes>
    $<$<CXX_COMPILER_ID:Clang>:-Wno-attributes>
)

install(TARGETS huayan_opcua_gateway RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
