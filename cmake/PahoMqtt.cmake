# Paho MQTT dependency helper.
#
# Compatibility note:
# This helper is a phase-1 central entry.  Existing runtime/services/gateways
# CMakeLists may continue to use their local logic until follow-up PRs migrate
# them one by one.

include_guard(GLOBAL)

function(huayan_resolve_paho_mqtt out_target)
    if(TARGET PahoMqttCpp::paho-mqttpp3)
        set(${out_target} PahoMqttCpp::paho-mqttpp3 PARENT_SCOPE)
        return()
    endif()

    if(TARGET paho-mqttpp3-static)
        set(${out_target} paho-mqttpp3-static PARENT_SCOPE)
        return()
    endif()

    find_package(PahoMqttCpp QUIET)
    find_package(PahoMqttC QUIET)

    if(PahoMqttCpp_FOUND AND PahoMqttC_FOUND)
        set(${out_target} PahoMqttCpp::paho-mqttpp3 PARENT_SCOPE)
        return()
    endif()

    if(NOT HUAYAN_USE_BUNDLED_PAHO)
        message(FATAL_ERROR "Paho MQTT was not found. Install Paho MQTT packages or set HUAYAN_USE_BUNDLED_PAHO=ON with HUAYAN_PAHO_C_ARCHIVE and HUAYAN_PAHO_CPP_ARCHIVE.")
    endif()

    if(NOT HUAYAN_PAHO_C_ARCHIVE OR NOT HUAYAN_PAHO_CPP_ARCHIVE)
        message(FATAL_ERROR "HUAYAN_USE_BUNDLED_PAHO=ON requires HUAYAN_PAHO_C_ARCHIVE and HUAYAN_PAHO_CPP_ARCHIVE.")
    endif()

    if(NOT EXISTS "${HUAYAN_PAHO_C_ARCHIVE}")
        message(FATAL_ERROR "HUAYAN_PAHO_C_ARCHIVE does not exist: ${HUAYAN_PAHO_C_ARCHIVE}")
    endif()

    if(NOT EXISTS "${HUAYAN_PAHO_CPP_ARCHIVE}")
        message(FATAL_ERROR "HUAYAN_PAHO_CPP_ARCHIVE does not exist: ${HUAYAN_PAHO_CPP_ARCHIVE}")
    endif()

    include(FetchContent)

    FetchContent_Declare(paho-mqtt-c URL file://${HUAYAN_PAHO_C_ARCHIVE})
    FetchContent_GetProperties(paho-mqtt-c)
    if(NOT paho-mqtt-c_POPULATED)
        FetchContent_Populate(paho-mqtt-c)
    endif()

    FetchContent_Declare(paho-mqtt-cpp URL file://${HUAYAN_PAHO_CPP_ARCHIVE})
    FetchContent_GetProperties(paho-mqtt-cpp)
    if(NOT paho-mqtt-cpp_POPULATED)
        FetchContent_Populate(paho-mqtt-cpp)
    endif()

    execute_process(
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            ${paho-mqtt-c_SOURCE_DIR}
            ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
        RESULT_VARIABLE huayan_paho_symlink_result
    )
    if(NOT huayan_paho_symlink_result EQUAL 0)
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

    set(huayan_paho_binary_dir ${CMAKE_BINARY_DIR}/_deps/paho-mqtt-cpp-build)
    add_subdirectory(${paho-mqtt-cpp_SOURCE_DIR} ${huayan_paho_binary_dir})

    set(${out_target} paho-mqttpp3-static PARENT_SCOPE)
endfunction()
