# Huayan V0.4.1.0 — Protocol Gateways.
# Modbus TCP + OPC UA bridges to MQTT Sparkplug B.
#
# Each gateway is a standalone C++20 executable with no Qt dependency.
# Shared dependencies (paho-mqtt-cpp) are configured here once.

# ── Shared: paho-mqtt-cpp ────────────────────────────────────────
find_package(PahoMqttCpp QUIET)
find_package(PahoMqttC QUIET)

if(PahoMqttCpp_FOUND AND PahoMqttC_FOUND)
    message(STATUS "Gateways: using system paho-mqtt")
    set(PAHO_CPP_TARGET PahoMqttCpp::paho-mqttpp3)
else()
    message(STATUS "Gateways: using local paho-mqtt from /tmp/paho-build")
    include(FetchContent)

    FetchContent_Declare(paho-mqtt-c
        URL file:///tmp/paho-c.tar.gz
    )
    FetchContent_GetProperties(paho-mqtt-c)
    if(NOT paho-mqtt-c_POPULATED)
        FetchContent_Populate(paho-mqtt-c)
    endif()

    FetchContent_Declare(paho-mqtt-cpp
        URL file:///tmp/paho-cpp.tar.gz
    )
    FetchContent_GetProperties(paho-mqtt-cpp)
    if(NOT paho-mqtt-cpp_POPULATED)
        FetchContent_Populate(paho-mqtt-cpp)
    endif()

    execute_process(
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            ${paho-mqtt-c_SOURCE_DIR}
            ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
        RESULT_VARIABLE symlink_result
    )
    if(NOT symlink_result EQUAL 0)
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${paho-mqtt-c_SOURCE_DIR}
                ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
        )
    endif()

    set(PAHO_WITH_MQTT_C ON CACHE BOOL "" FORCE)
    set(PAHO_WITH_SSL OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(PAHO_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_DEB_PACKAGE OFF CACHE BOOL "" FORCE)

    # Force a unique binary dir per parent invocation.
    set(paho_binary_dir ${CMAKE_BINARY_DIR}/gateways/_deps/paho-mqtt-cpp-build)
    add_subdirectory(${paho-mqtt-cpp_SOURCE_DIR} ${paho_binary_dir})

    set(PAHO_CPP_TARGET paho-mqttpp3-static)
endif()

# ── Gateway subdirectories ───────────────────────────────────────
add_subdirectory(modbus)
add_subdirectory(opcua)
