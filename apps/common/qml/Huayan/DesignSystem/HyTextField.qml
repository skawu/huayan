pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes
import Huayan.DesignSystem

// HyTextField —— 基础输入字段原语。
// 支持状态：Default / Hover / Focused / Disabled / Read-only / Error；Loading/Selected 不适用（N/A）。
// 禁用与只读为不同状态（不同填充、边框与文字线索）；Error 提供图标 + 文案，非仅颜色。
// 根为 FocusScope：Tab 可达；真实点击聚焦落在内部 TextInput 时 root.activeFocus 同步为 true。
FocusScope {
    id: root
    implicitWidth: 240 // hy-allow-geometry: 默认占位宽度，供使用方布局覆盖，非冻结样式
    implicitHeight: HyTokens.controlHeightMd
    activeFocusOnTab: true

    // 公开 text 为 alias：外部赋值与用户输入双向可靠。
    property alias text: input.text
    property alias readOnly: input.readOnly
    property string placeholder: ""
    property string accessibleLabel: placeholder
    property bool error: false
    property string errorText: ""

    signal accepted()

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
        if (hoverArea.containsMouse) return HyTheme.inputBorderHover
        return HyTheme.inputBorder
    }

    // 状态解析优先级：disabled > readonly > error > focused > hover > default。
    readonly property string controlState: {
        if (!root.enabled) return "disabled"
        if (root.readOnly) return "readonly"
        if (root.error) return "error"
        if (root.activeFocus) return "focused"
        if (hoverArea.containsMouse) return "hover"
        return "default"
    }
    // 焦点环：基于真实焦点（含内部 TextInput 获得焦点的情况）；只读态保留焦点环以支持键盘导航。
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
        border.color: root.resolvedBorder
        border.width: HyTokens.borderWidthDefault
        Behavior on color { ColorAnimation { duration: HyTokens.motionHover } }
        Behavior on border.color { ColorAnimation { duration: HyTokens.motionHover } }
    }

    // 悬停检测：不接受任何鼠标按键，绝不拦截光标定位、拖选、双击等编辑事件。
    MouseArea {
        id: hoverArea
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        hoverEnabled: true
        cursorShape: root.enabled ? Qt.IBeamCursor : Qt.ArrowCursor
    }

    TextInput {
        id: input
        Accessible.name: root.accessibleLabel
        Accessible.description: root.error ? root.errorText : ""
        focus: true
        anchors.fill: parent
        anchors.leftMargin: HyTokens.controlPaddingX
        anchors.rightMargin: HyTokens.controlPaddingX
                             + (root.error ? HyTokens.iconSizeSm + HyTokens.spaceSm : 0)
                             + (input.readOnly ? readOnlyHint.implicitWidth + HyTokens.spaceSm : 0)
        verticalAlignment: TextInput.AlignVCenter
        color: root.resolvedText
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeControl
        clip: true
        enabled: root.enabled
        selectByMouse: true
        onAccepted: root.accepted()
    }

    // 占位提示（手工实现，避免依赖特定 QtQuick 修订版的 placeholderText）。
    Text {
        visible: root.placeholder !== "" && input.text === "" && !input.readOnly && root.enabled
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
        id: readOnlyHint
        visible: input.readOnly && root.enabled
        text: "只读"
        anchors.right: parent.right
        anchors.rightMargin: HyTokens.controlPaddingX
        anchors.verticalCenter: parent.verticalCenter
        color: HyTheme.controlTextHint
        font.family: HyTheme.fontFamily
        font.pixelSize: HyTheme.fontSizeCaption
    }

    // Error 状态的非颜色线索：警告图标（纯形状，无字体依赖）。
    // Shape 路径坐标（startX/startY/PathLine x,y）为图标几何数据，不属于样式散值扫描类别。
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
        }
        ShapePath {
            strokeColor: HyTheme.inputFill
            strokeWidth: HyTokens.borderWidthMd
            fillColor: "transparent"
            startX: HyTokens.iconSizeSm / 2
            startY: HyTokens.iconSizeSm * 0.38
            PathLine { x: HyTokens.iconSizeSm / 2; y: HyTokens.iconSizeSm * 0.62 }
        }
        ShapePath {
            strokeColor: HyTheme.inputFill
            strokeWidth: HyTokens.borderWidthMd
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
}
