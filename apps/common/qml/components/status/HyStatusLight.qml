pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"
import "qrc:/apps/common/qml/components/status/HyStatusSemantics.js" as StatusSemantics

Item {
    id: root

    property string label: ""
    property string state: ""
    property bool showLabel: false
    property url iconSource: "qrc:/assets/primitives/status/status-normal.svg"
    property color textColor: HyThemeTokens.colorTextPrimary
    property int dotSize: 12
    // Runtime sample state, projected by HyRuntimeScene from every bound sourceRef.
    property int tagQuality: 2
    property string tagFreshness: "never-observed"
    property string tagConnectivity: "unknown"
    // Presentation evaluation outcome, independent of sample quality.
    property bool bindingEvaluationFailed: false

    implicitWidth: dotSize + 12 + statusLabel.implicitWidth
                   + (showLabel && label.length > 0 ? nameLabel.implicitWidth + 6 : 0)
    implicitHeight: Math.max(dotSize, statusLabel.implicitHeight) + 8
    width: implicitWidth
    height: implicitHeight

    readonly property var presentation: StatusSemantics.sample(
        state, tagFreshness, tagQuality, tagConnectivity, bindingEvaluationFailed)
    readonly property string __qualityLabel:
        bindingEvaluationFailed ? presentation.text :
        tagConnectivity === "disconnected" || tagConnectivity === "error" ? "离线" :
        tagFreshness === "never-observed" ? "无数据" :
        tagFreshness === "stale" ? "陈旧" :
        tagConnectivity !== "connected" ? "连接未知" :
        tagQuality === 0 ? "Good" : tagQuality === 1 ? "BAD" : "Uncertain"
    readonly property string __effectiveState: presentation.state
    readonly property string statusText: presentation.text
    readonly property color stateColor:
        presentation.tone === "good" ? HyThemeTokens.colorSuccess :
        presentation.tone === "warning" ? HyThemeTokens.colorWarning :
        presentation.tone === "critical" ? HyThemeTokens.colorDanger : HyThemeTokens.statusText

    Row {
        anchors.fill: parent
        anchors.leftMargin: 2
        spacing: 6
        clip: true

        // Status dot per skill pattern: simple Rectangle + Behavior on color
        Rectangle {
            width: root.dotSize
            height: root.dotSize
            radius: root.dotSize / 2
            color: root.stateColor
            anchors.verticalCenter: parent.verticalCenter

            Behavior on color {
                ColorAnimation { duration: 200 }
            }
        }

        Text {
            id: nameLabel
            visible: root.showLabel && root.label.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.textColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
            width: Math.max(0, parent.width - root.dotSize - statusLabel.implicitWidth - 12)
            elide: Text.ElideRight
        }

        Text {
            id: statusLabel
            objectName: "statusLightStateText"
            anchors.verticalCenter: parent.verticalCenter
            text: root.statusText
            color: root.stateColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
        }
    }
}
