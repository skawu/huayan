cmake_minimum_required(VERSION 3.22)
project(hy-runtime-service LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

# 硬 seam 约束：仅请求 Qt6::Core。不请求 Gui / Quick / Qml / Widgets，
# 从 CMake 层面保证无界面进程不会链接任何 Qt GUI 模块。
find_package(Qt6 6.8 REQUIRED COMPONENTS Core)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_executable(hy-runtime-service src/main.cpp)

# 硬 seam 依赖：无 GUI 的运行时编排层 + IEC 61499 引擎 + 基础原语。
# 注意：不再依赖 hy_runtime_core（其传递 hy_application / hy_infrastructure /
# hy_protocols，且经由 RuntimeSession 桩路径尚未接入 IEC 引擎）；
# 本服务直接走 IEC 61499 引擎路径（与 apps/runtime 同一套引擎）。
target_link_libraries(hy-runtime-service PRIVATE
    hy_iec61499_runtime
    huayan_iec61499_model
    hy_common
    Qt6::Core
)

target_compile_features(hy-runtime-service PRIVATE cxx_std_20)

install(TARGETS hy-runtime-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-runtime-service)
