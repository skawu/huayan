pragma ComponentBehavior: Bound

import QtQuick
import Huayan.DesignSystem

// HyTabItem —— 可选择标签原语（可点击，必须覆盖 pressed）。
// 支持状态：Default / Hover / Pressed / Selected / Disabled / Focused；
// Read-only / Loading / Error 不适用（N/A）。
// 键盘可达：Tab 聚焦；Enter/Return 触发；Space 按下显示 pressed、松开触发。
// 状态优先级：Pressed 高于 Selected —— 已选中标签按下时必须出现按下反馈。
// 选中态：底部品牌条（非颜色线索）+ 品牌文字 + 加粗。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.tabMinWidth, tabText.implicitWidth + HyTokens.controlPaddingX * 2)
    implicitHeight: HyTokens.controlHeightLg
    activeFocusOnTab: true
    Accessible.role: Accessible.PageTab
    Accessible.name: root.text
    Accessible.selected: root.selected
    Accessible.onPressAction: if (root.enabled) root.clicked()
    onActiveFocusChanged: if (!activeFocus) root._keyHeld = false

    property string text: ""
    property bool selected: false
    signal clicked()

    property bool _keyHeld: false
    readonly property bool effectivePressed: ma.pressed || root._keyHeld

    Keys.onPressed: (event) => {
        if (!root.enabled)
            return
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (!event.isAutoRepeat) root.clicked()
            event.accepted = true
        } else if (event.key === Qt.Key_Space && !event.isAutoRepeat) {
            root._keyHeld = true
            event.accepted = true
        }
    }
    Keys.onReleased: (event) => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat && root._keyHeld) {
            root._keyHeld = false
            if (root.enabled)
                if (!event.isAutoRepeat) root.clicked()
            event.accepted = true
        }
    }

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.effectivePressed) return HyTheme.controlFillPressed
        if (root.selected) return HyTheme.controlSelectedFill
        if (ma.containsMouse) return HyTheme.controlFillHover
        return "transparent"
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.controlDisabledText
        if (HyTheme.isHighContrast && root.effectivePressed) return HyTheme.controlPressedText
        if (root.selected) return HyTheme.controlSelectedText
        return HyTheme.controlText
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.effectivePressed) return "pressed"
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
        height: HyTokens.selectionBarThickness
        color: HyTokens.selectedForeground(true, HyTheme.controlSelectedBorder)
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
