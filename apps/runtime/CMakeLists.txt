cmake_minimum_required(VERSION 3.22)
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
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(_HUAYAN_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../cmake")
if(NOT EXISTS "${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
    message(FATAL_ERROR "Huayan dependency entry not found: ${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
endif()
include("${_HUAYAN_CMAKE_DIR}/Dependencies.cmake")
huayan_resolve_paho_mqtt(PAHO_CPP_TARGET)

qt_add_executable(HuayanRuntime
    src/main.cpp
    ../../resources.qrc

    # V0.2 Runtime Qt bridge: standard C++ core -> Qt/QML UI adapter
    src/bridge/HyRuntimeBridge.h
    src/bridge/HyRuntimeBridge.cpp

    # Dashboard: real-time data bridge (V0.5.1.0)
    src/dashboard/MqttDataBridge.h
    src/dashboard/MqttDataBridge.cpp

    # Control: device action executor (V0.5.2.0)
    src/control/ActionExecutor.h
    src/control/ActionExecutor.cpp

    # Alarm: alarm rule engine and manager (V0.5.2.0)
    src/alarm/AlarmRule.h
    src/alarm/AlarmManager.h
    src/alarm/AlarmManager.cpp
)

target_include_directories(HuayanRuntime
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(HuayanRuntime PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(HuayanRuntime PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickTemplates2
    Qt6::QuickLayouts
    Qt6::QuickDialogs2
    Qt6::Network
    Qt6::Sql
    HuayanShared
    huayan_iec61499_model
    hy_common
    hy_project_model
    hy_messaging
    hy_adapters
    hy_tags
    hy_binding
    HuayanUiBridge
    ${PAHO_CPP_TARGET}
)

target_compile_features(HuayanRuntime PRIVATE cxx_std_20)

install(TARGETS HuayanRuntime
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# #33 Runtime QML resource/import 回归：在同一 qrc 树上确定性构造 shell。
if(BUILD_TESTING OR HUAYAN_BUILD_TESTS)
    qt_add_executable(HuayanRuntimeQmlShellSmoke
        tests/tst_qml_shell_construction.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeQmlShellSmoke PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
        Qt6::QuickDialogs2
        Qt6::Network
        Qt6::Sql
        HuayanShared
    )
    target_compile_features(HuayanRuntimeQmlShellSmoke PRIVATE cxx_std_20)
    set_target_properties(HuayanRuntimeQmlShellSmoke PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-qml-shell-construction
             COMMAND HuayanRuntimeQmlShellSmoke)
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
    TARGET HuayanRuntime
    QML_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/templates"
        "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
)
