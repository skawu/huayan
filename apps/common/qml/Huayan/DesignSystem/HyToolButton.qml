pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyToolButton —— 工具按钮原语（图标 + 可选文字）。
// 支持状态：Default / Hover / Pressed / Selected(checkable) / Disabled / Focused；
// Read-only / Loading / Error 不适用（N/A）。
// 键盘可达：Tab 聚焦；Enter/Return 触发；Space 按下显示 pressed、松开触发。
// 状态优先级：Pressed 高于 Selected —— 已选中项按下时必须出现按下反馈。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.controlHeightMd,
                           contentRow.implicitWidth + HyTokens.controlPaddingX * 2)
    implicitHeight: HyTokens.controlHeightMd
    activeFocusOnTab: true

    property string text: ""
    property url iconSource: ""
    property bool checkable: false
    property bool checked: false
    signal clicked()

    readonly property bool _selected: root.checkable && root.checked
    property bool _keyHeld: false
    readonly property bool effectivePressed: ma.pressed || root._keyHeld

    function _activate() {
        if (!root.enabled)
            return
        if (root.checkable)
            root.checked = !root.checked
        root.clicked()
    }

    Keys.onPressed: (event) => {
        if (!root.enabled)
            return
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            root._activate()
            event.accepted = true
        } else if (event.key === Qt.Key_Space && !event.isAutoRepeat) {
            root._keyHeld = true
            event.accepted = true
        }
    }
    Keys.onReleased: (event) => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat && root._keyHeld) {
            root._keyHeld = false
            root._activate()
            event.accepted = true
        }
    }

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.effectivePressed) return HyTheme.controlFillPressed
        if (root._selected) return HyTheme.controlSelectedFill
        if (ma.containsMouse) return HyTheme.controlFillHover
        return HyTheme.controlFill
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.controlDisabledText
        if (root._selected) return HyTheme.controlSelectedText
        return HyTheme.controlText
    }
    readonly property color resolvedBorder: {
        if (!root.enabled) return HyTheme.controlDisabledBorder
        if (root._selected) return HyTheme.controlSelectedBorder
        return "transparent"
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.effectivePressed) return "pressed"
        if (root._selected) return "selected"
        if (root.activeFocus) return "focused"
        if (ma.containsMouse) return "hover"
        return "default"
    }
    readonly property bool showsFocusRing: root.activeFocus && root.enabled

    Rectangle {
        id: focusRing
        anchors.fill: background
        anchors.margins: -HyTokens.focusRingOffset
        radius: HyTokens.radiusMd + HyTokens.focusRingOffset
        color: "transparent"
        border.color: HyTheme.focusRingColor
        border.width: HyTokens.focusRingWidth
        visible: root.showsFocusRing
    }

    Rectangle {
        id: background
        anchors.fill: parent
        radius: HyTokens.radiusMd
        color: root.resolvedFill
        border.color: root.resolvedBorder
        border.width: HyTokens.borderWidthDefault
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    RowLayout {
        id: contentRow
        anchors.fill: parent
        anchors.leftMargin: HyTokens.controlPaddingX
        anchors.rightMargin: HyTokens.controlPaddingX
        spacing: HyTokens.controlGap
        layoutDirection: Qt.LeftToRight

        Image {
            visible: root.iconSource !== ""
            source: root.iconSource
            Layout.preferredWidth: HyTokens.iconSizeSm
            Layout.preferredHeight: HyTokens.iconSizeSm
            fillMode: Image.PreserveAspectFit
            mipmap: true
        }
        Text {
            Layout.fillWidth: true
            text: root.text
            color: root.resolvedText
            font.family: HyTheme.fontFamily
            font.pixelSize: HyTheme.fontSizeControl
            font.weight: HyTheme.fontWeightControl
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        onClicked: root._activate()
    }
}
