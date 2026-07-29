# Huayan dependency option baseline.
#
# This file is intentionally compatibility-first.  It defines central cache
# variables for dependency discovery but does not change existing business
# CMakeLists behavior by itself.

if(DEFINED ENV{HUAYAN_LOCAL_DEPS_ROOT} AND NOT HUAYAN_LOCAL_DEPS_ROOT)
    set(HUAYAN_LOCAL_DEPS_ROOT "$ENV{HUAYAN_LOCAL_DEPS_ROOT}" CACHE PATH "Root directory for pre-downloaded Huayan dependencies")
else()
    set(HUAYAN_LOCAL_DEPS_ROOT "" CACHE PATH "Root directory for pre-downloaded Huayan dependencies")
endif()

option(HUAYAN_ALLOW_FETCHCONTENT "Allow FetchContent fallback for optional third-party dependencies" OFF)
option(HUAYAN_USE_BUNDLED_PAHO "Use bundled/offline Paho MQTT archives" OFF)

set(HUAYAN_PAHO_C_ARCHIVE "" CACHE FILEPATH "Offline archive path for paho-mqtt-c")
set(HUAYAN_PAHO_CPP_ARCHIVE "" CACHE FILEPATH "Offline archive path for paho-mqtt-cpp")
set(HUAYAN_LIBPQ_ROOT "" CACHE PATH "PostgreSQL libpq installation root")
set(HUAYAN_SPDLOG_GIT_TAG "v1.15.0" CACHE STRING "spdlog tag used by compatibility fallback")
