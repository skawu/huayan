pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

/// @brief 功能块连接线
///
/// 在 FBCanvasItem 上绘制两个功能块端口之间的 Bezier 曲线连接。
/// 事件连接为绿色，数据连接为蓝色。
/// 支持选中高亮、悬停效果和删除操作。
import "../../../common/qml/theme" as SharedTokens
Shape {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: root

    // ── 公共属性 ──
    required property real x1
    required property real y1
    required property real x2
    required property real y2

    property string connectionType: "event"  // "event" | "data"
    property bool isSelected: false
    property color accentColor: tokens.pageAccentStrong
    property color selectionColor: tokens.colorAccent
    property color inkColor: tokens.pageTextPrimary

    // 是否处于拖拽连接中（预览线）
    property bool isPreview: false

    // 连接标识
    property string sourceBlockName: ""
    property string sourcePortName: ""
    property string targetBlockName: ""
    property string targetPortName: ""

    // 删除信号
    signal deleteRequested()

    // ── 颜色 ──
    readonly property color lineColor: {
        if (root.isPreview) return Qt.rgba(0.5, 0.5, 0.5, 0.5)
        if (root.connectionType === "event") return tokens.pageAccentStrong
        if (root.connectionType === "data") return tokens.pageAccentPrimary
        return tokens.pageTextSecondary
    }

    readonly property real lineWidth: root.isSelected ? 3 : 2
    readonly property real controlOffset: Math.abs(root.y2 - root.y1) * 0.4 + 40

    // ── 控制点计算 Bezier ──
    readonly property real cx1: root.x1
    readonly property real cy1: root.y1 + root.controlOffset
    readonly property real cx2: root.x2
    readonly property real cy2: root.y2 - root.controlOffset

    // ── 形状内容 ──
    containsMode: Shape.FillContains
    asynchronous: true
    vendorExtensionsEnabled: false

    ShapePath {
        id: shapePath
        strokeColor: root.lineColor
        strokeWidth: root.lineWidth
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin

        startX: root.x1
        startY: root.y1

        PathCubic {
            control1X: root.cx1; control1Y: root.cy1
            control2X: root.cx2; control2Y: root.cy2
            x: root.x2; y: root.y2
        }
    }

    // ── 端口指示小圆点 ──
    Rectangle {
        x: root.x1 - 3
        y: root.y1 - 3
        width: 6; height: 6
        radius: 3
        color: root.lineColor
        visible: !root.isPreview
    }

    Rectangle {
        x: root.x2 - 3
        y: root.y2 - 3
        width: 6; height: 6
        radius: 3
        color: root.lineColor
        visible: !root.isPreview
    }

    // ── 箭头（终点） ──
    // 终点小三角形
    Shape {
        x: root.x2 - 6
        y: root.y2 - 4
        width: 8; height: 8
        visible: !root.isPreview

        ShapePath {
            fillColor: root.lineColor
            strokeColor: "transparent"
            startX: 0; startY: 4
            PathLine { x: 8; y: 0 }
            PathLine { x: 8; y: 8 }
            PathLine { x: 0; y: 4 }
        }
    }

    // ── 交互: 点击选中/双击删除 ──
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        hoverEnabled: true
        cursorShape: Qt.PointingHandCursor

        onClicked: function(mouse) {
            if (mouse.button === Qt.RightButton) {
                root.deleteRequested()
            } else {
                root.isSelected = !root.isSelected
            }
        }

        onDoubleClicked: {
            root.deleteRequested()
        }
    }

    // ── 工具提示（悬停显示连接来源/目标） ──
    HoverHandler {
        id: hoverHandler
        onHoveredChanged: {
            if (hovered && !root.isPreview) {
                tooltip.show(root.sourceBlockName + "." + root.sourcePortName
                    + " → " + root.targetBlockName + "." + root.targetPortName)
            } else {
                tooltip.hide()
            }
        }
    }

    // ── 简单工具提示 ──
    Rectangle {
        id: tooltip
        visible: false
        width: tooltipText.implicitWidth + 12
        height: 24
        radius: 4
        color: tokens.shadowColorBase
        border.width: 1
        border.color: tokens.pageSurfacePanelRaised
        x: (root.x1 + root.x2) / 2 - width / 2
        y: (root.y1 + root.y2) / 2 - height - 10
        z: 100

        function show(text) {
            tooltipText.text = text
            tooltip.visible = true
        }
        function hide() {
            tooltip.visible = false
        }

        Text {
            id: tooltipText
            anchors.centerIn: parent
            color: tokens.pageTextPrimary
            font.pixelSize: 9
            font.family: "Segoe UI"
        }
    }
}
