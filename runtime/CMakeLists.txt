cmake_minimum_required(VERSION 3.16)
project(HuayanRuntime LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core
    Quick
    QuickControls2
    Network
    Sql
    Charts
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(SCADARuntime
    src/main.cpp
    ../resources.qrc
)

target_include_directories(SCADARuntime
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(SCADARuntime PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(SCADARuntime PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Sql
    Qt6::Charts
    HuayanShared
)

install(TARGETS SCADARuntime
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
