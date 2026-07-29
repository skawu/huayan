pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyTabItem —— 可选择标签原语。
// 支持状态：Default / Hover / Selected / Disabled / Focused。
// 选中态：底部品牌条 + 品牌文字 + 加粗；与按下态区分。
Item {
    id: root
    implicitWidth: Math.max(96, tabText.implicitWidth + HyTokens.controlPaddingX * 2)
    implicitHeight: HyTokens.controlHeightLg

    property string text: ""
    property bool selected: false
    signal clicked()

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.selected) return HyTheme.controlSelectedFill
        if (ma.containsMouse) return HyTheme.controlFillHover
        return "transparent"
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.controlDisabledText
        if (root.selected) return HyTheme.controlSelectedText
        return HyTheme.controlText
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.selected) return "selected"
        if (root.activeFocus) return "focused"
        if (ma.containsMouse) return "hover"
        return "default"
    }
    readonly property bool showsFocusRing: root.activeFocus && root.enabled

    Rectangle {
        id: focusRing
        anchors.fill: background
        anchors.margins: -HyTokens.focusRingOffset
        radius: HyTokens.radiusSm + HyTokens.focusRingOffset
        color: "transparent"
        border.color: HyTheme.focusRingColor
        border.width: HyTokens.focusRingWidth
        visible: root.showsFocusRing
    }

    Rectangle {
        id: background
        anchors.fill: parent
        color: root.resolvedFill
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    // 选中态的非颜色线索：底部品牌条。
    Rectangle {
        visible: root.selected && root.enabled
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: parent.width - HyTokens.spaceMd
        height: 2
        color: HyTheme.controlSelectedBorder
        radius: HyTokens.radiusXs
    }

    Text {
        id: tabText
        anchors.centerIn: parent
        text: root.text
        color: root.resolvedText
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeControl
        font.weight: root.selected ? HyTheme.fontWeightTitle : HyTheme.fontWeightNormal
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        onClicked: if (root.enabled) root.clicked()
    }
}
