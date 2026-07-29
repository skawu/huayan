cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 1.0.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 源码包含中文，强制 UTF-8 编译避免 "字符串字面量中的换行符" 错误
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(GNUInstallDirs)

# Threads is linked by several standard C++ service targets (services/*).
# Make the imported Threads::Threads target available globally.
find_package(Threads)

if(DEFINED ENV{QTDIR})
    list(PREPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}")
elseif(WIN32 AND EXISTS "C:/Qt/6.8.3/mingw_64")
    list(PREPEND CMAKE_PREFIX_PATH "C:/Qt/6.8.3/mingw_64")
endif()

# Keep the default install prefix inside the build directory.
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/install" CACHE PATH "Huayan 默认安装目录" FORCE)
endif()

# 确保使用绝对路径
get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE CACHE)

# ── 构建目标选项 ──────────────────────────────────────────
option(HUAYAN_BUILD_PLATFORM_CORE "Build standard C++ platform core targets" ON)
option(HUAYAN_BUILD_CORE "Build Qt-based UI targets (runtime, designer, etc.)" ON)
option(HUAYAN_BUILD_REALTIME "Build real-time data service (standalone C++20)" ON)
option(HUAYAN_BUILD_PROJECT_MGMT "Build project management service (standalone C++20)" OFF)
option(HUAYAN_BUILD_GATEWAYS "Build protocol gateways (standard C++20)" ON)
option(HUAYAN_BUILD_SERVICE_SKELETONS "Build standard hy-* service entrypoints" ON)
option(HUAYAN_BUILD_TESTS "Build Huayan unit tests" ON)
option(HUAYAN_BUILD_MODBUS "Build libmodbus-backed Modbus components" OFF)
option(HUAYAN_BUILD_MQTT "Build Paho MQTT-backed components" OFF)
option(HUAYAN_BUILD_OPCUA "Build open62541-backed OPC UA components" OFF)
option(HUAYAN_USE_BUNDLED_LIBMODBUS "Build libmodbus from dependence/libmodbus" ON)
option(HUAYAN_USE_SYSTEM_LIBMODBUS "Use a system libmodbus instead of the bundled submodule" OFF)
option(HUAYAN_USE_BUNDLED_PAHO "Use bundled/offline Paho MQTT archives" OFF)
option(HUAYAN_ALLOW_FETCHCONTENT "Allow dependency FetchContent fallbacks" OFF)

# ── Scope resolution (unified build system) ─────────────────
# Translate the orchestrator-selected HUAYAN_SCOPE into the existing
# HUAYAN_BUILD_* options. No new boolean switches are introduced here.
include(cmake/HuayanOptions.cmake)
huayan_apply_scope()

if(HUAYAN_BUILD_GATEWAYS AND NOT HUAYAN_BUILD_PLATFORM_CORE)
    message(FATAL_ERROR "HUAYAN_BUILD_GATEWAYS requires HUAYAN_BUILD_PLATFORM_CORE")
endif()

if(HUAYAN_BUILD_SERVICE_SKELETONS AND NOT HUAYAN_BUILD_PLATFORM_CORE)
    message(FATAL_ERROR "HUAYAN_BUILD_SERVICE_SKELETONS requires HUAYAN_BUILD_PLATFORM_CORE")
endif()

# enable_testing() 必须先于所有 add_subdirectory 调用，
# 否则先加入的子目录（如 services/）中的 add_test 不会注册进 ctest。
if(HUAYAN_BUILD_TESTS)
    enable_testing()
endif()

