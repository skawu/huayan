pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import Huayan.DesignSystem

// HyButton —— 基础按钮原语。
// 支持状态：Default / Hover / Pressed / Disabled / Focused / Loading(busy)；
// 按钮为非 toggle 控件，Selected / Read-only / Error 不适用（N/A）。
// 键盘可达：Tab 聚焦；Enter/Return 触发；Space 按下显示 pressed、松开触发。
Item {
    id: root
    implicitWidth: Math.max(HyTokens.controlHeightMd * 2,
                            contentRow.implicitWidth + HyTokens.controlPaddingX * 2)
    implicitHeight: HyTokens.controlHeightMd
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: root.text
    Accessible.onPressAction: if (root.enabled && !root.busy) root.clicked()
    onActiveFocusChanged: if (!activeFocus) root._keyHeld = false

    property string text: ""
    property string variant: "primary"   // primary | secondary | ghost
    property bool busy: false
    signal clicked()

    // 键盘按下反馈（Space 持续按下期间为 true）。
    property bool _keyHeld: false
    readonly property bool effectivePressed: ma.pressed || root._keyHeld

    Keys.onPressed: (event) => {
        if (!root.enabled || root.busy)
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
            if (root.enabled && !root.busy)
                if (!event.isAutoRepeat) root.clicked()
            event.accepted = true
        }
    }

    // ── 调色板（按 variant 解析，统一来自 HyTheme）──
    readonly property color baseFill: variant === "primary" ? HyTheme.accent
                                 : variant === "ghost" ? "transparent"
                                 : HyTheme.controlFill
    readonly property color hoverFill: variant === "primary" ? HyTheme.accentHover
                                 : variant === "ghost" ? HyTheme.controlFillHover
                                 : HyTheme.controlFillHover
    readonly property color pressedFill: variant === "primary" ? HyTheme.accentPressed
                                 : HyTheme.controlFillPressed
    readonly property color baseText: variant === "primary" ? HyTheme.textOnAccent
                                 : variant === "ghost" ? HyTheme.accent
                                 : HyTheme.controlText
    readonly property color baseBorder: variant === "secondary" ? HyTheme.controlBorder : "transparent"
    readonly property color hoverBorder: variant === "secondary" ? HyTheme.controlBorderHover : "transparent"

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.controlDisabledFill
        if (root.effectivePressed) return pressedFill
        if (ma.containsMouse) return hoverFill
        return baseFill
    }
    readonly property color resolvedText: !root.enabled ? HyTheme.controlDisabledText
        : (HyTheme.isHighContrast && root.effectivePressed && root.variant !== "primary") ? HyTheme.controlPressedText : baseText
    readonly property color resolvedBorder: {
        if (!root.enabled) return HyTheme.controlDisabledBorder
        if (ma.containsMouse) return hoverBorder
        return baseBorder
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.busy) return "loading"
        if (root.effectivePressed) return "pressed"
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
            id: spinner
            visible: root.busy
            Layout.preferredWidth: HyTokens.iconSizeSm
            Layout.preferredHeight: HyTokens.iconSizeSm
            preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: root.resolvedText
                strokeWidth: HyTokens.borderWidthStrong
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                startX: HyTokens.iconSizeSm / 2
                startY: 2
                PathArc {
                    x: HyTokens.iconSizeSm / 2
                    y: HyTokens.iconSizeSm - 2
                    radiusX: HyTokens.iconSizeSm / 2 - 2
                    radiusY: HyTokens.iconSizeSm / 2 - 2
                }
            }
            RotationAnimator on rotation {
                from: 0; to: 360; loops: Animation.Infinite
                duration: HyTokens.motionSpinner; running: root.busy
            }
        }

        Text {
            Layout.fillWidth: true
            text: root.busy ? "加载中" : root.text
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
        enabled: root.enabled && !root.busy
        onClicked: if (root.enabled && !root.busy) root.clicked()
    }
}
