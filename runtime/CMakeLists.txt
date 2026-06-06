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

# ── Try system-installed paho-mqtt first ────────────────────────
find_package(PahoMqttCpp QUIET)
find_package(PahoMqttC QUIET)

if(PahoMqttCpp_FOUND AND PahoMqttC_FOUND)
    message(STATUS "Dashboard: using system paho-mqtt")
    set(PAHO_CPP_TARGET PahoMqttCpp::paho-mqttpp3)
else()
    message(STATUS "Dashboard: using local paho-mqtt from /tmp/paho-build")
    include(FetchContent)

    # paho-mqtt-c (C library) — only populate, don't build yet.
    # paho-mqtt-cpp will build it via add_subdirectory(externals/paho.mqtt.c).
    FetchContent_Declare(paho-mqtt-c
        URL file:///tmp/paho-c.tar.gz
    )
    FetchContent_GetProperties(paho-mqtt-c)
    if(NOT paho-mqtt-c_POPULATED)
        FetchContent_Populate(paho-mqtt-c)
    endif()

    # paho-mqtt-cpp (C++ wrapper) — use pre-downloaded tarball.
    FetchContent_Declare(paho-mqtt-cpp
        URL file:///tmp/paho-cpp.tar.gz
    )
    FetchContent_GetProperties(paho-mqtt-cpp)
    if(NOT paho-mqtt-cpp_POPULATED)
        FetchContent_Populate(paho-mqtt-cpp)
    endif()

    # Symlink C library into C++ externals
    execute_process(
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            ${paho-mqtt-c_SOURCE_DIR}
            ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
        RESULT_VARIABLE symlink_result
    )
    if(NOT symlink_result EQUAL 0)
        execute_process(
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${paho-mqtt-c_SOURCE_DIR}
                ${paho-mqtt-cpp_SOURCE_DIR}/externals/paho.mqtt.c
        )
    endif()

    set(PAHO_WITH_MQTT_C ON CACHE BOOL "" FORCE)
    set(PAHO_WITH_SSL OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(PAHO_ENABLE_TESTING OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_DOCUMENTATION OFF CACHE BOOL "" FORCE)
    set(PAHO_BUILD_DEB_PACKAGE OFF CACHE BOOL "" FORCE)
    add_subdirectory(${paho-mqtt-cpp_SOURCE_DIR} ${paho-mqtt-cpp_BINARY_DIR})

    set(PAHO_CPP_TARGET paho-mqttpp3-static)
endif()

qt_add_executable(SCADARuntime
    src/main.cpp
    ../resources.qrc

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
    HuayanShared
    ${PAHO_CPP_TARGET}
)

target_compile_features(SCADARuntime PRIVATE cxx_std_20)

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
