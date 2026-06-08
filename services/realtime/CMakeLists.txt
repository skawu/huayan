# Huayan Real-time Data Service (V0.4.0.0)
# Standalone C++20 service — no Qt dependency.
# MQTT via paho-mqtt-cpp (find_package or FetchContent fallback).

cmake_minimum_required(VERSION 3.22)

# ── Try system-installed paho-mqtt first ────────────────────────
find_package(PahoMqttCpp QUIET)
find_package(PahoMqttC QUIET)

if(PahoMqttCpp_FOUND AND PahoMqttC_FOUND)
    message(STATUS "Realtime: using system paho-mqtt")
    set(PAHO_CPP_TARGET PahoMqttCpp::paho-mqttpp3)
else()
    message(STATUS "Realtime: using local paho-mqtt from /tmp/paho-build")

    # If paho-mqtt-cpp targets already exist from parent build (runtime/Dashboard),
    # skip add_subdirectory to avoid duplicate target errors.
    if(TARGET paho-mqttpp3-static)
        message(STATUS "Realtime: paho-mqtt-cpp already built by parent, reusing targets")
        set(PAHO_CPP_TARGET paho-mqttpp3-static)
    else()
        include(FetchContent)

        # paho-mqtt-c (C library) — only populate, don't build yet.
        # paho-mqtt-cpp will build it via add_subdirectory(externals/paho.mqtt.c).
        FetchContent_Declare(paho-mqtt-c
            URL file:///tmp/paho-c.tar.gz
        )
        FetchContent_GetProperties(paho-mqtt-c)
        if(NOT paho-mqtt-c_POPULATED)
            FetchContent_Populate(paho-mqtt-c)
        endif()

        # paho-mqtt-cpp (C++ wrapper) — use pre-downloaded tarball.
        # It needs paho-mqtt-c sources at externals/paho.mqtt.c (relative to its source dir).
        # We use FetchContent_Populate + symlink + add_subdirectory pattern.
        FetchContent_Declare(paho-mqtt-cpp
            URL file:///tmp/paho-cpp.tar.gz
        )
        FetchContent_GetProperties(paho-mqtt-cpp)
        if(NOT paho-mqtt-cpp_POPULATED)
            FetchContent_Populate(paho-mqtt-cpp)
        endif()

        # Symlink C library into C++ externals — PAHO_WITH_MQTT_C expects this.
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E create_symlink
                ${paho-mqtt-c_SOURCE_DIR}
                ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
            RESULT_VARIABLE symlink_result
        )
        if(NOT symlink_result EQUAL 0)
            # Fallback: copy directory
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
        set(paho_realtime_binary_dir ${CMAKE_BINARY_DIR}/realtime/_deps/paho-mqtt-cpp-build)
        add_subdirectory(${paho-mqtt-cpp_SOURCE_DIR} ${paho_realtime_binary_dir})

        set(PAHO_CPP_TARGET paho-mqttpp3-static)
    endif()
endif()

# ── spdlog (structured JSON logging) ──────────────────────────
include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(spdlog)

# ── huayan_realtime_service executable ──────────────────────────
add_executable(huayan_realtime_service
    src/main.cpp
    src/EventLoop.cpp
    src/TagManager.cpp
    src/DataCache.cpp
    src/Forwarder.cpp
    src/DiscoveryService.cpp
)

target_link_libraries(huayan_realtime_service PRIVATE
    ${PAHO_CPP_TARGET}
    spdlog::spdlog
)

target_include_directories(huayan_realtime_service PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(huayan_realtime_service PRIVATE cxx_std_20)

# Install to standard bin directory
install(TARGETS huayan_realtime_service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
