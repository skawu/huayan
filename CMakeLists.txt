cmake_minimum_required(VERSION 3.22)
project(HuayanSCADA VERSION 1.0.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(GNUInstallDirs)

if(DEFINED ENV{QTDIR})
    list(PREPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}")
elseif(WIN32 AND EXISTS "C:/Qt/6.8.3/mingw_64")
    list(PREPEND CMAKE_PREFIX_PATH "C:/Qt/6.8.3/mingw_64")
endif()

# 默认安装前缀收口到构建目录内，避免未显式指定时落到系统目录。
if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/install" CACHE PATH "Huayan 默认安装目录" FORCE)
endif()

# 确保使用绝对路径
get_filename_component(CMAKE_INSTALL_PREFIX "${CMAKE_INSTALL_PREFIX}" ABSOLUTE CACHE)

# ── 构建目标选项 ──────────────────────────────────────────
option(HUAYAN_BUILD_PLATFORM_CORE "Build standard C++ platform core targets" ON)
option(HUAYAN_BUILD_CORE "Build Qt-based UI targets (runtime, designer, etc.)" ON)
option(HUAYAN_BUILD_REALTIME "Build real-time data service (standalone C++20)" ON)
option(HUAYAN_BUILD_PROJECT_MGMT "Build project management service (standalone C++20)" ON)
option(HUAYAN_BUILD_GATEWAYS "Build protocol gateways (standard C++20)" ON)
option(HUAYAN_BUILD_TESTS "Build Huayan unit tests" ON)

if(HUAYAN_BUILD_GATEWAYS AND NOT HUAYAN_BUILD_PLATFORM_CORE)
    message(FATAL_ERROR "HUAYAN_BUILD_GATEWAYS requires HUAYAN_BUILD_PLATFORM_CORE")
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

# ── 平台核心目标（标准 C++，不依赖 Qt）──────────────────────
if(HUAYAN_BUILD_PLATFORM_CORE)
    add_subdirectory(core)
endif()

# ── Qt 界面目标（Designer / Runtime）──────────────────────
if(HUAYAN_BUILD_CORE)
    add_subdirectory(third_party/libmodbus)
    add_subdirectory(shared)
    add_subdirectory(src/i18n)
    add_subdirectory(designer)
    add_subdirectory(runtime)
    add_subdirectory(src/iec61499)
    add_subdirectory(src/rustfs)
endif()

# ── 微服务（V0.4+，独立 C++20，不依赖 Qt）─────────────────
if(HUAYAN_BUILD_REALTIME)
    add_subdirectory(services/realtime)
endif()

# ── 项目管理服务（V0.4.2+，独立 C++20，不依赖 Qt）─────────────
if(HUAYAN_BUILD_PROJECT_MGMT)
    add_subdirectory(services/project-mgmt)
endif()

# ── 协议网关（标准 C++20，不依赖 Qt）──────────────────────
if(HUAYAN_BUILD_GATEWAYS)
    add_subdirectory(gateways)
    add_subdirectory(services/hy-adapter-mqtt-bridge-service)
endif()

# ── 单元测试 ───────────────────────────────────────────────
if(HUAYAN_BUILD_TESTS)
    enable_testing()
    if(HUAYAN_BUILD_PLATFORM_CORE)
        add_subdirectory(tests/v0_2)
    endif()
    if(HUAYAN_BUILD_GATEWAYS)
        add_subdirectory(tests/gateways)
        add_subdirectory(tests/services/hy-adapter-mqtt-bridge-service)
    endif()
    if(HUAYAN_BUILD_CORE)
        add_subdirectory(tests/unit)
        add_subdirectory(tests/iec61499)
        add_subdirectory(tests/rustfs)
        add_subdirectory(tests/smoke)
        add_subdirectory(tests/runtime_bridge)
        add_subdirectory(tests/services_e2e)
        add_subdirectory(tests/runtime_e2e)
        add_subdirectory(tests/benchmark)
    endif()
    add_subdirectory(tests/realtime)
endif()

if(WIN32 AND HUAYAN_BUILD_CORE)
    install(
        FILES ${HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES}
        DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
endif()

# V1 正式样例与用户说明进入安装/打包产物，保证开箱即用。
install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/examples/projects/v1"
    DESTINATION "examples/projects"
)

install(
    FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/sample-projects-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/first-hour-experience-v1.md"
    DESTINATION "docs/user"
)

install(
    FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
    DESTINATION "."
    RENAME "README_CN.md"
)

set(CPACK_PACKAGE_NAME "Huayan")
set(CPACK_PACKAGE_VENDOR "Huayan")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_INSTALL_DIRECTORY "Huayan")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")

if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
    # 安装器骨架：先落 NSIS 配置主线，后续再继续补完整安装器细节。
    set(CPACK_NSIS_DISPLAY_NAME "Huayan")
    set(CPACK_NSIS_PACKAGE_NAME "Huayan")
    set(CPACK_NSIS_CONTACT "Huayan Team")
    set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
    set(CPACK_NSIS_MODIFY_PATH OFF)
elseif(UNIX AND NOT APPLE)
    # Detect package manager: prefer DEB on Debian/Ubuntu, RPM on Red Hat/CentOS
    set(CPACK_GENERATOR "DEB;TGZ")
    set(CPACK_DEBIAN_PACKAGE_MAINTAINER "Huayan Team")
    set(CPACK_DEBIAN_PACKAGE_SECTION "devel")
    set(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
    # Qt is deployed alongside binaries, not via system packages
    set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS OFF)
endif()

include(CPack)
