# Huayan V0.4.1.0 — Modbus TCP Gateway
# Standalone C++20 executable — no Qt dependency.
# paho-mqtt-cpp is configured by parent src/gateways/CMakeLists.txt.

cmake_minimum_required(VERSION 3.22)

# ── libmodbus (v3.1.10, autotools → CMake wrapper) ──────────────
find_package(libmodbus QUIET)

if(NOT libmodbus_FOUND)
    include(FetchContent)
    FetchContent_Declare(libmodbus
        GIT_REPOSITORY https://github.com/stephane/libmodbus.git
        GIT_TAG v3.1.10
        GIT_SHALLOW ON
    )
    FetchContent_GetProperties(libmodbus)
    if(NOT libmodbus_POPULATED)
        FetchContent_Populate(libmodbus)
    endif()

    set(libmodbus_src_dir ${libmodbus_SOURCE_DIR}/src)

    # Generate config.h — Linux-specific, mirrors autotools configure.ac.
    configure_file(${CMAKE_CURRENT_SOURCE_DIR}/cmake/config.h.in
                   ${CMAKE_CURRENT_BINARY_DIR}/config.h @ONLY)

    # Generate modbus-version.h from the .h.in template.
    set(LIBMODBUS_VERSION_MAJOR 3)
    set(LIBMODBUS_VERSION_MINOR 1)
    set(LIBMODBUS_VERSION_MICRO 10)
    set(LIBMODBUS_VERSION 3.1.10)
    configure_file(${libmodbus_src_dir}/modbus-version.h.in
                   ${CMAKE_CURRENT_BINARY_DIR}/modbus-version.h @ONLY)

    add_library(modbus ${HUAYAN_LIB_TYPE}
        ${libmodbus_src_dir}/modbus.c
        ${libmodbus_src_dir}/modbus-data.c
        ${libmodbus_src_dir}/modbus-rtu.c
        ${libmodbus_src_dir}/modbus-tcp.c
    )

    target_include_directories(modbus PUBLIC
        ${libmodbus_src_dir}
        ${CMAKE_CURRENT_BINARY_DIR}   # for generated config.h + modbus-version.h
    )

    target_compile_definitions(modbus PRIVATE
        _DEFAULT_SOURCE
        _POSIX_C_SOURCE=200809L
    )

    if(WIN32)
        target_link_libraries(modbus PRIVATE ws2_32)
    endif()
endif()

# ── spdlog (structured JSON logging) ──────────────────────────
include(FetchContent)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.0
)
FetchContent_MakeAvailable(spdlog)

# ── huayan_modbus_gateway executable ─────────────────────────────
add_executable(huayan_modbus_gateway
    src/modbus_gateway.cpp
)

target_link_libraries(huayan_modbus_gateway PRIVATE
    ${PAHO_CPP_TARGET}
    modbus
    spdlog::spdlog_header_only
)

target_include_directories(huayan_modbus_gateway PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/gateways/mqtt-bus
)

target_compile_features(huayan_modbus_gateway PRIVATE cxx_std_20)

install(TARGETS huayan_modbus_gateway RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
