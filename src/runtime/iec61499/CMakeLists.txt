# 无界面 IEC 61499 运行时编排层（硬 seam）
#
# 与 apps/runtime 共用同一套 IEC 61499 引擎（huayan_iec61499_model）与
# DeviceModel / Serializer（同 target）。仅部署面不同：apps/runtime 为 UI app，
# 本 target 供 hy-runtime-service 无界面进程链接（见 ADR-002 / ADR-009）。
#
# 硬 seam 约束：仅依赖 Qt6::Core（HEADLESS）。不引入任何 Qt GUI 模块，
# 也不依赖 HuayanShared / qt-shared（其经 actionexecutor.cpp 引入 Qt6::Gui）。

add_library(hy_iec61499_runtime STATIC
    runtime/HeadlessRuntimeManager.h
    runtime/HeadlessRuntimeManager.cpp
)

target_include_directories(hy_iec61499_runtime
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(hy_iec61499_runtime
    PUBLIC
    huayan_iec61499_model
    hy_common
    Qt6::Core
)

target_compile_features(hy_iec61499_runtime PUBLIC cxx_std_20)
