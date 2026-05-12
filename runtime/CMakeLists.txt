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
    QuickTemplates2
    QuickLayouts
    QuickDialogs2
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
    Qt6::QuickTemplates2
    Qt6::QuickLayouts
    Qt6::QuickDialogs2
    Qt6::Network
    Qt6::Sql
    Qt6::Charts
    HuayanShared
)

install(TARGETS SCADARuntime
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../shared/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

qt_generate_deploy_script(
    TARGET SCADARuntime
    OUTPUT_SCRIPT huayan_runtime_deploy_script
    CONTENT "
set(_huayan_deploy_tool_options \"\")
if(__QT_DEPLOY_SYSTEM_NAME STREQUAL \"Windows\")
    list(APPEND _huayan_deploy_tool_options
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/qml]]
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/templates]]
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/../shared/qml]]
    )
endif()

qt_deploy_runtime_dependencies(
    EXECUTABLE $<TARGET_FILE:SCADARuntime>
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS \${_huayan_deploy_tool_options}
)

qt_deploy_qml_imports(
    TARGET SCADARuntime
    QML_DIR qml
    PLUGINS_DIR .
)
"
)
install(SCRIPT ${huayan_runtime_deploy_script})
