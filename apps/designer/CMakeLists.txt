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
    src/asset/DesignerAssetModel.cpp
    src/asset/DesignerAssetModel.h
    # 嵌入工程服务（离线模式：直接编译进 Designer 二进制）
    ../../services/hy-service-engineering-project/src/ProjectServiceImpl.cpp
    ../../services/hy-service-engineering-project/src/ProjectServiceImpl.h
    ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.h
    ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    ../../resources.qrc
    qml/shell/designer_shell.qrc
    qml/assets/assets.qrc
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
    hy_application
    hy_infrastructure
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

# Official Qt 6 deploy: copies the Qt runtime, plugins and QML imports into the
# install tree via windeployqt / macdeployqt. Implemented in cmake/package/QtDeploy.cmake.
huayan_deploy_qt_app(
    TARGET HuayanDesigner
    QML_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
)

# 注：Qt 运行时 / QML imports 部署与 install(SCRIPT) 已由上方 huayan_deploy_qt_app
# 统一完成（cmake/package/QtDeploy.cmake），此处不再重复，避免双部署与
# 引用未定义变量 huayan_designer_deploy_script 导致配置期报错。迁移自 #1117。

# ── AT-01 / AT-02: Designer QML 状态、应用壳与路由契约测试 ──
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

    # 4) AT-02 应用壳契约：7 工作区、P01-P23 路由和工作区上下文恢复。
    add_executable(HuayanDesignerShellContract
        "${_ds_test_src}/tst_shell_contract.cpp"
        ../../resources.qrc
        qml/shell/designer_shell.qrc
    )
    target_link_libraries(HuayanDesignerShellContract PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
    )
    add_test(NAME Designer.Shell.RouteContract
        COMMAND HuayanDesignerShellContract
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.RouteContract PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 5) AT-02 1920x1080 应用壳截图证据。
    add_executable(HuayanDesignerShellEvidence
        "${_ds_test_src}/shell_evidence_main.cpp"
        ../../resources.qrc
        qml/shell/designer_shell.qrc
    )
    target_link_libraries(HuayanDesignerShellEvidence PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
    )
    add_test(NAME Designer.Shell.Evidence
        COMMAND HuayanDesignerShellEvidence
                "$<TARGET_FILE_DIR:HuayanDesignerShellEvidence>/designer-at02-shell-1920x1080.png"
        WORKING_DIRECTORY "${_ds_test_src}")
    # 记录当前 git Head 供视觉证据 manifest 溯源（配置期读取，失败则留空）。
    find_package(Git QUIET)
    if(NOT GIT_EXECUTABLE)
        set(GIT_EXECUTABLE "git")
    endif()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE _at02_evidence_head
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(NOT _at02_evidence_head)
        set(_at02_evidence_head "unknown")
    endif()
    set_tests_properties(Designer.Shell.Evidence PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AT02_EVIDENCE_HEAD=${_at02_evidence_head}")

    # ── AT-03: 资产加载与状态体系 QML 测试 + 视觉证据 ──
    set(_at03_test_src "${CMAKE_CURRENT_SOURCE_DIR}/tests/qml")

    # QML 原语与状态矩阵（QtQuickTest）
    # 注册并使用真实 DesignerAssetModel + QRC AssetPackageSource + DesignerAssets 单例。
    add_executable(HuayanDesignerAt03AssetsTest
        "${_at03_test_src}/tst_at03_assets.cpp"
        "${_at03_test_src}/at03_assets.qrc"
        qml/assets/assets.qrc
        src/asset/DesignerAssetModel.cpp
        src/asset/DesignerAssetModel.h
        ../../resources.qrc
    )
    target_include_directories(HuayanDesignerAt03AssetsTest PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
    )
    target_link_libraries(HuayanDesignerAt03AssetsTest PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml Qt6::QuickTest
        hy_application
        hy_infrastructure
    )
    add_test(NAME Designer.Assets.At03Primitives
        COMMAND HuayanDesignerAt03AssetsTest
        WORKING_DIRECTORY "${_at03_test_src}")
    set_tests_properties(Designer.Assets.At03Primitives PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 视觉证据：6 张截图（offscreen 渲染，仅验收用）
    add_executable(HuayanDesignerAt03Evidence
        "${_at03_test_src}/at03_evidence_main.cpp"
        qml/assets/assets.qrc
        src/asset/DesignerAssetModel.cpp
        src/asset/DesignerAssetModel.h
        ../../resources.qrc
    )
    target_include_directories(HuayanDesignerAt03Evidence PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
    )
    target_link_libraries(HuayanDesignerAt03Evidence PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        hy_application
        hy_infrastructure
    )
    add_test(NAME Designer.Assets.At03Evidence
        COMMAND HuayanDesignerAt03Evidence
                "${_at03_test_src}/baselines/at03"
        WORKING_DIRECTORY "${_at03_test_src}")
    # 记录当前 git Head 供视觉证据 manifest 溯源（配置期读取，失败则留空）。
    find_package(Git QUIET)
    if(NOT GIT_EXECUTABLE)
        set(GIT_EXECUTABLE "git")
    endif()
    execute_process(
        COMMAND "${GIT_EXECUTABLE}" rev-parse HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE _at03_evidence_head
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
    if(NOT _at03_evidence_head)
        set(_at03_evidence_head "unknown")
    endif()
    set_tests_properties(Designer.Assets.At03Evidence PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AT03_EVIDENCE_HEAD=${_at03_evidence_head}")
endif()
