pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyListItemDelegate —— 列表/树项原语。
// 支持状态：Default / Hover / Pressed / Selected / Disabled / Focused。
// 选中态与按下态相互独立：选中用浅蓝背景 + 左侧品牌条 + 品牌文字表达。
Item {
    id: root
    implicitWidth: 240
    implicitHeight: HyTokens.controlHeightMd + HyTokens.controlPaddingY

    property string text: ""
    property string subtext: ""
    property url iconSource: ""
    property int indent: 0
    property bool selected: false
    signal clicked()

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.selected) return HyTheme.controlSelectedFill
        if (ma.pressed) return HyTheme.controlFillPressed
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
        radius: HyTokens.radiusSm + HyTokens.focusRingOffset
        color: "transparent"
        border.color: HyTheme.focusRingColor
        border.width: HyTokens.focusRingWidth
        visible: root.showsFocusRing
    }

    Rectangle {
        id: background
        anchors.fill: parent
        radius: HyTokens.radiusSm
        color: root.resolvedFill
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    // 选中态的非颜色线索：左侧品牌竖条。
    Rectangle {
        visible: root.selected && root.enabled
        x: 0
        width: 3
        height: parent.height
        color: HyTheme.controlSelectedBorder
        radius: HyTokens.radiusXs
    }

    RowLayout {
        id: contentRow
        anchors.fill: parent
        anchors.leftMargin: HyTokens.controlPaddingX + root.indent
        anchors.rightMargin: HyTokens.controlPaddingX
        spacing: HyTokens.controlGap

        Image {
            visible: root.iconSource !== ""
            source: root.iconSource
            width: HyTokens.iconSizeSm
            height: HyTokens.iconSizeSm
            fillMode: Image.PreserveAspectFit
            mipmap: true
        }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: HyTokens.spaceXs
            Text {
                Layout.fillWidth: true
                text: root.text
                color: root.resolvedText
                font.family: HyTheme.fontFamily
                font.pixelSize: HyTheme.fontSizeControl
                font.weight: HyTheme.fontWeightControl
                elide: Text.ElideRight
            }
            Text {
                visible: root.subtext !== ""
                Layout.fillWidth: true
                text: root.subtext
                color: HyTheme.controlTextHint
                font.family: HyTheme.fontFamily
                font.pixelSize: HyTheme.fontSizeCaption
                elide: Text.ElideRight
            }
        }
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        onClicked: if (root.enabled) root.clicked()
    }
}
