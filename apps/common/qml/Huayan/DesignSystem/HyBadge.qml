pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyBadge —— 状态/计数徽标原语（紧凑工业语义状态可视化）。
// 非交互控件：状态为 Default / Disabled；Hover/Pressed/Selected/Focused/Loading/Error 不适用（N/A）。
// 工业语义完整集与 HyTag 一致：good / uncertain / bad / warning / critical / stale / simulated / offline。
// 重要状态不得只依赖颜色：色点 + 标记字形 + 文字三重线索。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.badgeMinWidth, row.implicitWidth + HyTokens.spaceSm)
    implicitHeight: HyTokens.controlHeightXxs

    property string text: ""
    property string tone: "neutral"   // neutral | good | uncertain | bad | warning | critical | stale | simulated | offline

    readonly property color toneColor: {
        switch (root.tone) {
        case "good": return HyTheme.stateGood
        case "uncertain": return HyTheme.stateUncertain
        case "bad": return HyTheme.stateBad
        case "warning": return HyTheme.stateWarning
        case "critical": return HyTheme.stateCritical
        case "stale": return HyTheme.stateStale
        case "simulated": return HyTheme.stateSimulated
        case "offline": return HyTheme.stateOffline
        default: return HyTheme.textSecondary
        }
    }
    // 非颜色线索：与 HyTag 一致的语义标记字形。
    readonly property string toneMark: {
        switch (root.tone) {
        case "good": return "\u2713"       // ✓
        case "uncertain": return "?"
        case "bad": return "\u00D7"        // ×
        case "warning": return "!"
        case "critical": return "!!"
        case "stale": return "~"
        case "simulated": return "\u2248"  // ≈
        case "offline": return "\u25CB"    // ○
        default: return ""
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
        anchors.leftMargin: HyTokens.badgePaddingX
        anchors.rightMargin: HyTokens.badgePaddingX
        spacing: HyTokens.spaceXs
        Rectangle {
            Layout.preferredWidth: HyTokens.statusDotSizeSm
            Layout.preferredHeight: HyTokens.statusDotSizeSm
            radius: width / 2
            color: root.toneColor
            visible: root.enabled
        }
        Text {
            visible: root.toneMark !== ""
            text: root.toneMark
            color: root.resolvedText
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeCaption
            font.weight: HyTheme.fontWeightTitle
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
