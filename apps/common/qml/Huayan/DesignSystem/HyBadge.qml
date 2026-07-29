pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyBadge —— 状态/计数徽标原语（紧凑语义状态可视化）。
// 非交互控件：状态为 Default / Disabled。
// 与 HyTag 一致：通过“色点 + 文字”双重表达语义状态。
Item {
    id: root
    implicitWidth: Math.max(22, row.implicitWidth + HyTokens.spaceSm)
    implicitHeight: HyTokens.controlHeightXxs

    property string text: ""
    property string tone: "neutral"   // neutral | good | warning | critical | offline

    readonly property color toneColor: {
        switch (root.tone) {
        case "good": return HyTheme.stateGood
        case "warning": return HyTheme.stateWarning
        case "critical": return HyTheme.stateCritical
        case "offline": return HyTheme.stateOffline
        default: return HyTheme.textSecondary
        }
    }
    readonly property color resolvedFill: root.enabled ? Qt.alpha(root.toneColor, 0.16) : HyTheme.controlDisabledFill
    readonly property color resolvedText: root.enabled ? root.toneColor : HyTheme.controlDisabledText
    readonly property string controlState: root.enabled ? "default" : "disabled"

    Rectangle {
        anchors.fill: parent
        radius: height / 2
        color: root.resolvedFill
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: 6
        anchors.rightMargin: 6
        spacing: HyTokens.spaceXs
        Rectangle {
            width: 5; height: 5; radius: width / 2
            color: root.toneColor
            visible: root.enabled
        }
        Text {
            text: root.text
            color: root.resolvedText
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeCaption
            font.weight: HyTheme.fontWeightControl
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
