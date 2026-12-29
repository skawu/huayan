pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Shapes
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
    Accessible.role: Accessible.Button
    Accessible.name: root.text || root.tooltipText
    Accessible.checkable: root.checkable
    Accessible.checked: root.checked
    Accessible.onPressAction: root._activate()
    onActiveFocusChanged: if (!activeFocus) root._keyHeld = false
    // 稳定可访问性/自动化锚点：调用方未显式给 objectName 时，按可见文字落定一个。
    // Repeater delegate 的绑定式 objectName 在 Qt 6.8 句柄化 delegate 首帧可能落空，
    // 这里兜底保证每个真实工具按钮都能被辅助技术与自动化测试唯一定位。
    Component.onCompleted: {
        if (!root.objectName)
            root.objectName = "tool-" + root.text
    }

    property string text: ""
    property url iconSource: ""
    // 工具栏可选择结构化浅色描边或主操作强调；默认保持既有原语行为。
    property bool outlined: false
    property bool accent: false
    // 可选 16×16 单色矢量轮廓；颜色跟随控件状态，不引入不同风格/位图。
    property string glyphPath: ""
    property string tooltipText: ""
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
            if (!event.isAutoRepeat) root._activate()
            event.accepted = true
        } else if (event.key === Qt.Key_Space && !event.isAutoRepeat) {
            root._keyHeld = true
            event.accepted = true
        }
    }
    Keys.onReleased: (event) => {
        if (event.key === Qt.Key_Space && !event.isAutoRepeat && root._keyHeld) {
            root._keyHeld = false
            if (!event.isAutoRepeat) root._activate()
            event.accepted = true
        }
    }

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.accent) return root.effectivePressed ? HyTokens.brandPrimaryPressed
            : ma.containsMouse ? HyTokens.brandPrimaryHover : HyTokens.brandPrimary
        if (root.effectivePressed) return HyTheme.controlFillPressed
        if (root._selected) return HyTheme.controlSelectedFill
        if (ma.containsMouse) return HyTheme.controlFillHover
        return HyTheme.controlFill
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.controlDisabledText
        if (root.accent) return HyTokens.textOnAccent
        if (HyTheme.isHighContrast && root.effectivePressed) return HyTheme.controlPressedText
        if (root._selected) return HyTheme.controlSelectedText
        return HyTheme.controlText
    }
    readonly property color resolvedBorder: {
        if (!root.enabled) return HyTheme.controlDisabledBorder
        if (root.accent) return HyTokens.brandPrimary
        if (root._selected) return HyTheme.controlSelectedBorder
        return root.outlined ? HyTokens.borderStrong : "transparent"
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

        Shape {
            visible: root.glyphPath.length > 0
            Layout.preferredWidth: HyTokens.iconSizeSm
            Layout.preferredHeight: HyTokens.iconSizeSm
            ShapePath {
                strokeColor: root.resolvedText
                strokeWidth: HyTokens.borderWidthMd
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                joinStyle: ShapePath.RoundJoin
                PathSvg { path: root.glyphPath }
            }
        }

        Image {
            visible: root.glyphPath.length === 0 && root.iconSource !== ""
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
    ToolTip {
        visible: root.tooltipText.length > 0 && ma.containsMouse
        text: root.tooltipText
        delay: 400
    }
}
