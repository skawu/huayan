pragma ComponentBehavior: Bound
import QtQuick
import Huayan.DesignSystem 1.0
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

// 运行态储罐（② 模型驱动看板；②-2 事件驱动绑定）。
// ②-2：用 tagManager.tagValueChanged 信号订阅替代轮询；初始值由 Component.onCompleted 拉取一次。
// bindingModels：sourceRef -> targetProperty。缺省为空，真实绑定由宿主（Inspector）注入；
// 未注入时组件保持默认态，不引用任何不存在的 Tag，避免悬空绑定。
// 属性词汇必须与资产 bindableProperties 完全一致，否则在 Runtime 静默丢弃。
Item {
    id: root
    property string title: "储罐"
    property string medium: ""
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
    property var level: undefined
    property var temperature: undefined
    property var capacity: undefined
    readonly property bool hasLevel: live && bound("level") && StatusSemantics.percent(level)
    readonly property real levelPct: hasLevel ? level : 0
    readonly property bool hasTemperature: live && bound("temperature") && StatusSemantics.finiteNumber(temperature)
    readonly property var presentation: StatusSemantics.deviceSample("tank", bound("level") ? level : undefined,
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
                height: Math.max(54, parent.height - 64)
                Rectangle {
                    anchors.fill: parent
                    radius: 6
                    color: HyTokens.authoredColor("surfacePanelAlt")
                    border.width: 1
                    border.color: HyTokens.authoredColor("borderSubtle")
                    clip: true
                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        height: Math.max(0, parent.height * root.levelPct / 100)
                        color: root.statusColor
                        visible: root.hasLevel
                        opacity: 0.5
                    }
                }
                Text {
                    anchors.centerIn: parent
                    objectName: "tankRuntimeValue"
                    text: root.hasLevel ? root.levelPct + " %" : "—"
                    color: HyTokens.authoredColor("textPrimary")
                    font.pixelSize: 14
                    font.bold: true
                }
            }
            Text {
                objectName: "tankRuntimeStatus"
                text: (root.hasTemperature ? root.temperature + " ℃ · " : "") + root.statusText
                color: root.statusColor
                width: parent.width; wrapMode: Text.WordWrap
                font.pixelSize: 11
            }
        }
    }
}
