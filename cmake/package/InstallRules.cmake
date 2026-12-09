# ============================================================================
# Huayan repository-level install rules — single source of truth for packaging.
#
# Every artifact that reaches an end-user package is installed through a CMake
# `install()` rule: target rules live next to their targets, and the
# repository-level (non-target) rules live here. CPack (see Packaging.cmake)
# only packages what `cmake --install` produces; it never copies files on its
# own. Keep this file the canonical home for repository-level install rules so
# the install tree is the sole, auditable source for packaged artifacts.
#
# IMPORTANT: this file is `include()`d from the root CMakeLists, so
# `CMAKE_CURRENT_SOURCE_DIR` points at `cmake/package/`. All repository-relative
# paths below use `CMAKE_SOURCE_DIR` (the top-level project) on purpose.
# ============================================================================

# ── Huayan 目标安装规则（#1194：从根 CMakeLists 迁入，去掉 Qt 门槛）────────
#
# 这些规则原先写在根 CMakeLists 末尾，并整体包在 if(HUAYAN_BUILD_CORE) 里。
# HUAYAN_BUILD_CORE 表达的是「构建 Qt 界面目标」，把它当作安装开关会导致所有
# 标准 C++ Scope 的产物根本不进安装树：例如 gateway-dev 会构建出
# libhy_gateway.so 却只安装 examples/，打出来的包不含任何产品二进制。
#
# 正确做法是让安装列表与 Scope 解耦：下面每一项都用 if(TARGET) 守卫，
# 当前 Scope 没构建的目标自动跳过，因此同一份规则对六个 Scope 都成立。
# 安装树是否真的拿到了 Scope 声明的产物，由 install-smoke 按
# cmake/scope-targets.cmake 的 target truth 反查（见 HuayanSmoke.cmake）。
#
# 动态优先策略下运行期依赖分散在多个动态库，统一装进 bin/ 便于同目录加载。
# header-only 库（spdlog / rapidjson）无产物，无需安装；
# libmodbus 由 cmake/dependencies/LibModbus.cmake 自行安装；
# 各 hy-service-* 可执行在自己的 CMakeLists 中安装（target 规则就近维护）。

set(_huayan_install_libraries
    HuayanShared
    # HuayanI18n is a direct runtime dependency of HuayanRuntime (i18n context
    # property). Without an install rule the exe shipped in the delivery package
    # failed to start with 0xC0000135 (DLL not found) on a clean machine.
    HuayanI18n
    HuayanUiBridge
    huayan_iec61499_model
    huayan_rustfs_interface
    hy_adapters
    hy_binding
    hy_gateway
    hy_gateway_core
    # 注：bundled libmodbus 由 cmake/dependencies/LibModbus.cmake 自行安装，不在此列表。
    hy_messaging
    hy_project_model
    hy_tags
)
foreach(_t IN LISTS _huayan_install_libraries)
    if(TARGET ${_t})
        # INTERFACE 库（如 hy_gateway_core）不产出文件，install(TARGETS) 对其
        # 没有意义，跳过以免留下空规则。
        get_target_property(_huayan_type ${_t} TYPE)
        if(NOT _huayan_type STREQUAL "INTERFACE_LIBRARY")
            install(TARGETS ${_t}
                RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
                LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
                ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            )
        endif()
    endif()
endforeach()

# Qt 界面可执行（非 Qt Scope 下这些 target 不存在，自动跳过）。
foreach(_t HuayanDesigner HuayanPrototypeReview HuayanRuntime)
    if(TARGET ${_t})
        install(TARGETS ${_t} RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
    endif()
endforeach()

# 第三方共享库（动态优先：open62541 / paho.mqtt.c 已翻为 SHARED）。
foreach(_t open62541 paho-mqtt3c)
    if(TARGET ${_t})
        install(TARGETS ${_t}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_BINDIR}
        )
    endif()
endforeach()

# Windows Qt Quick 风格插件部署已交由 Qt 官方部署 API 自动完成
# （huayan_deploy_qt_app -> qt_deploy_runtime_dependencies / qt_deploy_qml_imports，
# 底层 windeployqt 按实际依赖收集 QuickControls2* 风格插件 DLL）。
# 原手工点名清单 HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES 已随部署现代化移除。

# Canonical schemas used by the Designer editor and independent Runtime package
# validation must ship with the installed products. This is packaging only:
# original schema files and their normative contracts remain unchanged.
if(EXISTS "${CMAKE_SOURCE_DIR}/schemas")
    install(
        DIRECTORY "${CMAKE_SOURCE_DIR}/schemas/"
        DESTINATION "schemas"
        FILES_MATCHING PATTERN "*.json"
    )
endif()

# ── V1 example projects ────────────────────────────────────────────────────
# Authored in the repo; guarded so a minimal checkout without examples still
# installs cleanly.
if(EXISTS "${CMAKE_SOURCE_DIR}/examples/projects/v1")
    install(
        DIRECTORY "${CMAKE_SOURCE_DIR}/examples/projects/v1"
        DESTINATION "examples/projects"
    )
endif()

# ── Canonical reference projects (shipped as read-only templates) ──────────
# Designer welcome/projectNew exposes both pump and tank. Ship both from the SAME install
# rules instead of relying on the developer source tree to supply the tank.
# Opening a template still creates a user-writable copy; originals stay intact.
foreach(_huayan_reference_project
        pump-station-monitoring-canonical.hy
        tank-level-monitoring-canonical.hy
        dual-pump-monitoring-canonical.hy)
    if(EXISTS "${CMAKE_SOURCE_DIR}/examples/projects/${_huayan_reference_project}")
        install(
            FILES "${CMAKE_SOURCE_DIR}/examples/projects/${_huayan_reference_project}"
            DESTINATION "examples/projects"
        )
    endif()
endforeach()
# 离线工业资产包（catalog + 构件定义 + 预览/运行态 QML 依赖）。
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets")
    install(
        DIRECTORY "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets"
        DESTINATION "assets/primitives"
    )
endif()
# Static browsing thumbnails are not versioned asset definitions.
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-thumbnails")
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-thumbnails"
            DESTINATION "assets/primitives")
endif()

# ── User docs (authored separately; may be absent in minimal checkouts) ────
# Never fail the install when these docs are missing.
set(_huayan_user_docs "")
foreach(_doc
        "${CMAKE_SOURCE_DIR}/docs/user/sample-projects-v1.md"
        "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        "${CMAKE_SOURCE_DIR}/docs/user/first-hour-experience-v1.md")
    if(EXISTS "${_doc}")
        list(APPEND _huayan_user_docs "${_doc}")
    endif()
endforeach()

if(_huayan_user_docs)
    install(FILES ${_huayan_user_docs} DESTINATION "docs/user")
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md")
    install(
        FILES "${CMAKE_SOURCE_DIR}/docs/user/quick-start-from-package-v1.md"
        DESTINATION "."
        RENAME "README_CN.md"
    )
endif()