# ── Qt6（仅 Designer / Runtime 等界面目标需要）────────────
set(HUAYAN_HAS_QT OFF)
if(HUAYAN_BUILD_CORE)
    find_package(Qt6 6.8 REQUIRED COMPONENTS
        Core Quick
        QuickControls2
        QuickTemplates2
        QuickLayouts
        QuickDialogs2
        Network Sql
    )
    set(HUAYAN_HAS_QT ON)

    set(HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES "")
    if(WIN32)
        find_package(Qt6 6.8 REQUIRED COMPONENTS
            QuickDialogs2QuickImpl
            QuickDialogs2Utils
            QuickControls2Basic
            QuickControls2BasicStyleImpl
            QuickControls2FluentWinUI3StyleImpl
            QuickControls2Fusion
            QuickControls2FusionStyleImpl
            QuickControls2Imagine
            QuickControls2ImagineStyleImpl
            QuickControls2Impl
            QuickControls2Material
            QuickControls2MaterialStyleImpl
            QuickControls2Universal
            QuickControls2UniversalStyleImpl
            QuickControls2WindowsStyleImpl
        )

        list(APPEND HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES
            $<TARGET_FILE:Qt6::QuickDialogs2QuickImpl>
            $<TARGET_FILE:Qt6::QuickDialogs2Utils>
            $<TARGET_FILE:Qt6::QuickControls2>
            $<TARGET_FILE:Qt6::QuickControls2Basic>
            $<TARGET_FILE:Qt6::QuickControls2BasicStyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2FluentWinUI3StyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2Fusion>
            $<TARGET_FILE:Qt6::QuickControls2FusionStyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2Imagine>
            $<TARGET_FILE:Qt6::QuickControls2ImagineStyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2Impl>
            $<TARGET_FILE:Qt6::QuickControls2Material>
            $<TARGET_FILE:Qt6::QuickControls2MaterialStyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2Universal>
            $<TARGET_FILE:Qt6::QuickControls2UniversalStyleImpl>
            $<TARGET_FILE:Qt6::QuickControls2WindowsStyleImpl>
            $<TARGET_FILE:Qt6::QuickTemplates2>
            $<TARGET_FILE:Qt6::QuickLayouts>
            $<TARGET_FILE:Qt6::QuickDialogs2>
        )
    endif()

    set(CMAKE_AUTOMOC ON)
    set(CMAKE_AUTORCC ON)
    set(CMAKE_AUTOUIC ON)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# Platform core targets: standard C++, no Qt dependency.
if(HUAYAN_BUILD_PLATFORM_CORE)
    add_subdirectory(src/foundation)
    add_subdirectory(src/domain)
    add_subdirectory(src/application)
    add_subdirectory(src/infrastructure)
    add_subdirectory(src/protocols)
    add_subdirectory(src/runtime)
    add_subdirectory(src/storage)
    add_subdirectory(src/platform/common)
    add_subdirectory(src/model/project-model)
    add_subdirectory(src/messaging)
    add_subdirectory(src/adapters)
    add_subdirectory(src/tags)
    add_subdirectory(src/binding)
endif()

# ── Qt 界面目标（Designer / Runtime）──────────────────────
if(HUAYAN_BUILD_CORE)
    if(HUAYAN_BUILD_MODBUS)
        if(HUAYAN_USE_SYSTEM_LIBMODBUS)
            find_path(HUAYAN_LIBMODBUS_INCLUDE_DIR modbus.h
                PATH_SUFFIXES modbus
            )
            find_library(HUAYAN_LIBMODBUS_LIBRARY NAMES modbus libmodbus)
            if(NOT HUAYAN_LIBMODBUS_INCLUDE_DIR OR NOT HUAYAN_LIBMODBUS_LIBRARY)
                message(FATAL_ERROR
                    "HUAYAN_USE_SYSTEM_LIBMODBUS=ON requires an installed libmodbus "
                    "library and headers"
                )
            endif()

            add_library(libmodbus UNKNOWN IMPORTED)
            set_target_properties(libmodbus PROPERTIES
                IMPORTED_LOCATION "${HUAYAN_LIBMODBUS_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${HUAYAN_LIBMODBUS_INCLUDE_DIR}"
            )
        elseif(HUAYAN_USE_BUNDLED_LIBMODBUS)
            include(cmake/dependencies/LibModbus.cmake)
            huayan_add_bundled_libmodbus(
                "${CMAKE_CURRENT_SOURCE_DIR}/dependence/libmodbus"
            )
        else()
            message(FATAL_ERROR
                "HUAYAN_BUILD_MODBUS=ON requires the bundled libmodbus submodule by default. "
                "Enable HUAYAN_USE_SYSTEM_LIBMODBUS=ON for the explicit system fallback."
            )
        endif()
    endif()

    add_subdirectory(src/common)
    add_subdirectory(apps/common/i18n)
    add_subdirectory(apps/designer)
    if(HUAYAN_BUILD_MQTT)
        add_subdirectory(apps/runtime)
    else()
        message(STATUS "Skipping HuayanRuntime because HUAYAN_BUILD_MQTT=OFF and the target currently requires Paho MQTT")
    endif()
    add_subdirectory(src/iec61499)
    add_subdirectory(src/storage/rustfs)
