pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyToolButton —— 工具按钮原语（图标 + 可选文字）。
// 支持状态：Default / Hover / Pressed / Selected(checkable) / Disabled / Focused。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.controlHeightMd,
                           contentRow.implicitWidth + HyTokens.controlPaddingX * 2)
    implicitHeight: HyTokens.controlHeightMd

    property string text: ""
    property url iconSource: ""
    property bool checkable: false
    property bool checked: false
    signal clicked()

    readonly property bool _selected: root.checkable && root.checked

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root._selected) return HyTheme.controlSelectedFill
        if (ma.pressed) return HyTheme.controlFillPressed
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
        if (root._selected) return "selected"
        if (ma.pressed) return "pressed"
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
            width: HyTokens.iconSizeSm
            height: HyTokens.iconSizeSm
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
        onClicked: {
            if (!root.enabled) return
            if (root.checkable) root.checked = !root.checked
            root.clicked()
        }
    }
}
