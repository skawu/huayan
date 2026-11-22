pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Window
import QtQuick.Controls
import QtQuick.Layouts

/**
 * @file HyRuntimeApp.qml
 * @brief Huayan Runtime 顶层应用入口
 *
 * Runtime 无参数启动时不再停留在空白欢迎页，而是进入工业资产预览工程。
 * 该 QML 过渡层与 C++ 资产入口保持同一资产 ID 命名：
 * - template.pump-station.overview
 * - kit.pump-station.monitoring
 * - component.industrial.pump
 * - component.industrial.metric-card
 *
 * 后续接入 `huayan::runtime::assets::resolveDefaultBuiltinIndustrialTemplate()` 后，
 * 可以把这里的 assetPreviewProjectDocument 替换为 C++ 运行计划生成结果。
 */

import "../theme" as Theme
ApplicationWindow {
    property var tokens: Theme.HyDesignTokens
    id: root
    title: "Huayan Runtime"
    // Normal desktop startup follows the actual screen; 1366x768 remains the
    // smallest eligible floor and 1920x1080 the design ceiling. This is not a
    // screenshot aid: no CLI geometry override participates in real startup.
    width: Math.min(1920, Math.max(1366, Screen.width))
    height: Math.min(1080, Math.max(768, Screen.height))
    visible: true
    color: tokens.pageSurfaceDeep
    flags: Qt.Window

    // #4 国际化：语言切换器（调用 i18n.loadLanguage 触发 languageChanged → 绑定重译）。
    ComboBox {
        id: languageSwitcher
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 8
        z: 1000
        // availableLocales() is a Q_INVOKABLE method, not a property: invoke it and
        // guard the model so an empty/undefined locale list cannot throw here.
        model: i18n.availableLocales()
        currentIndex: model && model.indexOf ? Math.max(0, model.indexOf(i18n.language)) : 0
        onActivated: i18n.loadLanguage(model[index])
        ToolTip.text: { i18n.translationVersion; return i18n.translate("label.language"); }
        ToolTip.visible: hovered
    }

    enum State {
        Welcome,
        Loading,
        Running,
        Error
    }

    property int appState: 0
    property string errorMessage: ""
    // True only for an explicitly isolated development build (C++ authority).
    // No user or formally admitted package should see development trial UI.
    readonly property bool trialUiAllowed: (typeof runtimeTrialUiEnabled !== "undefined")
                                           ? runtimeTrialUiEnabled : false

    readonly property var assetPreviewProjectDocument: ({
        project: {
            id: "runtime.asset-preview.project",
            name: "泵站监控总览模板",
            assetTemplateId: "template.pump-station.overview",
            enabledKits: ["kit.pump-station.monitoring"],
            entryPageId: "page-pump-station-overview",
            designResolution: { width: 1920, height: 1080 },
            pages: [
                {
                    id: "page-pump-station-overview",
                    title: "泵站监控总览",
                    templateType: "overview-p0",
                    width: 1920,
                    height: 1080,
                    background: { color: tokens.pageSurfaceDeep },
                    items: [
                        {
                            id: "asset-metric-pressure",
                            assetId: "component.industrial.metric-card",
                            type: "IndustrialMetricCard",
                            x: 96,
                            y: 90,
                            width: 240,
                            height: 120,
                            properties: {
                                title: "出口压力",
                                unit: "MPa",
                                value: 1.28,
                                status: "normal"
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.pressure",
                                    targetProperty: "value",
                                    sourceRef: "pressure",
                                    sourcePath: "value",
                                    valueType: "double",
                                    fallback: 1.28,
                                    fromStructuredModel: true
                                }
                            ]
                        },
                        {
                            id: "asset-metric-flow",
                            assetId: "component.industrial.metric-card",
                            type: "IndustrialMetricCard",
                            x: 360,
                            y: 90,
                            width: 240,
                            height: 120,
                            properties: {
                                title: "实时流量",
                                unit: "m³/h",
                                value: 86.5,
                                status: "normal"
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.flow",
                                    targetProperty: "value",
                                    sourceRef: "flow_rate",
                                    sourcePath: "value",
                                    valueType: "double",
                                    fallback: 86.5,
                                    fromStructuredModel: true
                                }
                            ]
                        },
                        {
                            id: "asset-pump-01",
                            assetId: "component.industrial.pump",
                            type: "IndustrialPump",
                            x: 690,
                            y: 280,
                            width: 220,
                            height: 150,
                            properties: {
                                title: "1# 排水泵",
                                dischargePressure: 1.28,
                                flowRate: 86.5,
                                isRunning: true,
                                hasAlarm: false,
                                currentState: 0
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.pump.pressure",
                                    targetProperty: "dischargePressure",
                                    sourceRef: "pressure",
                                    sourcePath: "value",
                                    valueType: "double",
                                    fallback: 1.28,
                                    fromStructuredModel: true
                                },
                                {
                                    id: "bind.asset.pump.flow",
                                    targetProperty: "flowRate",
                                    sourceRef: "flow_rate",
                                    sourcePath: "value",
                                    valueType: "double",
                                    fallback: 86.5,
                                    fromStructuredModel: true
                                },
                                {
                                    id: "bind.asset.pump.running",
                                    targetProperty: "isRunning",
                                    sourceRef: "motor_status",
                                    sourcePath: "value",
                                    valueType: "bool",
                                    transformExpression: "\"运行\" === value",
                                    fallback: true,
                                    fromStructuredModel: true
                                },
                                {
                                    id: "bind.asset.pump.alarm",
                                    targetProperty: "hasAlarm",
                                    sourceRef: "motor_status",
                                    sourcePath: "value",
                                    valueType: "bool",
                                    transformExpression: "\"故障\" === value",
                                    fallback: false,
                                    fromStructuredModel: true
                                }
                            ],
                            actionModels: [
                                {
                                    id: "action.asset.pump.start",
                                    trigger: "start",
                                    type: "writeTag",
                                    target: "pump.start",
                                    value: true,
                                    permission: "operator",
                                    enabled: true
                                },
                                {
                                    id: "action.asset.pump.stop",
                                    trigger: "stop",
                                    type: "writeTag",
                                    target: "pump.stop",
                                    value: true,
                                    permission: "operator",
                                    enabled: true
                                }
                            ]
                        },
                        {
                            id: "asset-labeled-pressure",
                            assetId: "component.industrial.labeled-value",
                            type: "IndustrialLabeledValue",
                            x: 96,
                            y: 230,
                            width: 240,
                            height: 64,
                            properties: {
                                label: "出口压力",
                                unit: "MPa",
                                value: "1.28",
                                status: "normal"
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.labeled.value",
                                    targetProperty: "value",
                                    sourceRef: "pressure",
                                    sourcePath: "value",
                                    valueType: "double",
                                    transformExpression: "value == null ? \"\" : Number(value).toFixed(2)",
                                    fallback: "1.28",
                                    fromStructuredModel: true
                                },
                                {
                                    id: "bind.asset.labeled.status",
                                    targetProperty: "status",
                                    sourceRef: "motor_status",
                                    sourcePath: "value",
                                    valueType: "string",
                                    transformExpression: "value === \"故障\" ? \"alarm\" : \"normal\"",
                                    fallback: "normal",
                                    fromStructuredModel: true
                                }
                            ]
                        },
                        {
                            id: "asset-status-motor",
                            assetId: "component.industrial.status-light",
                            type: "IndustrialStatusLight",
                            x: 690,
                            y: 460,
                            width: 160,
                            height: 32,
                            properties: {
                                label: "1#泵状态",
                                showLabel: true,
                                state: "normal"
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.status.state",
                                    targetProperty: "state",
                                    sourceRef: "motor_status",
                                    sourcePath: "value",
                                    valueType: "string",
                                    transformExpression: "\"故障\" === value ? \"alarm\" : (\"停止\" === value ? \"stopped\" : \"normal\")",
                                    fallback: "normal",
                                    fromStructuredModel: true
                                }
                            ]
                        },
                        {
                            id: "asset-quality-pressure",
                            assetId: "component.industrial.labeled-value",
                            type: "IndustrialLabeledValue",
                            x: 350,
                            y: 230,
                            width: 240,
                            height: 56,
                            properties: {
                                label: "压力数据质量",
                                unit: "",
                                value: "good",
                                status: "normal"
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.quality.value",
                                    targetProperty: "value",
                                    sourceRef: "pressure",
                                    sourcePath: "quality",
                                    valueType: "string",
                                    transformExpression: "",
                                    fallback: "good",
                                    fromStructuredModel: true
                                }
                            ]
                        }
                    ]
                },
                {
                    id: "page-pump-station-trend",
                    title: "泵站趋势与告警",
                    templateType: "detail",
                    width: 1920,
                    height: 1080,
                    background: { color: tokens.pageSurfaceDeep },
                    items: []
                }
            ]
        }
    })

    property var projectDocument: (typeof runtimeProjectDocument !== "undefined" && runtimeProjectDocument)
                                  ? runtimeProjectDocument
                                  : assetPreviewProjectDocument

    function enterWelcome() {
        appState = 0
        errorMessage = ""
    }

    function enterLoading() {
        appState = 1
        errorMessage = ""
    }

    function enterRunning() {
        appState = 2
        errorMessage = ""
    }

    function enterError(msg) {
        appState = 3
        errorMessage = msg || "Unknown error"
        console.warn("RuntimeApp entered error state:", errorMessage)
    }

    // #983：canonical 派生视图既可能是 flat model（canonical→view），也可能是
    // 历史嵌套形状（内置资产预览）。两者都按同一语义判定是否有页面。
    function hasProjectPages(doc) {
        if (!doc)
            return false
        var model = doc.project ? doc.project : doc
        return !!(model && model.pages && model.pages.length > 0)
    }

    Component.onCompleted: {
        // #983：加载状态来自 C++ 的唯一 canonical 加载入口（CLI/日志/UI 同一事实）。
        var state = (typeof runtimeProjectLoadState !== "undefined")
                ? runtimeProjectLoadState : "no-project-requested"
        if (state === "canonical-project-loaded") {
            enterRunning()
            return
        }
        if (state !== "no-project-requested") {
            var message = (typeof runtimeProjectLoadMessage !== "undefined")
                    ? runtimeProjectLoadMessage : ""
            var detail = (typeof runtimeProjectLoadDetail !== "undefined")
                    ? runtimeProjectLoadDetail : ""
            enterError(detail.length > 0 ? (message + "\n\n技术详情: " + detail) : message)
            return
        }

        if (hasProjectPages(projectDocument)) {
            enterRunning()
        } else {
            enterWelcome()
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.appState === 0
        color: tokens.pageSurfaceDeep

        Column {
            anchors.centerIn: parent
            spacing: 24

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "🏭"
                font.pixelSize: 64
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Huayan Runtime"
                color: tokens.pageTextPrimary
                font.pixelSize: 32
                font.bold: true
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "No project loaded. Builtin industrial asset preview is available."
                color: tokens.pageTextSecondary
                font.pixelSize: 14
            }

            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "进入工业资产预览"
                onClicked: {
                    root.projectDocument = root.assetPreviewProjectDocument
                    root.enterRunning()
                }
                background: Rectangle {
                    color: parent.pressed ? tokens.pageSurfacePanelRaised : tokens.colorBgPanel
                    radius: 6
                    border.width: 1
                    border.color: tokens.pageAccentCyan
                }
                contentItem: Text {
                    text: parent.text
                    color: tokens.pageTextPrimary
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: root.appState === 1
        color: tokens.pageSurfaceDeep

        Column {
            anchors.centerIn: parent
            spacing: 16

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                text: "Loading project..."
                color: tokens.pageTextPrimary
                font.pixelSize: 20
            }

            BusyIndicator {
                anchors.horizontalCenter: parent.horizontalCenter
                running: parent.visible
            }
        }
    }

    HyRuntimeWindow {
        id: runtimeWindow
        anchors.fill: parent
        visible: root.appState === 2
        projectDocument: root.projectDocument
        // A built-in demonstration project has example/fallback values.
        // A loaded canonical .hy or admitted formal package does not become
        // "simulated" merely because its authorized broker is offline.
        assetPreviewMode: root.projectDocument === root.assetPreviewProjectDocument
    }

    Rectangle {
        anchors.fill: parent
        visible: root.appState === 3
        color: tokens.colorBgBase

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 20
            width: parent.width * 0.8

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "⚠️"
                font.pixelSize: 48
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                text: "Runtime Startup Error"
                font.pixelSize: 24
                font.bold: true
                color: tokens.pageDangerSoft
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: 1
                color: tokens.pageSurfaceViolet
            }

            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.fillWidth: true
                text: root.errorMessage
                font.pixelSize: 14
                color: tokens.pageAccentSoft
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                lineHeight: 1.5
            }

            Button {
                Layout.alignment: Qt.AlignHCenter
                text: "Exit Application"
                onClicked: Qt.quit()
                background: Rectangle {
                    color: parent.pressed ? tokens.pageDanger : tokens.pageDangerSoft
                    radius: 4
                }
                contentItem: Text {
                    text: parent.text
                    color: "white"
                    font.pixelSize: 14
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }
    }

    // #2917 S0 Trial Bundle：浮动入口，加载监测页（自包含，不污染页框架）。
    // `s0TrialBundle` 上下文属性由组合根接线（运行时受控投影）。
    Loader {
        id: s0TrialBundleLoader
        anchors.fill: parent
        // Do not instantiate the experimental monitor merely because this
        // QML component exists in a product package.
        visible: false
        active: root.trialUiAllowed && visible
        source: "qrc:/apps/runtime/qml/trialbundle/HyTrialBundleMonitorPage.qml"
    }

    // #1177 运行端数据来源：只展示实际状态，不将离线错写为模拟，
    // 也不将单纯的 Broker 连接误写成所有 Tag 都健康。
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 12
        z: 100
        visible: root.appState === 2
        radius: 4
        readonly property string mode: runtimeWindow.dataSourceMode
        readonly property bool simulated: mode === "simulated"
        readonly property bool connected: mode === "online-readonly"
        color: simulated ? tokens.pageSurfaceWarnDeep : connected ? tokens.pageSurfacePanelRaised : tokens.pageSurfaceDeep
        border.color: simulated ? tokens.pageWarning : connected ? tokens.pageSuccess : tokens.pageTextMuted
        border.width: 1
        implicitWidth: simBadgeTxt.implicitWidth + 12
        implicitHeight: 20
        Text {
            id: simBadgeTxt
            anchors.centerIn: parent
            text: parent.simulated ? "模拟数据 SIMULATED · 示例预览"
                  : parent.connected ? "已连接 ONLINE · 点位质量独立判定"
                  : "离线 OFFLINE · 未连接实时数据"
            color: parent.simulated ? tokens.pageWarningSoft
                   : parent.connected ? tokens.pageSuccessSoft : tokens.pageTextPrimary
            font.pixelSize: 11
            font.bold: true
        }
    }

    Button {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        z: 100
        visible: root.trialUiAllowed
        enabled: root.trialUiAllowed
        text: "S0 Trial Bundle"
        onClicked: {
            if (root.trialUiAllowed)
                s0TrialBundleLoader.visible = !s0TrialBundleLoader.visible
        }
    }
}