endif()

# Microservices: standalone C++20, no Qt dependency.
if(HUAYAN_BUILD_REALTIME)
    if(HUAYAN_BUILD_MQTT)
        add_subdirectory(services/realtime)
    else()
        message(STATUS "Skipping realtime service because HUAYAN_BUILD_MQTT=OFF and the target requires Paho MQTT")
    endif()
endif()

# Project management service: standalone C++20, no Qt dependency.
if(HUAYAN_BUILD_PROJECT_MGMT)
    add_subdirectory(services/project-mgmt)
endif()

# Protocol gateways: standard C++20, no Qt dependency.
if(HUAYAN_BUILD_GATEWAYS)
    add_subdirectory(src/gateways)
endif()

if(HUAYAN_BUILD_SERVICE_SKELETONS)
    add_subdirectory(services)
endif()

# ── 单元测试 ───────────────────────────────────────────────
# 注：enable_testing() 已在文件前部（add_subdirectory 之前）调用。
if(HUAYAN_BUILD_TESTS)
    if(HUAYAN_BUILD_PLATFORM_CORE)
        add_subdirectory(tests/v0_2)
        add_subdirectory(tests/assets)
    endif()
    if(HUAYAN_BUILD_GATEWAYS)
        add_subdirectory(tests/gateways)
    endif()
    if(HUAYAN_BUILD_CORE)
        add_subdirectory(tests/unit)
        add_subdirectory(tests/iec61499)
        add_subdirectory(tests/rustfs)
        add_subdirectory(tests/smoke)
        add_subdirectory(tests/runtime_bridge)
        add_subdirectory(tests/runtime_e2e)
        add_subdirectory(tests/benchmark)
    endif()
endif()

if(WIN32 AND HUAYAN_BUILD_CORE)
    install(
        FILES ${HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES}
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# Install V1 examples and user docs into package artifacts.
install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples/projects/v1"
    DESTINATION "examples/projects"
)

# Install user docs when present. These docs are authored/committed separately
# and may be absent in minimal checkouts; never fail the install when missing.
set(_huayan_user_docs "")
foreach(_doc
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/sample-projects-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/first-hour-experience-v1.md")
    if(EXISTS "${_doc}")
        list(APPEND _huayan_user_docs "${_doc}")
    endif()
endforeach()

if(_huayan_user_docs)
    install(FILES ${_huayan_user_docs} DESTINATION "docs/user")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md")
    install(
        FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        DESTINATION "."
        RENAME "README_CN.md"
    )
endif()

set(CPACK_PACKAGE_NAME "Huayan")
set(CPACK_PACKAGE_VENDOR "Huayan")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Huayan")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    set(CPACK_NSIS_DISPLAY_NAME "Huayan")
    set(CPACK_NSIS_PACKAGE_NAME "Huayan")
    set(CPACK_NSIS_CONTACT "Huayan Team")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
elseif(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Huayan Team")
    set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
endif()

# ── Qt / standard C++ boundary gate (unified build system) ──
# Enforce the scope's Qt usage policy and the standard C++ link-closure rule
# after every target is defined. This is the configure-time backstop to the
# static source-tree boundary scan performed by the orchestrator.
include(cmake/HuayanStandardCpp.cmake)
include(cmake/HuayanQtPolicy.cmake)
include(cmake/HuayanTargets.cmake)
huayan_verify_scope_targets()
huayan_enforce_qt_boundary()

include(CPack)
