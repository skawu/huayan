# HuayanDesigner — 构建编排入口
#
# 本文件只负责：项目声明、外部依赖、全局编译设置、子目录编排与安装/部署。
#   src/     产品可执行目标（HuayanDesigner / HuayanPrototypeReview）
#   tests/   QML 契约、持久化保真与闭环回归目标
#   cmake/   公共路径事实源、依赖清单与测试封装函数
# 具体的源文件清单不要写在这里。

cmake_minimum_required(VERSION 3.16)
project(HuayanDesigner LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.12 REQUIRED COMPONENTS
    Core Quick Concurrent
    QuickControls2
    QuickTemplates2
    QuickLayouts
    QuickDialogs2
    Network
)

# 测试专用 offscreen 平台插件路径（offscreen 环境整改，独立工程质量改动）：直接复用 Qt SDK
# 的 platforms 目录，不手工复制 qoffscreen DLL，也不将其加入正式产品安装包。测试源码据此
# qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", ...) 让 Qt 在 SDK 中找到 qoffscreend.dll。
get_filename_component(_huayan_qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
add_compile_definitions(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR="${_huayan_qt_prefix}/plugins/platforms")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/DesignerCommon.cmake")

# ── HuayanPrototypeReview 原型审核入口 ──
# TD-05 / #2717（裁定 D4=b）：原型评审资源与产品资源分离。产品二进制不再包含该
# non-production 面。
option(HUAYAN_PROTOTYPE_REVIEW "Build prototype review entry" ON)

add_subdirectory(src)

if(HUAYAN_BUILD_TESTS)
    add_subdirectory(tests)
endif()

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

# Official Qt 6 deploy: copies the Qt runtime, plugins and QML imports into the
# install tree via windeployqt / macdeployqt. Implemented in cmake/package/QtDeploy.cmake.
huayan_deploy_qt_app(
    TARGET HuayanDesigner
    QML_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
)

# 注：Qt 运行时 / QML imports 部署与 install(SCRIPT) 已由上方 huayan_deploy_qt_app
# 统一完成（cmake/package/QtDeploy.cmake），此处不再重复，避免双部署与
# 引用未定义变量 huayan_designer_deploy_script 导致配置期报错。迁移自 #1117。
