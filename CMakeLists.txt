cmake_minimum_required(VERSION 3.22)
# 产品版本权威值（#2745 P1-8 版本口径；裁定 D90-a=A：与 CHANGELOG 当前版本线对齐）。
# 该值经 HUAYAN_PRODUCT_VERSION 编译期定义贯通 apps/designer 与 apps/runtime
# （setApplicationVersion + QML huayanProductVersion）；变更会改变产物版本串。
# 发布新版本时：先更新 CHANGELOG.md 顶部条目，再同步本行。
project(HuayanSCADA VERSION 0.8.2.1 LANGUAGES C CXX)

# Product Version is one build-time authority consumed by all official products.
# Keep this separate from CMake subproject PROJECT_VERSION values.
set(HUAYAN_PRODUCT_VERSION "${PROJECT_VERSION}" CACHE INTERNAL
    "Canonical Huayan product version")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC 源码包含中文，强制 UTF-8 编译避免 "字符串字面量中的换行符" 错误
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(GNUInstallDirs)

# Standard C++ services use Threads::Threads independently of Qt.
find_package(Threads REQUIRED)

# B1 (P0-G): asymmetric release-authority verification uses OpenSSL. Resolve it
# ONCE at the top level so OpenSSL_FOUND / OPENSSL_ROOT_DIR / OpenSSL::Crypto are
# visible in EVERY subdirectory. Previously find_package() was only called inside
# src/runtime, so sibling directories (apps/runtime, services, tests) evaluated
# `if(OpenSSL_FOUND ...)` as false and never shipped libcrypto-3-x64.dll — the
# delivered Runtime/Designer executables could not start on a clean machine.
if(NOT DEFINED OPENSSL_ROOT_DIR AND DEFINED ENV{OPENSSL_ROOT_DIR}
   AND NOT "$ENV{OPENSSL_ROOT_DIR}" STREQUAL "")
    set(OPENSSL_ROOT_DIR "$ENV{OPENSSL_ROOT_DIR}" CACHE PATH "Explicit OpenSSL toolchain root")
endif()
if(NOT DEFINED OPENSSL_ROOT_DIR AND EXISTS "C:/Qt/Tools/OpenSSLv3/Win_x64")
    # Local DevTools OpenSSL for this Draft; CI should provide OpenSSL or set
    # OPENSSL_ROOT_DIR explicitly.
    set(OPENSSL_ROOT_DIR "C:/Qt/Tools/OpenSSLv3/Win_x64" CACHE PATH
        "OpenSSL root (local DevTools)" FORCE)
endif()
find_package(OpenSSL REQUIRED)
# FindOpenSSL may resolve a Windows installation from its registry/default
# search paths without populating OPENSSL_ROOT_DIR. Recover the same discovered
# installation for the existing runtime DLL staging/install rules, never a
# second unrelated OpenSSL installation.
if(WIN32 AND NOT OPENSSL_ROOT_DIR AND OPENSSL_INCLUDE_DIR)
    get_filename_component(_hy_openssl_candidate "${OPENSSL_INCLUDE_DIR}" DIRECTORY)
    if(EXISTS "${_hy_openssl_candidate}/bin/libcrypto-3-x64.dll")
        set(OPENSSL_ROOT_DIR "${_hy_openssl_candidate}")
    endif()
    unset(_hy_openssl_candidate)
endif()

# B1 (P0-G): provision the release-authority trust anchors and enforce the
# DEV/PRODUCTION separation (no default DEV trust root in a shipping build,
# no private key material in the install tree). Must run before any target that
# includes runtime_native/ReleaseAuthorityCrypto.h.
include(cmake/HuayanReleaseTrustAnchors.cmake)

