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
    HuayanUiBridge
    huayan_iec61499_model
    huayan_rustfs_interface
    hy_adapters
    hy_binding
    hy_gateway
    hy_gateway_core
    modbus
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

# ── Windows Qt Quick deploy libraries (official Qt, guarded by HUAYAN_HAS_QT) ──
# The per-app windeployqt step (qt_generate_deploy_script, see QtDeploy.cmake)
# already copies the Qt runtime. This explicit list covers the Quick style
# plugins that the generic deploy sometimes misses on Windows. No-op on non-Qt
# builds and on non-Windows hosts.
if(HUAYAN_HAS_QT AND WIN32 AND HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES)
    install(
        FILES ${HUAYAN_WINDOWS_QT_QUICK_DEPLOY_LIBRARIES}
        DESTINATION ${CMAKE_INSTALL_BINDIR}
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

# ── #1177 展示闭环：随程序提供可一键打开的参考泵工程与离线工业资产包 ──────
# Designer 的 assetCatalog() 从安装布局下 assets/primitives/<pkg>/catalog.json 解析
# 内置资产（含 sha256/schema 校验）；缺包会退化为占位矩形，故必须随安装包分发。
if(EXISTS "${CMAKE_SOURCE_DIR}/examples/projects/pump-station-monitoring-canonical.hy")
    install(
        FILES "${CMAKE_SOURCE_DIR}/examples/projects/pump-station-monitoring-canonical.hy"
        DESTINATION "examples/projects"
    )
endif()
if(EXISTS "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets/catalog.json")
    install(
        DIRECTORY "${CMAKE_SOURCE_DIR}/assets/primitives/industrial-assets"
        DESTINATION "assets/primitives"
    )
endif()
# 不随包分发 schemas/：C++ 目录解析在找不到 schema 时仍做 sha256 完整性校验，
# 而现存的 component.industrial-pump.json 含历史 valueType "int"（不在 schema 枚举内），
# 安装 schema 反而会让水泵资产被校验跳过。此处只做最小展示修复，不改资产定义。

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
