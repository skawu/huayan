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

# 测试专用 offscreen 平台插件路径（offscreen 环境整改，独立工程质量改动）：直接复用 Qt SDK
# 的 platforms 目录，不手工复制 qoffscreen DLL，也不将其加入正式产品安装包。测试源码据此
# qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", ...) 让 Qt 在 SDK 中找到 qoffscreend.dll。
get_filename_component(_huayan_qt_prefix "${Qt6_DIR}/../../.." ABSOLUTE)
add_compile_definitions(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR="${_huayan_qt_prefix}/plugins/platforms")

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

qt_add_executable(HuayanDesigner
    src/main.cpp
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
    # #1222：canonical 持久化依赖 —— #2684 唯一物理提交原语 + #960 legacy 迁移转换器
    ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
    ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.cpp
    ../../services/hy-service-engineering-asset/src/AssetServiceImpl.h
    ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    ../../resources.qrc
    qml/shell/designer_shell.qrc
    app_icon.rc
)

target_include_directories(HuayanDesigner
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        # #1222：LegacyProjectConverter（#960）经 RapidJSON DOM 解析 legacy 输入
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
)

set_target_properties(HuayanDesigner PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_compile_definitions(HuayanDesigner PRIVATE
    HUAYAN_PRODUCT_VERSION=\"${HUAYAN_PRODUCT_VERSION}\")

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
    # #1020：Designer tag 后端经 canonical store + TagServiceAdapter(src/common)
    hy_tagstore
)

install(TARGETS HuayanDesigner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# ── HuayanPrototypeReview 原型审核入口 ──
option(HUAYAN_PROTOTYPE_REVIEW "Build prototype review entry" ON)
if(HUAYAN_PROTOTYPE_REVIEW)
    # TD-05 / #2717（裁定 D4=b）：原型评审资源与**产品资源**分离。
    # 本目标仍需要产品 QML 依赖（HyPrototypeReviewApp.qml 导入 ../components 与 runtime/qml/app），
    # 因此同时链接产品 resources.qrc 与**原型专用** qml/prototype_review.qrc；
    # 产品二进制（HuayanDesigner/HuayanRuntime）不再包含该 non-production 面。
    qt_add_executable(HuayanPrototypeReview
        src/prototype_review_main.cpp
        ../../resources.qrc
        qml/prototype_review.qrc
        app_icon.rc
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
    # #2825 ②：版本唯一权威（构建期 HUAYAN_PRODUCT_VERSION），与 HuayanDesigner/HuayanRuntime 一致，
    # 不得在该入口内硬编码版本字面量。
    target_compile_definitions(HuayanPrototypeReview
        PRIVATE
        HUAYAN_PRODUCT_VERSION=\"${HUAYAN_PRODUCT_VERSION}\")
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

    # 4b) #1177/#2991 第二阶段：23 页全路由机械走查（IA 归属 + 死链 + 上下文保持）。
    add_executable(HuayanDesignerShellPageMatrix
        "${_ds_test_src}/shell_page_matrix_main.cpp"
        "${_ds_test_src}/testprojectcontroller.h"
        ../../resources.qrc
        qml/shell/designer_shell.qrc
    )
    target_link_libraries(HuayanDesignerShellPageMatrix PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
    )
    add_test(NAME Designer.Shell.PageMatrix
        COMMAND HuayanDesignerShellPageMatrix
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.PageMatrix PROPERTIES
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

    # 5b) #1177/#2991 闭环真实运行证据：加载生产壳 → 建工程 → 加图元+绑定 → 保存 → 重开 → 断言恢复。
    #     对应 develop AGENTS.md(2026-10-26)「保存→完全退出→重启/重开核对」验收证据（非单测/编译冒充运行）。
    add_executable(HuayanDesignerClosedLoop
        "${_ds_test_src}/closed_loop_main.cpp"
        ../../resources.qrc
        qml/shell/designer_shell.qrc
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerClosedLoop PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerClosedLoop PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerClosedLoop PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.ClosedLoop
        COMMAND HuayanDesignerClosedLoop
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.ClosedLoop PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177：真实页面行为探针——为注册表 maturity: real 的每页提供「运行时读写
    # 工程事实」证据（一致性门禁要求 real 集合 == 探针集合，声明与证明必须同步）。
    add_executable(HuayanDesignerRealPageBehavior
        "${_ds_test_src}/real_page_behavior_main.cpp"
        ../../resources.qrc
        qml/shell/designer_shell.qrc
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerRealPageBehavior PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerRealPageBehavior PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerRealPageBehavior PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.RealPageBehavior
        COMMAND HuayanDesignerRealPageBehavior
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.RealPageBehavior PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 P0-B：真实工程路径验证——经真实 ProjectDocumentController 加载现存 canonical .hy，
    # 断言 P11 画布按真实画面身份显示/编辑/保存/恢复 6 个实际画面对象（几何/属性/Binding），
    # 并验证保存→重开往返保持。不依赖测试替身或硬编码演示数据。
    add_executable(HuayanDesignerRealPumpStation
        tests/qml/real_pump_station_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerRealPumpStation PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerRealPumpStation PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerRealPumpStation PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerRealPumpStation PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.RealPumpStation
        COMMAND HuayanDesignerRealPumpStation
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.RealPumpStation PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 ENG-P0：P15 Binding 完整生命周期（新增/修改/解除/双对象/稳定id）经真实画布保存→重开验证。
    # 失败反例：修复前 P15 用户绑定仅存于 shell.objectBindings，保存不落盘 canonical，重开即丢。
    add_executable(HuayanDesignerBindingLifecycle
        tests/qml/binding_lifecycle_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerBindingLifecycle PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerBindingLifecycle PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerBindingLifecycle PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerBindingLifecycle PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.BindingLifecycle
        COMMAND HuayanDesignerBindingLifecycle
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.BindingLifecycle PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 PR#3077：右侧检查器真实可操作验证（控件级真实路径）。打开用户副本（安全）→ P11 真实选中图元
    # → 经右栏真实 TextField/SpinBox/绑定面板输入新标题/位置/尺寸/Tag 绑定 → 保存 → 完全销毁后重开同一
    # 用户工程 → 检查实际图元与绑定一致；安装样例 SHA 不变。不调用内部 applyInspectorEdit/bindTagToSelectedObject。
    add_executable(HuayanDesignerInspectorEdit
        tests/qml/inspector_edit_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerInspectorEdit PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerInspectorEdit PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerInspectorEdit PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerInspectorEdit PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.InspectorEdit
        COMMAND HuayanDesignerInspectorEdit
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.InspectorEdit PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 缺陷回归：画布「再制（Ctrl+D）」在删除图元后不得生成重复 objectId。
    # 修复前按数组长度生成 "wN"，删除图元使长度缩小后会与现存 wN 碰撞，破坏
    # objectId 唯一性（选中与逐对象 Binding 存储依赖此契约）。修复后走单调唯一 id 生成器。
    add_executable(HuayanDesignerDuplicateId
        tests/qml/duplicate_id_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerDuplicateId PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerDuplicateId PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerDuplicateId PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerDuplicateId PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.DuplicateId
        COMMAND HuayanDesignerDuplicateId
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.DuplicateId PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 矩阵「画布放置（P12→P11）」行 headless 反例：资产库落位 → 保存 → 整进程退出 →
    # 重开核对，验证放置图元与几何持久化（同时覆盖 nextUniqueWidgetId 修复的集成路径）。
    add_executable(HuayanDesignerPlacementRoundtrip
        tests/qml/placement_roundtrip_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerPlacementRoundtrip PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerPlacementRoundtrip PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerPlacementRoundtrip PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerPlacementRoundtrip PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.PlacementRoundtrip
        COMMAND HuayanDesignerPlacementRoundtrip
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.PlacementRoundtrip PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 PR#3077 复审整改：Inspector / P15 Binding 真实合成输入事件验证（SYNTHETIC-INPUT 等级）。
    # 与 InspectorEdit（METHOD-LEVEL：setProperty+emitSignal）互补，改用 forceActiveFocus + QTest 键鼠
    # 合成事件驱动真实 TextField / 「添加绑定」按钮；并加错误输入负例。NOT VERIFIED：真实可见 GUI / 人工体验。
    add_executable(HuayanDesignerInspectorSyntheticInput
        tests/qml/inspector_synthetic_input_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
        ${CMAKE_SOURCE_DIR}/resources.qrc
        ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
    )
    target_include_directories(HuayanDesignerInspectorSyntheticInput PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerInspectorSyntheticInput PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
        Qt6::QuickControls2
        Qt6::QuickLayouts
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerInspectorSyntheticInput PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerInspectorSyntheticInput PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.InspectorSyntheticInput
        COMMAND HuayanDesignerInspectorSyntheticInput
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.InspectorSyntheticInput PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 P0-B 数据安全：真实工程「保存 → 全新实例重新打开」字段级保真验证（跨进程等价）。
    # 直接用真实 ProjectDocumentController（GUI 同一持久化 Authority），两个独立实例模拟退出后重启，
    # 证明 canonical 元数据（描述/创建/更新时间）不被清零、item/page 级未知字段不丢失、
    # 6 对象 ID/几何/属性/Binding 保持、修订链推进、未修改 slot 不丢弃。
    add_executable(HuayanDesignerSaveRestore
        tests/qml/save_restore_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerSaveRestore PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerSaveRestore PRIVATE
        Qt6::Core
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerSaveRestore PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerSaveRestore PRIVATE cxx_std_20)
    add_test(NAME Designer.Shell.SaveRestore
        COMMAND HuayanDesignerSaveRestore
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.SaveRestore PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 / #3073：独立 OS 进程保存—退出—重启—恢复验证。两个单独进程分别 save/load，
    # 共享磁盘 .hy，专门捕获「同进程内存态掩盖跨进程磁盘往返」的假 PASS。
    add_executable(HuayanDesignerCrossProcess
        tests/qml/crossprocess_verify_main.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerCrossProcess PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerCrossProcess PRIVATE
        Qt6::Core
        Qt6::Test
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_definitions(HuayanDesignerCrossProcess PRIVATE
        HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
    target_compile_features(HuayanDesignerCrossProcess PRIVATE cxx_std_20)
    # 单测试：由主进程以 QTemporaryDir 派生两个独立 OS 子进程（save→退出→load），
    # 共享唯一临时 .hy，杜绝 build 目录固定路径残留导致的假 PASS。负例一并自包含验证。
    add_test(NAME Designer.Shell.CrossProcess
        COMMAND HuayanDesignerCrossProcess
        WORKING_DIRECTORY "${_ds_test_src}")
    set_tests_properties(Designer.Shell.CrossProcess PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # #1177 P0-B 任务一/二/三阻断项：工程切换与失败回滚 / 新建工程真实可编辑性 / 画布→canonical 完整保真。
    # 均使用真实 ProjectDocumentController + 真实 DesignerCanvasPanel 的 load/save 函数（非仅 C++ Controller）。
    set(_tests ProjectSession:project_session_main NewProject:new_project_main CanvasFidelity:canvas_fidelity_main InspectorStaleSelection:inspector_stale_selection_main)
    foreach(_e ${_tests})
        string(REPLACE ":" ";" _pair "${_e}")
        list(GET _pair 0 _t)
        list(GET _pair 1 _src)
        add_executable(HuayanDesigner${_t}
            tests/qml/${_src}.cpp
            src/projectdocumentcontroller.cpp
            src/projectdocumentcontroller.h
            ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
            ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
            ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
            ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
            ${CMAKE_SOURCE_DIR}/resources.qrc
            ${CMAKE_CURRENT_SOURCE_DIR}/qml/shell/designer_shell.qrc
        )
        target_include_directories(HuayanDesigner${_t} PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/qml
            ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
            ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
            ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
            ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
            ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
            ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
            ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
            ${CMAKE_BINARY_DIR}/src/common
            ${CMAKE_BINARY_DIR}
        )
        target_link_libraries(HuayanDesigner${_t} PRIVATE
            Qt6::Core
            Qt6::Quick
            Qt6::Qml
            Qt6::QuickControls2
            Qt6::QuickLayouts
            Qt6::Test
            HuayanShared
            hy_application hy_domain hy_infrastructure hy_foundation
        )
        target_compile_definitions(HuayanDesigner${_t} PRIVATE
            HUAYAN_SOURCE_ROOT="${CMAKE_SOURCE_DIR}")
        target_compile_features(HuayanDesigner${_t} PRIVATE cxx_std_20)
        add_test(NAME Designer.Shell.${_t}
            COMMAND HuayanDesigner${_t}
            WORKING_DIRECTORY "${_ds_test_src}")
        set_tests_properties(Designer.Shell.${_t} PROPERTIES
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endforeach()

    # 6) #1222 TD-05：canonical 持久化三态 / recovery-required 状态契约。
    #    验证 HR-02 blocker 1/2 与 HR-06 八态在 Designer 边界不被压平。
    add_executable(HuayanDesignerPersistenceState
        tests/tst_persistence_state.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerPersistenceState PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        # controller 依赖旧 Qt 兼容层（core/project/*、core/metadata/*）
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        # 旧 Qt 兼容层的生成导出头（HuayanShared 的 generate_export_header 产物）
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerPersistenceState PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerPersistenceState PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.StateContract
        COMMAND HuayanDesignerPersistenceState)
    set_tests_properties(Designer.Persistence.StateContract PROPERTIES TIMEOUT 60)

    # 6b) #3073 / #1177 ENG-P0：C++ 合并器字段保真反例（enabled=false、非空 transform、
    #     数值回退值、稳定 id、未知扩展字段）在「目标已存在 → 基线合并 + foldItem」路径下不得丢失。
    add_executable(HuayanDesignerBindingMergeFidelity
        tests/tst_binding_merge_fidelity.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerBindingMergeFidelity PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerBindingMergeFidelity PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerBindingMergeFidelity PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.BindingMergeFidelity
        COMMAND HuayanDesignerBindingMergeFidelity)
    set_tests_properties(Designer.Persistence.BindingMergeFidelity PROPERTIES TIMEOUT 60)

    # 7) #1222 R7：17 项 mandatory regression matrix 的可执行证据
    #    （矩阵 7/8/9/10/12：提交失败保 SHA、原子替换、无孤儿 temp、
    #     迁移不覆盖源、round-trip 一致）。
    add_executable(HuayanDesignerMatrixEvidence
        tests/tst_matrix_evidence.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerMatrixEvidence PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerMatrixEvidence PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerMatrixEvidence PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.MatrixEvidence
        COMMAND HuayanDesignerMatrixEvidence)
    set_tests_properties(Designer.Persistence.MatrixEvidence PROPERTIES TIMEOUT 60)

    # 8) #1222 Round-3 production-flow 证据（Owner review 5185695230）
    add_executable(HuayanDesignerProductionFlow
        tests/tst_production_flow.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerProductionFlow PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerProductionFlow PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerProductionFlow PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.ProductionFlow
        COMMAND HuayanDesignerProductionFlow)
    set_tests_properties(Designer.Persistence.ProductionFlow PROPERTIES TIMEOUT 60)

    # #1177 ENG-P0：Designer 加载「参考泵」canonical 样例保真回归（Designer 专属入口）。
    add_executable(HuayanDesignerPumpSample
        tests/tst_pump_sample_fidelity.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerPumpSample PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerPumpSample PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerPumpSample PRIVATE cxx_std_20)
    target_compile_definitions(HuayanDesignerPumpSample PRIVATE
        HUAYAN_DESIGNER_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME Designer.Persistence.PumpSample
        COMMAND HuayanDesignerPumpSample)
    set_tests_properties(Designer.Persistence.PumpSample PROPERTIES TIMEOUT 60)

    # #1177 P19：Designer 工程校验分级规则回归（纯 C++ 投影层，离线快跑）。
    add_executable(HuayanDesignerValidation
        tests/tst_designer_validation.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerValidation PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerValidation PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerValidation PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.Validation
        COMMAND HuayanDesignerValidation)
    set_tests_properties(Designer.Persistence.Validation PROPERTIES TIMEOUT 60)

    # #1177 新建点位垂直切片：applyUiProjectionPatch 须将 UI 携带的 tags 收敛进编辑文档
    # （Designer-owned 单一权威，不另建事实源）；UI 未携带 tags 时保持权威原值。纯 C++ 单元。
    add_executable(HuayanDesignerTagsConvergence
        tests/tst_designer_tags_convergence.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerTagsConvergence PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerTagsConvergence PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerTagsConvergence PRIVATE cxx_std_20)
    add_test(NAME Designer.Persistence.TagsConvergence
        COMMAND HuayanDesignerTagsConvergence)
    set_tests_properties(Designer.Persistence.TagsConvergence PROPERTIES TIMEOUT 60)

    # 9) #1222 Round-5 生产级会话污染回归（Owner review 5193175002 P0-A/P0-B/P0-C）
    #    加载**真实** HyDesignerWindow.qml，走真实 JS/QML 会话路径，
    #    覆盖 open A -> New B、open A -> open B、ordinary vs migration 等价。
    add_executable(HuayanDesignerSessionContamination
        tests/tst_session_contamination.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerSessionContamination PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerSessionContamination PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerSessionContamination PRIVATE cxx_std_20)
    target_compile_definitions(HuayanDesignerSessionContamination PRIVATE
        DS_DESIGNER_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml/app"
        DS_DESIGNER_TESTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml/app"
    )
    add_test(NAME Designer.Persistence.SessionContamination
        COMMAND HuayanDesignerSessionContamination)
    set_tests_properties(Designer.Persistence.SessionContamination PROPERTIES
        TIMEOUT 90
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # 10) #2717 TD-05：单一生产壳 Authority 分类 + 文档会话/仓库生命周期 + 乐观锁不被 ordinary 调用重置。
    #     （只读断言：不改产品行为；不做任何"重建 repository"的虚构修复。）
    add_executable(HuayanDesignerShellAuthoritySession
        tests/tst_shell_authority_session.cpp
        src/projectdocumentcontroller.cpp
        src/projectdocumentcontroller.h
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
        ../../services/hy-service-engineering-project/src/LegacyProjectConverter.cpp
        ../../src/infrastructure/src/storage/PhysicalFileCommit.cpp
        ../../services/hy-service-engineering-asset/src/AssetRepository.cpp
    )
    target_include_directories(HuayanDesignerShellAuthoritySession PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/common
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-asset/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
        ${CMAKE_CURRENT_BINARY_DIR}
        ${CMAKE_BINARY_DIR}/src/common
        ${CMAKE_BINARY_DIR}
    )
    target_link_libraries(HuayanDesignerShellAuthoritySession PRIVATE
        Qt6::Core Qt6::Quick Qt6::Qml
        HuayanShared
        hy_application hy_domain hy_infrastructure hy_foundation
    )
    target_compile_features(HuayanDesignerShellAuthoritySession PRIVATE cxx_std_20)
    target_compile_definitions(HuayanDesignerShellAuthoritySession PRIVATE
        HUAYAN_REPO_ROOT="${CMAKE_SOURCE_DIR}"
    )
    add_test(NAME Designer.Shell.AuthoritySession
        COMMAND HuayanDesignerShellAuthoritySession)
    set_tests_properties(Designer.Shell.AuthoritySession PROPERTIES TIMEOUT 60)
endif()