# Qt Kit 由调用方或统一构建入口选择；禁止硬编码跨 ABI 的旧 Kit 回退。
if(NOT CMAKE_PREFIX_PATH AND DEFINED ENV{QTDIR} AND NOT "$ENV{QTDIR}" STREQUAL "")
    list(PREPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}")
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
option(HUAYAN_BUILD_GATEWAYS "Build protocol gateways (standard C++20)" ON)
option(HUAYAN_BUILD_SERVICE_SKELETONS "Build standard hy-* service entrypoints" ON)
option(HUAYAN_BUILD_TESTS "Build Huayan unit tests" ON)
option(HUAYAN_BUILD_MODBUS "Build libmodbus-backed Modbus components" OFF)
option(HUAYAN_BUILD_MQTT "Build Paho MQTT-backed components" OFF)
option(HUAYAN_BUILD_OPCUA "Build open62541-backed OPC UA components" OFF)
option(HUAYAN_USE_BUNDLED_LIBMODBUS "Build libmodbus from depends/libmodbus" ON)
option(HUAYAN_USE_SYSTEM_LIBMODBUS "Use a system libmodbus instead of the bundled submodule" OFF)
option(HUAYAN_USE_BUNDLED_PAHO "Use bundled/offline Paho MQTT archives" OFF)
option(HUAYAN_ALLOW_FETCHCONTENT "Allow dependency FetchContent fallbacks" OFF)

# ── Scope resolution (unified build system) ─────────────────
# Translate the orchestrator-selected HUAYAN_SCOPE into the existing
# HUAYAN_BUILD_* options. No new boolean switches are introduced here.
include(cmake/HuayanOptions.cmake)
huayan_apply_scope()

# 微服务 CMake 样板收敛（可执行 + install + 测试统一函数，见 cmake/HuayanService.cmake）。
include(cmake/HuayanService.cmake)

# ── 产品边界（#1200 P1-6）：Scope 唯一事实源决定加入哪些 Qt 界面产品 ──
# 由 HUAYAN_SCOPE_PRODUCTS_<scope>（cmake/scope-targets.cmake）推导 designer /
# runtime 是否加入构建图，取代原先“HUAYAN_BUILD_CORE 下无条件加 designer”的漂移
# （那会让 runtime-minimal 实际产出 Designer + Runtime）。
#   runtime-minimal → 仅 apps/runtime
#   designer        → 仅 apps/designer
#   desktop-core    → 二者
#   full-platform   → 二者
#   backend-local / gateway-dev → 二者都不加
# legacy（无 HUAYAN_SCOPE）保持显式 option() 行为。
set(_huayan_wants_designer FALSE)
set(_huayan_wants_runtime FALSE)
if(DEFINED HUAYAN_SCOPE AND NOT HUAYAN_SCOPE STREQUAL "")
    set(_huayan_products "${HUAYAN_SCOPE_PRODUCTS_${HUAYAN_SCOPE}}")
    if("designer" IN_LIST _huayan_products)
        set(_huayan_wants_designer TRUE)
    endif()
    if("runtime" IN_LIST _huayan_products)
        set(_huayan_wants_runtime TRUE)
    endif()
else()
    set(_huayan_wants_designer ${HUAYAN_BUILD_CORE})
    set(_huayan_wants_runtime ${HUAYAN_BUILD_CORE})
endif()

# Runtime 要求 MQTT；Scope 声明了 Runtime 却未启用 MQTT 属配置矛盾，直接失败，
# 不得静默跳过（否则 SBOM/install-smoke 会声称含 Runtime 而实际没有）。
if(_huayan_wants_runtime AND NOT HUAYAN_BUILD_MQTT)
    message(FATAL_ERROR
        "Scope '${HUAYAN_SCOPE}' 声明包含 Runtime 产品，但 HUAYAN_BUILD_MQTT=OFF。"
        "Runtime 当前依赖 Paho MQTT，启用 MQTT（或改用不含 Runtime 的 Scope）。")
