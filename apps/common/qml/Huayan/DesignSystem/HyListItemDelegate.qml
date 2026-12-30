pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import Huayan.DesignSystem

// HyListItemDelegate —— 列表/树项原语。
// 支持状态：Default / Hover / Pressed / Selected / Disabled / Focused；
// Read-only / Loading / Error 不适用（N/A）。
// 键盘可达：Tab 聚焦；Enter/Return 触发；Space 按下显示 pressed、松开触发。
// 状态优先级：Pressed 高于 Selected —— 已选中项按下时必须出现按下反馈；
// 选中用浅蓝背景 + 左侧品牌条（非颜色线索）+ 品牌文字表达。
Item {
    id: root
    implicitWidth: 240 // hy-allow-geometry: 默认占位宽度，供使用方布局覆盖，非冻结样式
    implicitHeight: HyTokens.controlHeightMd + HyTokens.controlPaddingY
    activeFocusOnTab: true

    property string text: ""
    property string subtext: ""
    property url iconSource: ""
    property int indent: 0
    property bool selected: false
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
        radius: HyTokens.radiusSm
        color: root.resolvedFill
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    // 选中态的非颜色线索：左侧品牌竖条。
    Rectangle {
        visible: root.selected && root.enabled
        x: 0
        width: HyTokens.selectionBarWidth
        height: parent.height
        color: HyTokens.selectedForeground(true, HyTheme.controlSelectedBorder)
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
            Layout.preferredWidth: HyTokens.iconSizeSm
            Layout.preferredHeight: HyTokens.iconSizeSm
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
                color: HyTheme.isHighContrast ? root.resolvedText : HyTheme.controlTextHint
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
