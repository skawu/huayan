pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyTag —— 状态标签原语（工业语义状态可视化）。
// 非交互控件：状态为 Default / Disabled；Hover/Pressed/Selected/Focused/Loading/Error 不适用（N/A）。
// 工业语义完整集：good / uncertain / bad / warning / critical / stale / simulated / offline（+ neutral）。
// 重要状态不得只依赖颜色：每个语义同时具备独立标记字形（toneMark）+ 状态色点 + 文字三重线索。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.tagMinWidth, row.implicitWidth + HyTokens.spaceMd)
    implicitHeight: HyTokens.controlHeightXs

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
    // 非颜色线索：每个语义的独立标记字形（与颜色无关，色盲/灰度下仍可区分）。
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
        default: return "\u00B7"           // ·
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
        // 语义状态线索一：状态色点。
        Rectangle {
            Layout.preferredWidth: HyTokens.statusDotSize
            Layout.preferredHeight: HyTokens.statusDotSize
            radius: width / 2
            color: root.toneColor
            visible: root.enabled
        }
        // 语义状态线索二：标记字形（非颜色线索）。
        Text {
            text: root.toneMark
            color: root.resolvedText
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeCaption
            font.weight: HyTheme.fontWeightTitle
        }
        // 语义状态线索三：文字标签。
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
