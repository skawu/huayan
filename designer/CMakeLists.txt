cmake_minimum_required(VERSION 3.16)
project(HuayanDesigner LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Quick QuickControls2 QuickDialogs2 Network
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(SCADADesigner
    src/designer_entry.cpp
    src/projectdocumentcontroller.cpp
    src/projectdocumentcontroller.h
    ../resources.qrc
)

target_include_directories(SCADADesigner
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(SCADADesigner PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(SCADADesigner PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
    Qt6::Network
    HuayanShared
)

install(TARGETS SCADADesigner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# 手动部署 QML 组件，避免 qt.conf 路径问题
install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../shared/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

# 手动创建 qt.conf 文件
if(WIN32)
    install(
        CODE "
            file(WRITE \"${CMAKE_INSTALL_PREFIX}/bin/qt.conf\" \"[Paths]\\nPrefix = ..\\n\")
        "
    )
endif()

# Designer 入口直接 import QtQuick.Dialogs，当前 qrc 根路径下
# 的 import 扫描在 install 阶段不会稳定把该模块带进来。
# 这里显式补齐模块目录，避免 install 后 smoke-test 缺少对话框依赖。
get_target_property(_qt_qmake_location Qt6::qmake IMPORTED_LOCATION)
if(_qt_qmake_location)
    get_filename_component(_qt_bin_dir "${_qt_qmake_location}" DIRECTORY)
    get_filename_component(_qt_prefix_dir "${_qt_bin_dir}" DIRECTORY)
    set(_qt_qml_dir "${_qt_prefix_dir}/qml")

    if(EXISTS "${_qt_qml_dir}/QtQuick/Dialogs")
        install(
            DIRECTORY "${_qt_qml_dir}/QtQuick/Dialogs"
            DESTINATION "qml/QtQuick"
        )
    endif()
endif()
