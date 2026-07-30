include_guard(GLOBAL)

include(CheckFunctionExists)
include(CheckIncludeFile)
include(CheckSymbolExists)

function(huayan_add_bundled_libmodbus source_dir)
    if(TARGET libmodbus)
        return()
    endif()

    if(NOT EXISTS "${source_dir}/src/modbus.c")
        message(FATAL_ERROR
            "Bundled libmodbus is not initialized at ${source_dir}. "
            "Run: git submodule update --init --recursive"
        )
    endif()

    set(libmodbus_source_dir "${source_dir}/src")
    set(libmodbus_binary_dir "${CMAKE_CURRENT_BINARY_DIR}/libmodbus")
    file(MAKE_DIRECTORY "${libmodbus_binary_dir}")

    set(LIBMODBUS_VERSION_MAJOR 3)
    set(LIBMODBUS_VERSION_MINOR 1)
    set(LIBMODBUS_VERSION_MICRO 12)
    set(LIBMODBUS_VERSION
        "${LIBMODBUS_VERSION_MAJOR}.${LIBMODBUS_VERSION_MINOR}.${LIBMODBUS_VERSION_MICRO}"
    )

    if(WIN32)
        set(HAVE_WINSOCK2_H 1)
        set(HAVE_DECL_TIOCSRS485 0)
        set(HAVE_DECL_TIOCM_RTS 0)
    else()
        check_include_file("arpa/inet.h" HAVE_ARPA_INET_H)
        check_include_file("linux/serial.h" HAVE_LINUX_SERIAL_H)
        check_include_file("netdb.h" HAVE_NETDB_H)
        check_include_file("netinet/in.h" HAVE_NETINET_IN_H)
        check_include_file("netinet/ip.h" HAVE_NETINET_IP_H)
        check_include_file("netinet/tcp.h" HAVE_NETINET_TCP_H)
        check_include_file("sys/ioctl.h" HAVE_SYS_IOCTL_H)
        check_include_file("sys/socket.h" HAVE_SYS_SOCKET_H)
        check_include_file("sys/time.h" HAVE_SYS_TIME_H)
        check_include_file("termios.h" HAVE_TERMIOS_H)
        check_include_file("unistd.h" HAVE_UNISTD_H)
        check_function_exists(accept4 HAVE_ACCEPT4)
        check_function_exists(gai_strerror HAVE_GAI_STRERROR)
        check_function_exists(strlcpy HAVE_STRLCPY)
        check_symbol_exists(TIOCSRS485 "sys/ioctl.h" HAVE_DECL_TIOCSRS485)
        check_symbol_exists(TIOCM_RTS "sys/ioctl.h" HAVE_DECL_TIOCM_RTS)

        # libmodbus 3.1.12 uses IPTOS_LOWDELAY in modbus-tcp.c. Probe under
        # the same feature macros used by the actual target and fail during
        # configure instead of deep inside a parallel build.
        set(_huayan_saved_required_definitions "${CMAKE_REQUIRED_DEFINITIONS}")
        list(APPEND CMAKE_REQUIRED_DEFINITIONS
            -D_GNU_SOURCE
            -D_DEFAULT_SOURCE
            -D_POSIX_C_SOURCE=200809L
        )
        check_symbol_exists(IPTOS_LOWDELAY "netinet/ip.h" HAVE_IPTOS_LOWDELAY)
        set(CMAKE_REQUIRED_DEFINITIONS "${_huayan_saved_required_definitions}")
        if(NOT HAVE_IPTOS_LOWDELAY)
            message(FATAL_ERROR
                "Bundled libmodbus requires IPTOS_LOWDELAY from netinet/ip.h "
                "under GNU/default feature macros on this Linux toolchain"
            )
        endif()
    endif()

    configure_file(
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/LibModbusConfig.h.in"
        "${libmodbus_binary_dir}/config.h"
    )
    configure_file(
        "${libmodbus_source_dir}/modbus-version.h.in"
        "${libmodbus_binary_dir}/modbus-version.h"
        @ONLY
    )

    add_library(libmodbus SHARED
        "${libmodbus_source_dir}/modbus.c"
        "${libmodbus_source_dir}/modbus-data.c"
        "${libmodbus_source_dir}/modbus-rtu.c"
        "${libmodbus_source_dir}/modbus-tcp.c"
    )
    add_library(libmodbus::libmodbus ALIAS libmodbus)

    target_include_directories(libmodbus
        PUBLIC
            "${libmodbus_source_dir}"
            "${libmodbus_binary_dir}"
    )

    if(WIN32)
        target_compile_definitions(libmodbus PRIVATE
            DLLBUILD
            _CRT_NONSTDC_NO_DEPRECATE
            _CRT_SECURE_NO_DEPRECATE
        )
        target_link_libraries(libmodbus PRIVATE ws2_32)
    else()
        target_compile_definitions(libmodbus PRIVATE
            _GNU_SOURCE
            _DEFAULT_SOURCE
            _POSIX_C_SOURCE=200809L
        )

        # The upstream C sources consume HAVE_* switches but do not include
        # the generated config header themselves. Force-include Huayan's
        # generated configuration for the bundled C target so the compile
        # unit sees the same capabilities that CMake successfully probed.
        if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(libmodbus PRIVATE
                "-include${libmodbus_binary_dir}/config.h"
            )
        else()
            message(FATAL_ERROR
                "Bundled libmodbus configuration activation is only verified "
                "for GNU-compatible C compilers on non-Windows hosts"
            )
        endif()
    endif()

    set_target_properties(libmodbus PROPERTIES
        AUTOMOC OFF
        AUTORCC OFF
        AUTOUIC OFF
        C_STANDARD 99
        C_STANDARD_REQUIRED ON
        LINKER_LANGUAGE C
        POSITION_INDEPENDENT_CODE ON
    )

    install(TARGETS libmodbus
        RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}"
        LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
        ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    )
endfunction()
