pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// 运行态阀门（② 模型驱动看板；②-2 事件驱动绑定）。
// 属性词汇必须与资产 bindableProperties 完全一致，否则在 Runtime 静默丢弃。
Item {
    id: root
    property string title: "阀门"
    property var hasAlarm: undefined
    property var boundProperties: ({})
    property string tagFreshness: "never-observed"
    property int tagQuality: 2
    property string tagConnectivity: "unknown"
    property bool bindingEvaluationFailed: false
    property var theme: null
    // Actual samples and bound property presence are supplied only by HyRuntimeScene.
    property var bindingModels: []
    readonly property bool live: tagFreshness === "fresh" && tagQuality === 0
         && tagConnectivity === "connected" && !bindingEvaluationFailed
    function bound(name) { return !!(root.boundProperties || {})[name] }
    function forTone(tone) {
        const key = tone === "good" ? "themeSuccess" : tone === "critical" ? "themeDanger" : tone === "warning" ? "themeWarning" : "themeMuted"
        return root.theme && root.theme[key] !== undefined ? root.theme[key]
          : tone === "good" ? HyTokens.authoredColor("stateGood") : tone === "critical" ? HyTokens.authoredColor("stateCritical")
          : tone === "warning" ? HyTokens.authoredColor("stateWarning") : HyTokens.authoredColor("textSecondary")
    }
    property var openPercent: undefined
    property var medium: ""
    readonly property bool hasOpen: live && bound("openPercent") && StatusSemantics.percent(openPercent)
    readonly property real openPct: hasOpen ? openPercent : 0
    readonly property var presentation: StatusSemantics.deviceSample("valve", bound("openPercent") ? openPercent : undefined,
        bound("hasAlarm") ? hasAlarm : undefined, undefined, undefined, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed)
    readonly property bool alarm: presentation.state === "alarm"
    readonly property string statusText: presentation.text
    readonly property color statusColor: forTone(presentation.tone)

    Rectangle {
        anchors.fill: parent
        radius: 12
        color: HyTokens.authoredColor("surfacePanel")
        border.width: 1
        border.color: root.presentation.tone === "neutral" ? HyTokens.authoredColor("borderSubtle") : root.statusColor

        Column {
            anchors.fill: parent
            anchors.margins: 12
            spacing: 6
            Text { text: root.title; color: HyTokens.authoredColor("textPrimary"); font.pixelSize: 13; font.bold: true }
            Item {
                width: parent.width
                height: Math.max(48, parent.height - 64)
                Rectangle {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, parent.height) * 0.7
                    height: width
                    rotation: 45
                    radius: 6
                    color: "transparent"
                    border.width: 2
                    border.color: root.hasOpen ? root.statusColor : HyTokens.authoredColor("borderSubtle")
                }
                Text {
                    anchors.centerIn: parent
                    objectName: "valveRuntimeValue"
                    text: root.hasOpen ? root.openPct + "%" : "—"
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: 13
                    font.bold: true
                }
            }
            Text {
                objectName: "valveRuntimeStatus"
                text: root.statusText
                color: root.statusColor
                width: parent.width; wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
        }
    }
}
