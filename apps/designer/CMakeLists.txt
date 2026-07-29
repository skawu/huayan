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

# ── AT-01: Designer Alpha 设计系统 QML 状态矩阵测试与证据 ──
# 注册允许的最小集成修改：仅新增独立测试目标，不改动现有 Designer 构建链路。
if(HUAYAN_BUILD_TESTS)
    find_package(Qt6 6.8 REQUIRED COMPONENTS QuickTest)

    set(_ds_test_src "${CMAKE_CURRENT_SOURCE_DIR}/tests/qml")
    set(_ds_module_src "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml/Huayan/DesignSystem")

    # 1) QML 状态矩阵测试（QtQuickTest）：驱动真实事件与公共属性验证各控件状态。
    add_executable(HuayanDesignerStateMatrix
        "${_ds_test_src}/tst_controls_main.cpp"
        "${_ds_test_src}/designsystem.qrc"
    )
    target_link_libraries(HuayanDesignerStateMatrix PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml Qt6::QuickTest
    )
    target_compile_definitions(HuayanDesignerStateMatrix PRIVATE
        DS_DESIGN_SYSTEM_SRC="${_ds_module_src}"
    )
    add_test(NAME Designer.DesignSystem.StateMatrix
        COMMAND HuayanDesignerStateMatrix
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.DesignSystem.StateMatrix PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 2) 模块/导入链路与样式散值检查（C++）：校验 qrc 导入解析与控件无样式散值。
    add_executable(HuayanDesignerModuleCheck
        "${_ds_test_src}/tst_designsystem_module.cpp"
        "${_ds_test_src}/designsystem.qrc"
    )
    target_link_libraries(HuayanDesignerModuleCheck PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml Qt6::Test
    )
    target_compile_definitions(HuayanDesignerModuleCheck PRIVATE
        DS_DESIGN_SYSTEM_DIR="${_ds_module_src}"
    )
    add_test(NAME Designer.DesignSystem.ModuleCheck
        COMMAND HuayanDesignerModuleCheck
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.DesignSystem.ModuleCheck PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 3) 1920x1080 状态矩阵证据渲染（offscreen 截图，仅用于验收）。
    add_executable(HuayanDesignerStateMatrixEvidence
        "${_ds_test_src}/evidence_main.cpp"
        "${_ds_test_src}/designsystem.qrc"
    )
    target_link_libraries(HuayanDesignerStateMatrixEvidence PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
    )
    target_compile_definitions(HuayanDesignerStateMatrixEvidence PRIVATE
        DS_TEST_QML_DIR="${_ds_test_src}"
        DS_DESIGN_SYSTEM_SRC="${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
    )
    add_test(NAME Designer.DesignSystem.Evidence
        COMMAND HuayanDesignerStateMatrixEvidence
                "$<TARGET_FILE_DIR:HuayanDesignerStateMatrixEvidence>/design-system-state-matrix.png"
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.DesignSystem.Evidence PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()
