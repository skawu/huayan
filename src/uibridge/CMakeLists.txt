# HuayanUiBridge — UI/运行时桥接层（动态库）
#
# 容纳必须直接操作 QML 场景树（QQuickWindow / sceneRoot / setProperty）的
# 桥接组件，例如 ActionExecutor（EventFlow 动作闭环 V1.1）。
# 这些代码天然依赖 Qt GUI/Quick 框架，按 AT-2 从核心库 HuayanShared 拆出，
# 使 HuayanShared 不再链接 Qt UI 框架，满足"非 UI 核心层不依赖 Qt"红线。

add_library(HuayanUiBridge ${HUAYAN_LIB_TYPE}
    actionexecutor.cpp
    actionexecutor.h
    flowruntime.cpp
    flowruntime.h
)

include(GenerateExportHeader)
# AT3：生成导出宏头，供跨 DLL 边界消费的 QObject 类（ActionExecutor/FlowRuntime）标注
generate_export_header(HuayanUiBridge
    BASE_NAME huayanuibridge
    EXPORT_FILE_NAME huayanuibridge_export.h
)
target_sources(HuayanUiBridge PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/huayanuibridge_export.h)

target_include_directories(HuayanUiBridge
    PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/common
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_libraries(HuayanUiBridge
    PUBLIC
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    HuayanShared
    HuayanI18n
    spdlog::spdlog_header_only
)
