pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Item {
    id: root

    property string label: ""
    property string state: "normal"
    property bool showLabel: false
    property url iconSource: "qrc:/assets/primitives/status/status-normal.svg"
    property color textColor: HyThemeTokens.colorTextPrimary
    property int dotSize: 12
    // Runtime sample state, projected by HyRuntimeScene from every bound sourceRef.
    property int tagQuality: 0
    property string tagFreshness: "never-observed"
    // Presentation evaluation outcome, independent of sample quality.
    property bool bindingEvaluationFailed: false

    width: showLabel ? 110 : dotSize
    height: dotSize + 8

    readonly property string __qualityLabel:
        bindingEvaluationFailed ? (tagQuality === 1 ? "绑定失败·BAD" : "绑定求值失败") :
        tagFreshness === "never-observed" ? "无数据" :
        tagFreshness === "stale" ? "陈旧" :
        tagQuality === 0 ? "Good" :
        tagQuality === 1 ? "BAD" : "Uncertain"
    readonly property string __effectiveState:
        bindingEvaluationFailed ? (tagQuality === 1 ? "alarm" : "warning") :
        tagFreshness === "never-observed" ? "offline" :
        tagFreshness === "stale" ? "warning" :
        tagQuality === 1 ? "alarm" :
        tagQuality === 2 ? "warning" : state
    readonly property color stateColor: {
        if (__effectiveState === "alarm" || __effectiveState === "danger") return HyThemeTokens.colorDanger
        if (__effectiveState === "warning" || __effectiveState === "stopped") return HyThemeTokens.colorWarning
        if (__effectiveState === "offline" || __effectiveState === "disabled") return HyThemeTokens.statusText
        return HyThemeTokens.colorSuccess
    }

    Row {
        anchors.fill: parent
        anchors.leftMargin: 2
        spacing: 10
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
            visible: root.showLabel
            anchors.verticalCenter: parent.verticalCenter
            text: root.label
            color: root.textColor
            font.pixelSize: 12
            font.family: "Noto Sans SC"
        }
    }
}
