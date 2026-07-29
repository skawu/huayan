pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyTag —— 状态标签原语（语义状态可视化）。
// 非交互控件：状态为 Default / Disabled。
// 通过“色点 + 文字”双重表达语义状态，不依赖颜色单一线索。
Item {
    id: root
    implicitWidth: Math.max(64, row.implicitWidth + HyTokens.spaceMd)
    implicitHeight: HyTokens.controlHeightXs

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
    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        return Qt.alpha(root.toneColor, 0.12)
    }
    readonly property color resolvedText: root.enabled ? root.toneColor : HyTheme.controlDisabledText
    readonly property color resolvedBorder: root.enabled ? Qt.alpha(root.toneColor, 0.35) : HyTheme.controlDisabledBorder

    readonly property string controlState: root.enabled ? "default" : "disabled"

    Rectangle {
        id: background
        anchors.fill: parent
        radius: HyTokens.radiusSm
        color: root.resolvedFill
        border.color: root.resolvedBorder
        border.width: HyTokens.borderWidthDefault
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.leftMargin: HyTokens.spaceSm
        anchors.rightMargin: HyTokens.spaceSm
        spacing: HyTokens.spaceXs
        // 语义状态的非颜色线索：状态色点。
        Rectangle {
            width: 6; height: 6; radius: width / 2
            color: root.toneColor
            visible: root.enabled
        }
        Text {
            Layout.fillWidth: true
            text: root.text
            color: root.resolvedText
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeCaption
            font.weight: HyTheme.fontWeightControl
            elide: Text.ElideRight
        }
    }
}
