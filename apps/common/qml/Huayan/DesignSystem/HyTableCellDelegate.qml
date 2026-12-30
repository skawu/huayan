pragma ComponentBehavior: Bound

import QtQuick
import Huayan.DesignSystem

// HyTableCellDelegate —— 表格单元格原语。
// 支持状态：Default / Hover / Pressed / Selected / Disabled / Focused / Read-only(editable=false)；
// Loading / Error 不适用（N/A）。
// 键盘可达：Tab 聚焦；Enter/Return 触发 clicked；Space 按下显示 pressed、松开触发。
// 状态优先级：Pressed 高于 Selected —— 已选中单元格按下时必须出现按下反馈。
Item {
    id: root
    implicitWidth: 160 // hy-allow-geometry: 默认占位宽度，供使用方布局覆盖，非冻结样式
    implicitHeight: HyTokens.controlHeightMd
    activeFocusOnTab: true

    property string text: ""
    property bool selected: false
    property bool editable: true
    property int horizontalAlignment: Text.AlignLeft
    signal clicked()

    property bool _keyHeld: false
    readonly property bool effectivePressed: ma.pressed || root._keyHeld

    Keys.onPressed: (event) => {
        if (!root.enabled)
            return
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            root.clicked()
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
                root.clicked()
            event.accepted = true
        }
    }

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.effectivePressed) return HyTheme.controlFillPressed
        if (root.selected) return HyTheme.controlSelectedFill
        if (!root.editable) return HyTheme.inputReadOnlyFill
        if (ma.containsMouse) return HyTheme.controlFillHover
        return "transparent"
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.controlDisabledText
        if (HyTheme.isHighContrast && root.effectivePressed) return HyTheme.controlPressedText
        if (root.selected) return HyTheme.controlSelectedText
        if (!root.editable) return HyTheme.inputReadOnlyText
        return HyTheme.controlText
    }
    readonly property color resolvedBorder: {
        if (!root.enabled) return HyTheme.controlDisabledBorder
        if (!root.editable) return HyTheme.inputReadOnlyBorder
        return HyTheme.borderSubtle
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.effectivePressed) return "pressed"
        if (root.selected) return "selected"
        if (!root.editable) return "readonly"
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
        border.color: root.resolvedBorder
        border.width: HyTokens.borderWidthDefault
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    Text {
        id: cellText
        anchors.fill: parent
        anchors.leftMargin: HyTokens.spaceSm
        anchors.rightMargin: HyTokens.spaceSm
        text: root.text
        color: root.resolvedText
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeControl
        verticalAlignment: Text.AlignVCenter
        horizontalAlignment: root.horizontalAlignment
        elide: Text.ElideRight
    }

    Text {
        visible: !root.editable && root.enabled
        text: "只读"
        anchors.right: parent.right
        anchors.rightMargin: HyTokens.spaceXs
        anchors.verticalCenter: parent.verticalCenter
        color: HyTheme.controlTextHint
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeCaption
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        onClicked: {
            if (!root.enabled)
                return
            root.forceActiveFocus()
            root.clicked()
        }
    }
}
