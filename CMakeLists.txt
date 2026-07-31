cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 1.0.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 源码包含中文，强制 UTF-8 编译避免 "字符串字面量中的换行符" 错误
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(GNUInstallDirs)

# Standard C++ services use Threads::Threads independently of Qt.
find_package(Threads REQUIRED)

# Qt 前缀解析优先级：调用方显式指定（CMake preset / -DCMAKE_PREFIX_PATH）>
# QTDIR 环境变量 > 本机常见安装位置回退。
# 注意：此前无条件 PREPEND 硬编码的 mingw_64 会覆盖 preset 选定的 msvc2022_64，
# 使 MSVC 去包含 MinGW 的 Qt 头并触发 C1189（缺 /Zc:__cplusplus）。因此仅在
# 调用方完全未指定 CMAKE_PREFIX_PATH 时才应用回退。
if(NOT CMAKE_PREFIX_PATH)
    if(DEFINED ENV{QTDIR})
        list(PREPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}")
    elseif(WIN32 AND EXISTS "C:/Qt/6.8.3/mingw_64")
        list(PREPEND CMAKE_PREFIX_PATH "C:/Qt/6.8.3/mingw_64")
    endif()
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

# Official Qt 6 application deployment helper (windeployqt / macdeployqt).
# Defined unconditionally; a no-op on non-Qt scopes.
include(cmake/package/QtDeploy.cmake)

# ── 链接策略：动态优先（AT1~5，2026-07-29 Owner 裁决）────────
# 自有编译库与第三方库统一优先动态链接；header-only 库不受影响。
# ADR 暂不落盘（文档重构完成前不新增文档），决策以本注释与记忆为准。
# 采用项目既定约定：仅当未显式定义时才 FORCE 默认 ON，尊重 -DBUILD_SHARED_LIBS=OFF。
if(NOT DEFINED BUILD_SHARED_LIBS)
    set(BUILD_SHARED_LIBS ON CACHE BOOL "Build Huayan libraries as shared (dynamic) libraries" FORCE)
endif()
if(BUILD_SHARED_LIBS)
    set(HUAYAN_LIB_TYPE SHARED)
    # MSVC 下自动导出所有符号，避免逐个加 __declspec(dllexport)
    set(CMAKE_WINDOWS_EXPORT_ALL_SYMBOLS ON)
else()
    set(HUAYAN_LIB_TYPE STATIC)
endif()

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

    # ── CTest 分层标签（#1194 原生构建体系）────────────────────
    # CTest 测试属性是目录作用域的，顶层无法为子目录中的用例补 LABELS
    # （CMake 3.28 才有 set_property(TEST ... DIRECTORY)，本仓库最低 3.22）。
    # 因此在此接管 add_test，让标签在测试定义现场生效。必须先于所有
    # add_subdirectory() 调用。
    include(cmake/HuayanTestLabels.cmake)
    huayan_enable_test_labeling()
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
#
# 标准 C++ 根目录必须保持 Qt 无关。CMAKE_AUTOMOC/AUTOUIC/AUTORCC 是目录级属性，
# 会被后续 add_subdirectory() 继承；一旦为标准 C++ 目标开启，配置期边界门
# （cmake/HuayanQtPolicy.cmake 的 huayan_enforce_qt_boundary）即判定其“使用 Qt”
# 并 FATAL_ERROR。这些目标不含 Q_OBJECT，无需 autogen，故进入前关闭、退出后恢复。
set(_huayan_saved_automoc ${CMAKE_AUTOMOC})
set(_huayan_saved_autouic ${CMAKE_AUTOUIC})
set(_huayan_saved_autorcc ${CMAKE_AUTORCC})
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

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

# 恢复 Qt autogen：以下为 Qt 界面目标。
set(CMAKE_AUTOMOC ${_huayan_saved_automoc})
set(CMAKE_AUTOUIC ${_huayan_saved_autouic})
set(CMAKE_AUTORCC ${_huayan_saved_autorcc})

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
    add_subdirectory(src/uibridge)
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

# Microservices / gateways: standalone C++20, no Qt dependency.
# 同上：services 与 src/gateways 属标准 C++ 根，autogen 必须保持关闭。
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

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

# 恢复 Qt autogen：测试目标（tests/）包含 Qt/QML 测试。
set(CMAKE_AUTOMOC ${_huayan_saved_automoc})
set(CMAKE_AUTOUIC ${_huayan_saved_autouic})
set(CMAKE_AUTORCC ${_huayan_saved_autorcc})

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

# ── Repository-level install rules (single source of truth for packaging) ──
include(cmake/package/InstallRules.cmake)

# ── Qt / standard C++ boundary gate (unified build system) ──
# Enforce the scope's Qt usage policy and the standard C++ link-closure rule
# after every target is defined. This is the configure-time backstop to the
# static source-tree boundary scan performed by the orchestrator.
include(cmake/HuayanStandardCpp.cmake)
include(cmake/HuayanQtPolicy.cmake)
include(cmake/HuayanTargets.cmake)
huayan_verify_scope_targets()
huayan_enforce_qt_boundary()

# 说明：用户文档（docs/user/*）的安装规则由 cmake/package/InstallRules.cmake
# 统一维护（打包唯一事实源），且已对缺失文件做存在性守卫。此处原有的重复且无守卫
# 的 install(FILES ...) 会在文档治理迁移后（sample-projects-v1.md 已下线）
# 导致 install 阶段硬失败，故移除。



# ── AT4：动态链接部署 —— 安装 Huayan 共享库、可执行文件与第三方 DLL ──
# 动态优先策略下，运行期依赖分散到多个 DLL（与 build/bin 统一输出布局一致），
# 安装到同一 bin 目录便于运行时同目录加载。第三方 header-only 库（spdlog/rapidjson）
# 无 DLL，无需安装；libmodbus 已在 cmake/LibModbus.cmake 自行安装。
if(HUAYAN_BUILD_CORE)
    # Huayan 自有共享库（HUAYAN_LIB_TYPE = SHARED 时）
    set(_huayan_shared_targets
        HuayanShared
        HuayanUiBridge
        huayan_iec61499_model
        huayan_rustfs_interface
        hy_adapters
        hy_binding
        hy_gateway
        modbus
        hy_messaging
        hy_project_model
        hy_tags
    )
    foreach(_t ${_huayan_shared_targets})
        if(TARGET ${_t})
            install(TARGETS ${_t}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
                LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
                ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            )
        endif()
    endforeach()

    # 可执行程序
    foreach(_t HuayanDesigner HuayanPrototypeReview HuayanRuntime)
        if(TARGET ${_t})
            install(TARGETS ${_t}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            )
        endif()
    endforeach()

    # 第三方共享库 DLL（动态优先：open62541 / paho.mqtt.c 已翻为 SHARED）
    foreach(_t open62541 paho-mqtt3c)
        if(TARGET ${_t})
            install(TARGETS ${_t}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
                LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
            )
        endif()
    endforeach()
endif()

# ── 源码树静态门禁与分层统计（#1194 原生构建体系）────────────────────
# 标签本身已在 add_test() 现场打好（见文件前部 huayan_enable_test_labeling）。
# 这里补注册 boundary / encoding 两个静态门禁用例，并输出分层统计，
# 取代旧 Python 编排器中按阶段调用 ctest 却实际匹配 0 个用例的空转实现。
if(HUAYAN_BUILD_TESTS)
    huayan_register_source_gates()
    huayan_test_label_summary()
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

include(CPack)
