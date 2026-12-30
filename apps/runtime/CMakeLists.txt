cmake_minimum_required(VERSION 3.22)
project(HuayanRuntime LANGUAGES CXX)

if(DEFINED ENV{QTDIR})
    set(CMAKE_PREFIX_PATH "$ENV{QTDIR}")
endif()

include(GNUInstallDirs)

find_package(Qt6 6.12 REQUIRED COMPONENTS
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
# #1187: the Runtime no longer links a MQTT protocol client.  The session is
# owned by the approved adapter boundary (`src/adapters/mqtt-bridge`, which
# links paho.mqtt.**c**).  Runtime consumes only the Qt-free
# `IRuntimeMessagingPort` from hy_messaging.

qt_add_executable(HuayanRuntime
    src/main.cpp
    ../../resources.qrc

    # V0.2 Runtime Qt bridge: standard C++ core -> Qt/QML UI adapter
    src/bridge/HyRuntimeBridge.h
    src/bridge/HyRuntimeBridge.cpp

    # Dashboard: real-time data bridge (V0.5.1.0; protocol-free since #1187)
    src/dashboard/MqttDataBridge.h
    src/dashboard/MqttDataBridge.cpp

    # Control: device action executor (V0.5.2.0)
    src/control/ActionExecutor.h
    src/control/ActionExecutor.cpp

    # Alarm: alarm rule engine and manager (V0.5.2.0)
    src/alarm/AlarmRule.h
    src/alarm/AlarmManager.h
    src/alarm/AlarmManager.cpp
    # #2836 片2：告警模型适配器（核心域 domain::runtime ↔ Qt/UI 面 runtime::alarm）
    src/alarm/AlarmModelAdapter.h
    src/alarm/AlarmModelAdapter.cpp

    # #983：Runtime 唯一 canonical 工程加载链（加载/分类 + derived Qt 视图）
    src/project/runtimecanonicalload.h
    src/project/runtimecanonicalload.cpp
    src/project/runtimeprojectview.h
    src/project/runtimeprojectview.cpp
    # #1177 阶段②：QML「打开工程」摄取薄壳（复用 #983 唯一 canonical 加载链）
    src/project/runtimeprojectloader.h
    src/project/runtimeprojectloader.cpp

    # P0-E3：正式目录包（--package-dir）的 Runtime 侧接纳消费者（经原生 #2966 admit）。
    src/project/AdmittedPackageRuntime.h
    src/project/AdmittedPackageRuntime.cpp

    # #2917 S0 Trial Bundle：监测引擎 + QML 桥接（header-only 引擎 + 桥接 cpp）
    src/project/S0TrialBundleQmlBridge.h
    src/project/S0TrialBundleQmlBridge.cpp

    # #983：canonical codec 的唯一所有者（canonical read seam）。与 Designer 相同
    # 的离线内嵌方式：直接编入二进制，不新增第二个 reader/serializer。
    ../../services/hy-service-engineering-project/src/ProjectRepository.cpp

    # Core: IEC 61499 device-model runtime manager (#2712).
    # The implementation existed in src/core/iec61499/ and is instantiated by
    # src/main.cpp but was never registered in the Runtime source set, which left
    # exactly three unresolved IEC61499RuntimeManager symbols at link time.
    src/core/iec61499/IEC61499RuntimeManager.h
    src/core/iec61499/IEC61499RuntimeManager.cpp

    # #2836 D89（最小真实接线）：趋势端口外观 + 运行监控端口实现（Trend→ITrendService）。
    src/trend/TrendServiceFacade.h
    ../../services/hy-service-runtime-monitor/src/MonitorRepository.cpp
    ../../services/hy-service-runtime-monitor/src/MonitorTrendService.cpp

    # #2836 D91-a=A：告警端口外观（acknowledgeAlarm 经端口）+ 端口适配器（包既有 AlarmService ⇒ 同源）。
    # 头文件即实现 ⇒ 交 AUTOMOC 处理 Q_OBJECT（AlarmServiceFacade）。
    src/alarm/AlarmServiceFacade.h
    src/alarm/LegacyAlarmPortAdapter.h

    # #1020 G3：legacy ITagService 反腐适配器已迁入 src/common/core/services
    # (TagServiceAdapter 现依赖 canonical 应用端口，被 Runtime 与 tests/unit 共用)。
)

target_include_directories(HuayanRuntime
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        # #2836 D89：运行监控端口实现（MonitorRepository / MonitorTrendService）头文件
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-runtime-monitor/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/runtime/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
)

set_target_properties(HuayanRuntime PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_compile_definitions(HuayanRuntime PRIVATE
    HUAYAN_PRODUCT_VERSION=\"${HUAYAN_PRODUCT_VERSION}\")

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
    HuayanI18n
    huayan_iec61499_model
    hy_common
    hy_project_model
    hy_messaging
    hy_adapters
    hy_tags
    hy_binding
    HuayanUiBridge
    # #983：canonical codec 依赖（与 Designer 相同集合）
    hy_application
    hy_domain
    hy_tagstore
    hy_infrastructure
    hy_foundation
    hy_infrastructure_storage
    # P0-E4：单一复用的原生包权威库（Admission + Integrity），不重复编译。
    hy_runtime_package_native
    # #1187 冻结边界（见本文件头部说明）：Runtime 只消费 Qt-free 的 IRuntimeMessagingPort，
    # **不**直接链接协议客户端目标；协议会话由 src/adapters 的适配器边界拥有并自行解析链接。
    # 注意：`tests/unit/test_mqtt_boundary.cpp` 的 contract_runtime_target_links_no_protocol_client
    # 会对本文件做文本断言（禁止出现协议客户端的解析函数名与大写客户端目标名），
    # 因此此处**不得**再写回此前那一行，也请勿在注释中写出该关键字。
)

target_compile_features(HuayanRuntime PRIVATE cxx_std_20)

install(TARGETS HuayanRuntime
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# B1 (P0-G): OpenSSL (release-authority EC verify) is dynamically linked; copy the DLL
# next to the runtime so the admission boundary can load it. The signing key is never shipped.
# Both the BUILD tree and the INSTALL tree must carry it: the D1 delivery package is
# assembled from install/bin, so a POST_BUILD-only copy leaves a non-startable exe.
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
    add_custom_command(TARGET HuayanRuntime POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                "$<TARGET_FILE_DIR:HuayanRuntime>/libcrypto-3-x64.dll"
        COMMENT "Copying OpenSSL libcrypto DLL next to HuayanRuntime")
    install(FILES "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
            DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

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

    # #1177 阶段② / AGENTS.md 硬规则：HyRuntimeStatusBar 数据来源诚实标记回归。
    # 纯 QML 组件（无 paho / 完整 shell 依赖），确定性实例化并断言徽标文本。
    qt_add_executable(HuayanRuntimeStatusBarTest
        tests/tst_runtime_statusbar.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeStatusBarTest PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
        HuayanShared
    )
    target_compile_features(HuayanRuntimeStatusBarTest PRIVATE cxx_std_20)
    set_target_properties(HuayanRuntimeStatusBarTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-statusbar-datasource
             COMMAND HuayanRuntimeStatusBarTest)

    # #1177 阶段② / AGENTS.md 硬规则：每控件 新鲜度/无数据 诚实显示回归。
    # 纯 QML 组件（无 paho / 完整 shell 依赖），确定性实例化 HyGauge/HyTrend 并断言
    # __qualityLabel 随 tagFreshness/tagQuality 正确切换（空值/陈旧不冒充实时 Good）。
    qt_add_executable(HuayanRuntimeWidgetFreshnessTest
        tests/tst_runtime_widget_freshness.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeWidgetFreshnessTest PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
        HuayanShared
    )
    target_compile_features(HuayanRuntimeWidgetFreshnessTest PRIVATE cxx_std_20)
    set_target_properties(HuayanRuntimeWidgetFreshnessTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-widget-freshness
             COMMAND HuayanRuntimeWidgetFreshnessTest)

    # #3102 / PR #3097：真实 Runtime QML 的连接设置按钮/受控 Dialog QTest。
    find_package(Qt6 6.12 REQUIRED COMPONENTS Test)
    qt_add_executable(HuayanRuntimeBrokerSettingsTest
        tests/tst_runtime_broker_settings.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeBrokerSettingsTest PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
        Qt6::QuickDialogs2
        Qt6::Test
    )
    target_compile_features(HuayanRuntimeBrokerSettingsTest PRIVATE cxx_std_20)
    set_target_properties(HuayanRuntimeBrokerSettingsTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-broker-settings
             COMMAND HuayanRuntimeBrokerSettingsTest)

    # #1177 阶段② / AGENTS.md 硬规则：受控动作按钮诚实标注（模拟执行/未接入真实设备）。
    # 纯 QML 组件（无 paho / 完整 shell 依赖），确定性实例化 HyButton 并断言
    # __actionLive / actionStateLabel 在未接入 vs 已接入两种情形正确切换。
    qt_add_executable(HuayanRuntimeActionButtonTest
        tests/tst_runtime_action_button.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeActionButtonTest PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
        HuayanShared
    )
    target_compile_features(HuayanRuntimeActionButtonTest PRIVATE cxx_std_20)
    set_target_properties(HuayanRuntimeActionButtonTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-action-button
             COMMAND HuayanRuntimeActionButtonTest)

    # #1177 / PR #3077：Runtime 绑定规约构造无头语义测试（QJSEngine，无需 GUI）。
    # 验证结构化绑定 transformExpression 穿过 buildBindingSpec 保留、sourcePath 保留，
    # 以及 convertBindingValue 宽松转换不静默产生 true/0/NaN。
    qt_add_executable(HuayanRuntimeBindingSpecTest
        tests/tst_runtime_binding_spec.cpp
        ../../resources.qrc
    )
    target_link_libraries(HuayanRuntimeBindingSpecTest PRIVATE
        Qt6::Core
        Qt6::Qml
    )
    target_compile_features(HuayanRuntimeBindingSpecTest PRIVATE cxx_std_20)
    target_compile_definitions(HuayanRuntimeBindingSpecTest PRIVATE
        HUAYAN_BINDING_SPEC_JS_FALLBACK="${CMAKE_CURRENT_SOURCE_DIR}/qml/app/BindingSpecBuilder.js"
    )
    set_target_properties(HuayanRuntimeBindingSpecTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-binding-spec COMMAND HuayanRuntimeBindingSpecTest)

    # #1177 / PR #3077：运行时场景端到端绑定验证（offscreen，从源树加载真实 HyRuntimeScene.qml）。
    # 直接驱动场景 registerBindings → applyBindingValue，验证 transformExpression 经 new Function
    # 求值后写入控件属性，且带 transform 的绑定跳过 C++ BindingEngine（场景侧 JS 求值，避免重复/竞态）。
    qt_add_executable(HuayanRuntimeSceneBindingTest
        tests/tst_runtime_scene_binding.cpp
    )
    target_link_libraries(HuayanRuntimeSceneBindingTest PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
    )
    target_compile_features(HuayanRuntimeSceneBindingTest PRIVATE cxx_std_20)
    target_compile_definitions(HuayanRuntimeSceneBindingTest PRIVATE
        HUAYAN_RUNTIME_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml/app"
    )
    set_target_properties(HuayanRuntimeSceneBindingTest PROPERTIES
        WIN32_EXECUTABLE FALSE
    )
    add_test(NAME runtime-scene-binding COMMAND HuayanRuntimeSceneBindingTest)
    # These QGuiApplication regressions exercise QML without a desktop session.
    # Apply offscreen only to the test processes, not the installed Runtime.
    set_tests_properties(runtime-statusbar-datasource runtime-widget-freshness
        runtime-action-button runtime-scene-binding PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

    # CLI rejection must occur before the runtime store is opened.
    foreach(_mode IN ITEMS rollback switch)
        set(_args --${_mode})
        if(_mode STREQUAL "switch")
            list(APPEND _args --package-dir "${CMAKE_CURRENT_BINARY_DIR}/nonexistent-package")
        endif()
        add_test(NAME runtime-cli-${_mode}-requires-activation
            COMMAND HuayanRuntime ${_args})
        set_tests_properties(runtime-cli-${_mode}-requires-activation PROPERTIES
            PASS_REGULAR_EXPRESSION "RUNTIME_ACTIVATION_REQUIRED"
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
            TIMEOUT 15)
    endforeach()

endif()

install(
    DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
    DESTINATION "."
    PATTERN "*.qml" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
    PATTERN "qmldir" PERMISSIONS OWNER_READ OWNER_WRITE GROUP_READ WORLD_READ
)

# ── #983：canonical 加载链确定性回归（无 Qt 依赖，直接由 CTest 驱动）──────────
#
# 覆盖：canonical 成功 / legacy（bare + 历史 Qt wrapper）migration-required /
# unsupported canonical version / invalid-corrupt / canonical 校验阻断 / I-O 失败 /
# 非工程文件，以及「Runtime 生产加载链不存在旧 fallback 入口」的机械扫描。
if(HUAYAN_BUILD_TESTS)
    enable_testing()

    add_executable(HuayanRuntimeCanonicalLoad
        tests/tst_canonical_load.cpp
        src/project/runtimecanonicalload.cpp
        src/project/runtimeprojectview.cpp
        src/project/runtimeprojectloader.cpp
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
    )
    target_include_directories(HuayanRuntimeCanonicalLoad PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
    )
    target_link_libraries(HuayanRuntimeCanonicalLoad PRIVATE
        Qt6::Core
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
        hy_infrastructure_storage
        # #2917 S0 Trial Bundle runtime link consumes the Qt-free
        # IRuntimeMessagingPort (protocol-free; #1187 — not the paho client).
        hy_messaging
    )
    target_compile_features(HuayanRuntimeCanonicalLoad PRIVATE cxx_std_20)
    target_compile_definitions(HuayanRuntimeCanonicalLoad PRIVATE
        HUAYAN_RUNTIME_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
        HUAYAN_RUNTIME_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    add_test(NAME test_runtime_canonical_load COMMAND HuayanRuntimeCanonicalLoad)
    set_tests_properties(test_runtime_canonical_load PROPERTIES TIMEOUT 120)

    # 真实 Qt 6.8 Kit + QML 应用壳：canonical ⇒ Running / legacy ⇒ Error / 无工程 ⇒ Welcome
    qt_add_executable(HuayanRuntimeCanonicalStartup
        tests/tst_canonical_startup.cpp
        ../../resources.qrc
        src/project/runtimecanonicalload.cpp
        src/project/runtimeprojectview.cpp
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
    )
    target_include_directories(HuayanRuntimeCanonicalStartup PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
    )
    target_link_libraries(HuayanRuntimeCanonicalStartup PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
        hy_application
        hy_domain
        hy_infrastructure
        hy_foundation
        hy_infrastructure_storage
    )
    target_compile_features(HuayanRuntimeCanonicalStartup PRIVATE cxx_std_20)
    target_compile_definitions(HuayanRuntimeCanonicalStartup PRIVATE
        HUAYAN_RUNTIME_QML_DIR="${CMAKE_CURRENT_SOURCE_DIR}/qml"
        HUAYAN_RUNTIME_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
    )
    add_test(NAME test_runtime_canonical_startup COMMAND HuayanRuntimeCanonicalStartup)
    set_tests_properties(test_runtime_canonical_startup PROPERTIES TIMEOUT 300)

    # #120: canonical topology -> actual Runtime canvas and real asset widgets.
    qt_add_executable(HuayanRuntimeProcessTopology
        tests/tst_runtime_process_topology.cpp
        ../../resources.qrc
        src/project/runtimecanonicalload.cpp
        src/project/runtimeprojectview.cpp
        ../../services/hy-service-engineering-project/src/ProjectRepository.cpp
    )
    target_include_directories(HuayanRuntimeProcessTopology PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../services/hy-service-engineering-project/src
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/application/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/infrastructure/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/domain/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../src/foundation/include
        ${CMAKE_CURRENT_SOURCE_DIR}/../../depends/rapidjson/include
    )
    target_link_libraries(HuayanRuntimeProcessTopology PRIVATE
        Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Test
        HuayanShared hy_application hy_domain hy_infrastructure
        hy_foundation hy_infrastructure_storage
    )
    target_compile_features(HuayanRuntimeProcessTopology PRIVATE cxx_std_20)
    target_compile_definitions(HuayanRuntimeProcessTopology PRIVATE
        HUAYAN_TOPOLOGY_SAMPLES="${CMAKE_CURRENT_SOURCE_DIR}/../../examples/projects")
    set_target_properties(HuayanRuntimeProcessTopology PROPERTIES WIN32_EXECUTABLE FALSE)
    add_test(NAME runtime-process-topology COMMAND HuayanRuntimeProcessTopology)
    set_tests_properties(runtime-process-topology PROPERTIES
        TIMEOUT 180 ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

# Official Qt 6 deploy: copies the Qt runtime, plugins and QML imports into the
# install tree via windeployqt / macdeployqt. Implemented in cmake/package/QtDeploy.cmake.
huayan_deploy_qt_app(
    TARGET HuayanRuntime
    QML_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/qml"
        "${CMAKE_CURRENT_SOURCE_DIR}/templates"
        "${CMAKE_CURRENT_SOURCE_DIR}/../common/qml"
)