endif()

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
    find_package(Qt6 6.12 REQUIRED COMPONENTS
        Core Quick
        QuickControls2
        QuickTemplates2
        QuickLayouts
        QuickDialogs2
        Network Sql
    )
    set(HUAYAN_HAS_QT ON)

    # Qt Quick Controls 2 风格插件（FluentWinUI3 / Fusion / Material / Universal /
    # Imagine 等及其 *Impl/*Utils 内部库）不再手工点名部署。huayan_deploy_qt_app()
    # 已通过 Qt 官方部署 API（qt_generate_deploy_script ->
    # qt_deploy_runtime_dependencies + qt_deploy_qml_imports，底层 windeployqt）
    # 按实际依赖自动收集这些插件 DLL，见 cmake/package/QtDeploy.cmake。
    # 手写清单随 Qt 版本/风格模块增减漂移，故移除（部署现代化，对应 #1194）。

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
    add_subdirectory(src/tagstore)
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
                "${CMAKE_CURRENT_SOURCE_DIR}/depends/libmodbus"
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
    if(_huayan_wants_designer)
        add_subdirectory(apps/designer)
    else()
        message(STATUS "Skipping apps/designer：当前 Scope '${HUAYAN_SCOPE}' 未声明 Designer 产品")
    endif()
    if(_huayan_wants_runtime)
        add_subdirectory(apps/runtime)
    else()
        message(STATUS "Skipping apps/runtime：当前 Scope '${HUAYAN_SCOPE}' 未声明 Runtime 产品")
    endif()
    add_subdirectory(src/iec61499)
    add_subdirectory(src/storage/rustfs)
endif()

# Microservices / gateways: standalone C++20, no Qt dependency.
# 同上：services 与 src/gateways 属标准 C++ 根，autogen 必须保持关闭。
set(CMAKE_AUTOMOC OFF)
set(CMAKE_AUTOUIC OFF)
set(CMAKE_AUTORCC OFF)

# 注：services/realtime 与 services/project-mgmt 目录已不存在（历史服务，未随代码库保留），
# 其对应的 HUAYAN_BUILD_REALTIME / HUAYAN_BUILD_PROJECT_MGMT 选项一并退役，避免遗留的
# 孤儿 add_subdirectory 在 legacy 模式（原 HUAYAN_BUILD_REALTIME 默认 ON）下配置期崩溃。
# 现有微服务统一由 HUAYAN_BUILD_SERVICE_SKELETONS 驱动（见 services/CMakeLists.txt）。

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

    # ── 构建体系原生脚本测试（#1200 P1）：preset / 依赖锁 / SBOM / MinGW ──
    # 全部用 `cmake -P` 运行，不引入 Python。随任一 Scope 构建一并注册，
    # 保证构建体系自身的修复在 CI 上持续受验。
    add_subdirectory(cmake/scripts/tests)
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



# 说明：Huayan 共享库 / 可执行 / 第三方 DLL 的 install 规则原先写在此处，且整体
# 被 if(HUAYAN_BUILD_CORE) 包住——那是 Qt 门槛，导致所有标准 C++ Scope
# （gateway-dev 等）的产物根本不进安装树。规则已迁入
# cmake/package/InstallRules.cmake 并改为按 Scope 事实源装配，见该文件。

# ── 源码树静态门禁与分层统计（#1194 原生构建体系）────────────────────
# 标签本身已在 add_test() 现场打好（见文件前部 huayan_enable_test_labeling）。
# 这里补注册 boundary / encoding 两个静态门禁用例，并输出分层统计，
# 取代旧 Python 编排器中按阶段调用 ctest 却实际匹配 0 个用例的空转实现。
if(HUAYAN_BUILD_TESTS)
    huayan_register_source_gates()
    huayan_test_label_summary()
endif()

# CPack 配置唯一事实源：cmake/package/Packaging.cmake（其末尾 include(CPack)）。
# 不得在此处内联重复 CPACK_* 变量，否则与 Packaging.cmake 漂移；迁移自 #1117 的
# CPack 收敛修复，并使 CPACK_PACKAGE_CHECKSUM SHA256 等设置真正生效。
# Private-key install guard must be LAST: the final tree includes children
# from the Runtime/Designer subdirectories plus the unified package rules.
# A guard registered when the trust module was loaded ran too early.
huayan_register_release_install_guard()

include(cmake/package/Packaging.cmake)
