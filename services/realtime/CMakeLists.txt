# Huayan Real-time Data Service (V0.4.0.0)
# Standalone C++20 service, no Qt dependency.
# MQTT is resolved through the central Paho helper.

cmake_minimum_required(VERSION 3.22)

set(_HUAYAN_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
if(NOT EXISTS "${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
    message(FATAL_ERROR "Huayan dependency entry not found: ${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
endif()
include("${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
huayan_resolve_paho_mqtt(PAHO_CPP_TARGET)

include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(spdlog)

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

install(TARGETS huayan_realtime_service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
