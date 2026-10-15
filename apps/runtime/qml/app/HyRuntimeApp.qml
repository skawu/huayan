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
    width: 1280
    height: 800
    visible: true
    color: tokens.pageSurfaceDeep
    flags: Qt.Window

    enum State {
        Welcome,
        Loading,
        Running,
        Error
    }

    property int appState: 0
    property string errorMessage: ""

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
                                    sourceRef: "pump.pressure",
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
                                    sourceRef: "pump.flow",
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
                                unitName: "P-01",
                                running: true,
                                fault: false,
                                pressure: 1.28,
                                flow: 86.5
                            },
                            bindingModels: [
                                {
                                    id: "bind.asset.pump.running",
                                    targetProperty: "running",
                                    sourceRef: "pump.running",
                                    sourcePath: "value",
                                    valueType: "bool",
                                    fallback: true,
                                    fromStructuredModel: true
                                },
                                {
                                    id: "bind.asset.pump.fault",
                                    targetProperty: "fault",
                                    sourceRef: "pump.fault",
                                    sourcePath: "value",
                                    valueType: "bool",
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

    // S0 user flow: open the read-only Reference Pump Runner, explicitly enter
    // the local MQTT endpoint, connect, monitor, and leave the page.
    // Loading the page is not proof of a connected broker or admitted runtime
    // package. The C++ bridge owns the truthful sample projection.
    Loader {
        id: s0TrialBundleLoader
        anchors.fill: parent
        z: 200
        visible: false
        // Opt-in read-only auto-resume runs at Runtime application startup,
        // even while the monitor page is hidden. With consent OFF (default),
        // loading is deferred until the operator opens the page.
        active: visible || runtimePackageOperator.autoResumeEnabled
        source: "qrc:/apps/runtime/qml/trialbundle/TrialBundleMonitorPage.qml"
    }

    Connections {
        target: s0TrialBundleLoader.item
        function onCloseRequested() {
            // Closing the page must tear down the real broker session before
            // the Loader destroys its UI object. No hidden monitor processes.
            if (s0TrialBundleLoader.item)
                s0TrialBundleLoader.item.stopConnection(false)
            s0TrialBundleLoader.visible = false
        }
    }

    Button {
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.margins: 12
        z: 201
        visible: !s0TrialBundleLoader.visible
        text: "参考泵 · 实时监测"
        onClicked: s0TrialBundleLoader.visible = true
    }
}
