pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Shapes
import Huayan.DesignSystem

// HyTextField —— 基础输入字段原语。
// 支持状态：Default / Hover / Focused / Disabled / Read-only / Error。
// 禁用与只读为不同状态（不同填充、边框与文字线索）；Error 提供图标 + 文案，非仅颜色。
Item {
    id: root
    implicitWidth: 240
    implicitHeight: HyTokens.controlHeightMd

    property string text: input.text
    property string placeholder: ""
    property bool readOnly: false
    property bool error: false
    property string errorText: ""

    readonly property color resolvedFill: {
        if (!root.enabled) return HyTheme.inputDisabledFill
        if (root.readOnly) return HyTheme.inputReadOnlyFill
        return HyTheme.inputFill
    }
    readonly property color resolvedText: {
        if (!root.enabled) return HyTheme.inputDisabledText
        if (root.readOnly) return HyTheme.inputReadOnlyText
        return HyTheme.inputText
    }
    readonly property color resolvedBorder: {
        if (!root.enabled) return HyTheme.inputDisabledFill
        if (root.readOnly) return HyTheme.inputReadOnlyBorder
        if (root.error) return HyTheme.inputErrorBorder
        if (root.activeFocus) return HyTheme.inputBorderFocus
        if (ma.containsMouse) return HyTheme.inputBorderHover
        return HyTheme.inputBorder
    }

    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.readOnly) return "readonly"
        if (root.error) return "error"
        if (root.activeFocus) return "focused"
        if (ma.containsMouse) return "hover"
        return "default"
    }
    readonly property bool showsFocusRing: root.activeFocus && root.enabled && !root.readOnly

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
        border.color: root.resolvedBorder
        border.width: HyTokens.borderWidthDefault
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
        Behavior on border.color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    TextInput {
        id: input
        anchors.fill: parent
        anchors.leftMargin: HyTokens.controlPaddingX
        anchors.rightMargin: HyTokens.controlPaddingX + (root.error ? HyTokens.iconSizeSm + HyTokens.spaceSm : (root.readOnly ? 36 : 0))
        verticalAlignment: TextInput.AlignVCenter
        color: root.resolvedText
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeControl
        clip: true
        readOnly: root.readOnly
        enabled: root.enabled
        selectByMouse: true
        onAccepted: root.accepted()
    }

    // 占位提示（手工实现，避免依赖特定 QtQuick 修订版的 placeholderText）。
    Text {
        visible: root.placeholder !== "" && input.text === "" && !root.readOnly && root.enabled
        text: root.placeholder
        color: HyTheme.controlTextHint
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeControl
        anchors.fill: parent
        anchors.leftMargin: HyTokens.controlPaddingX
        anchors.rightMargin: HyTokens.controlPaddingX
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    // 只读状态的非颜色线索：明确文案标识。
    Text {
        visible: root.readOnly && root.enabled
        text: "只读"
        anchors.right: parent.right
        anchors.rightMargin: HyTokens.controlPaddingX
        anchors.verticalCenter: parent.verticalCenter
        color: HyTheme.controlTextHint
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeCaption
    }

    // Error 状态的非颜色线索：警告图标（纯形状，无字体依赖）。
    Shape {
        visible: root.error && root.enabled
        x: parent.width - HyTokens.iconSizeSm - HyTokens.controlPaddingX
        anchors.verticalCenter: parent.verticalCenter
        width: HyTokens.iconSizeSm
        height: HyTokens.iconSizeSm
        preferredRendererType: Shape.CurveRenderer
            ShapePath {
                strokeColor: HyTheme.inputErrorBorder
                strokeWidth: HyTokens.borderWidthMd
                fillColor: HyTheme.inputErrorBorder
            joinStyle: ShapePath.MiterJoin
            startX: HyTokens.iconSizeSm / 2
            startY: 1
            PathLine { x: HyTokens.iconSizeSm - 1; y: HyTokens.iconSizeSm - 2 }
            PathLine { x: 1; y: HyTokens.iconSizeSm - 2 }
            PathLine { x: HyTokens.iconSizeSm / 2; y: 1 }
            PathLine { x: HyTokens.iconSizeSm / 2; y: 1 }
        }
        ShapePath {
            strokeColor: HyTheme.inputFill
            strokeWidth: 1.5
            fillColor: "transparent"
            startX: HyTokens.iconSizeSm / 2
            startY: HyTokens.iconSizeSm * 0.38
            PathLine { x: HyTokens.iconSizeSm / 2; y: HyTokens.iconSizeSm * 0.62 }
        }
        ShapePath {
            strokeColor: HyTheme.inputFill
            strokeWidth: 1.5
            fillColor: "transparent"
            startX: HyTokens.iconSizeSm / 2
            startY: HyTokens.iconSizeSm * 0.74
            PathLine { x: HyTokens.iconSizeSm / 2; y: HyTokens.iconSizeSm * 0.78 }
        }
    }

    Text {
        visible: root.error && root.enabled && root.errorText !== ""
        text: root.errorText
        color: HyTheme.inputErrorBorder
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeCaption
        x: HyTokens.controlPaddingX
        y: parent.height + HyTokens.spaceXs
    }

    MouseArea {
        id: ma
        anchors.fill: parent
        hoverEnabled: true
        enabled: root.enabled
        onPressed: if (root.enabled && !root.readOnly) input.forceActiveFocus()
    }

    signal accepted()
}
