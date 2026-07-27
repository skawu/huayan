cmake_minimum_required(VERSION 3.16)
project(HuayanDesigner LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Quick
    QuickControls2
    QuickTemplates2
    QuickLayouts
    QuickDialogs2
    Network
)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(HuayanDesigner
    src/designer_entry.cpp
    src/projectdocumentcontroller.cpp
    src/projectdocumentcontroller.h
    src/editor/DeviceModelEditorController.cpp
    src/editor/DeviceModelEditorController.h
    src/canvas/CanvasController.cpp
    src/canvas/CanvasController.h
    src/online/MqttConnectionManager.cpp
    src/online/MqttConnectionManager.h
    src/online/OnlineConfigManager.cpp
    src/online/OnlineConfigManager.h
    # 嵌入工程服务（离线模式：直接编译进 Designer 二进制）
    ../../services/hy-service-engineering-project/src/ProjectServiceImpl.cpp
    ../../services/hy-service-engineering-project/src/ProjectServiceImpl.h
    ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.h
    ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    ../../resources.qrc
)

target_include_directories(HuayanDesigner
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
)

set_target_properties(HuayanDesigner PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_link_libraries(HuayanDesigner PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickTemplates2
    Qt6::QuickLayouts
    Qt6::QuickDialogs2
    Qt6::Network
    HuayanShared
    huayan_iec61499_model
)

install(TARGETS HuayanDesigner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# ── HuayanPrototypeReview 原型审核入口 ──
option(HUAYAN_PROTOTYPE_REVIEW "Build prototype review entry" ON)
if(HUAYAN_PROTOTYPE_REVIEW)
    qt_add_executable(HuayanPrototypeReview
        src/prototype_review_main.cpp
        ../../resources.qrc
    )
    target_include_directories(HuayanPrototypeReview
        PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    )
    target_link_libraries(HuayanPrototypeReview PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
    )
    set_target_properties(HuayanPrototypeReview PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    install(TARGETS HuayanPrototypeReview
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION .
    )
endif()

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

qt_generate_deploy_script(
    TARGET HuayanDesigner
    OUTPUT_SCRIPT huayan_designer_deploy_script
    CONTENT "
set(_huayan_deploy_tool_options \"\")
if(__QT_DEPLOY_SYSTEM_NAME STREQUAL \"Windows\")
    list(APPEND _huayan_deploy_tool_options
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/qml]]
        --qmldir [[${CMAKE_CURRENT_SOURCE_DIR}/../common/qml]]
    )
endif()

qt_deploy_runtime_dependencies(
    EXECUTABLE $<TARGET_FILE:HuayanDesigner>
    PLUGINS_DIR .
    QML_DIR qml
    GENERATE_QT_CONF
    DEPLOY_TOOL_OPTIONS \${_huayan_deploy_tool_options}
)

qt_deploy_qml_imports(
    TARGET HuayanDesigner
    QML_DIR qml
    PLUGINS_DIR .
)
"
)
install(SCRIPT ${huayan_designer_deploy_script})
