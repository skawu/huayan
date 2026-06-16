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

    # IEC61499: runtime block engine (V0.2.3.0)
    src/core/iec61499/IEC61499RuntimeManager.h
    src/core/iec61499/IEC61499RuntimeManager.cpp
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
    ${PAHO_CPP_TARGET}
)

target_compile_features(HuayanRuntime PRIVATE cxx_std_20)

install(TARGETS HuayanRuntime
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../../shared/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

qt_generate_deploy_script(
    TARGET HuayanRuntime
    OUTPUT_SCRIPT huayan_runtime_deploy_script
    CONTENT "
set(_huayan_deploy_tool_options "")
if(__QT_DEPLOY_SYSTEM_NAME STREQUAL "Windows")
    list(APPEND _huayan_deploy_tool_options
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/qml]]
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/templates]]
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/../../shared/qml]]
    )
endif()

qt_deploy_runtime_dependencies(
    EXECUTABLE $<TARGET_FILE:HuayanRuntime>
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS \${_huayan_deploy_tool_options}
)

qt_deploy_qml_imports(
    TARGET HuayanRuntime
    QML_DIR qml
    PLUGINS_DIR .
)
"
)
install(SCRIPT ${huayan_runtime_deploy_script})
