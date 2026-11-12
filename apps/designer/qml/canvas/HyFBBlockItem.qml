pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls

/// @brief 功能块画布块
///
/// 在 HyFBCanvasItem 上显示单个功能块的视觉表示。
/// 包含名称、类型标签、事件端口（顶部/底部）和数据端口（左右两侧）。
/// 支持拖拽移动、选中高亮和端口锚点连接。
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    // ── 公共属性 ──
    property string fbName: "FB"
    property string fbTypeLabel: "BASIC"
    property color accentColor: tokens.pageAccentStrong
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color borderColor: tokens.pageSurfacePanelRaised
    property color selectionColor: tokens.colorAccent
    property color panelColor: tokens.shadowColorBase
    property string headingFont: "Segoe UI"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    // 端口数据 — 由 CanvasController 设置
    property var eventInputs: []
    property var eventOutputs: []
    property var dataInputs: []
    property var dataOutputs: []

    /// @brief Z 序值 — 由 HyFBCanvasItem 根据模型数据设置
    property int fbZ: 0
    /// @brief 在 HyFBCanvasItem 模型中的索引
    property int blockIndex: -1
    /// @brief 当前选中状态 — 由 HyFBCanvasItem 根据 selectedFBIndex 设置
    property bool isCurrent: false
    z: root.fbZ

    // 连接端口时发给 canvas 的信号
    signal portClicked(string portName, string portType, string direction, int portIndex)
    signal selectionRequested(int blockIndex)
    signal dragStarted(int blockIndex, real dragX, real dragY)
    /// @brief 用户请求删除此功能块
    signal deleteBlockRequested(string fbName)
    /// @brief 用户请求将此块置于顶层
    signal bringToFrontRequested(string fbName)
    /// @brief 用户请求将此块置于底层
    signal sendToBackRequested(string fbName)
    /// @brief 用户请求上移一层
    signal raiseLayerRequested(string fbName)
    /// @brief 用户请求下移一层
    signal lowerLayerRequested(string fbName)

    // ── 布局常量 ──
    readonly property real blockWidth: 160
    readonly property real blockHeight: contentColumn.implicitHeight + 24
    readonly property real portRadius: 5
    readonly property real portSize: 10

    width: blockWidth
    height: Math.max(blockHeight, 80)
    radius: 8
    color: root.panelColor
    border.width: 2
    border.color: mouseArea.containsMouse ? root.accentColor : root.borderColor

    // ── 选中指示器 ──
    Rectangle {
        anchors.fill: parent
        radius: parent.radius
        color: "transparent"
        border.width: root.isCurrent ? 2 : 0
        border.color: root.selectionColor
        opacity: root.isCurrent ? 1.0 : 0.0
        z: 1
    }

    // ── 内容 ──
    ColumnLayout {
        id: contentColumn
        anchors.fill: parent
        anchors.margins: 10
        spacing: 4

        // 标题行：名称 + 类型标签
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: root.fbName
                color: root.inkColor
                font.pixelSize: 12
                font.bold: true
                font.family: root.headingFont
                Layout.fillWidth: true
                elide: Text.ElideRight
            }

            Rectangle {
                implicitWidth: typeLabel.implicitWidth + 10
                implicitHeight: 18
                radius: 4
                color: Qt.rgba(0.13, 0.78, 0.59, 0.2)

                Text {
                    id: typeLabel
                    anchors.centerIn: parent
                    text: {
                        if (root.fbTypeLabel === "BASIC") return "基本"
                        if (root.fbTypeLabel === "COMPOSITE") return "复合"
                        if (root.fbTypeLabel === "SERVICE_INTERFACE") return "SIFB"
                        return root.fbTypeLabel
                    }
                    color: root.accentColor
                    font.pixelSize: 9
                    font.family: root.bodyFont
                }
            }
        }

        // 端口区域（事件端口在顶部，数据端口在两侧）
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: portRow.implicitHeight
            Layout.minimumHeight: 20

            RowLayout {
                id: portRow
                anchors.fill: parent
                spacing: 0

                // 左侧：数据输入端口
                Column {
                    Layout.alignment: Qt.AlignLeft | Qt.AlignVCenter
                    spacing: 2
                    Repeater {
                        model: root.dataInputs
                        delegate: FBPortAnchor {
                            required property var modelData
                            required property int index
                            portLabel: modelData.name || ""
                            portColor: tokens.pageAccentPrimary
                            side: "left"
                            bodyFont: root.bodyFont
                            mutedInkColor: root.mutedInkColor
                            onPortClicked: root.portClicked(modelData.name, "data", "input", index)
                        }
                    }
                }

                Item { Layout.fillWidth: true }

                // 右侧：数据输出端口
                Column {
                    Layout.alignment: Qt.AlignRight | Qt.AlignVCenter
                    spacing: 2
                    Repeater {
                        model: root.dataOutputs
                        delegate: FBPortAnchor {
                            required property var modelData
                            required property int index
                            portLabel: modelData.name || ""
                            portColor: tokens.chartSeries7
                            side: "right"
                            bodyFont: root.bodyFont
                            mutedInkColor: root.mutedInkColor
                            onPortClicked: root.portClicked(modelData.name, "data", "output", index)
                        }
                    }
                }
            }
        }

        // 事件端口（底部）
        Flow {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignBottom
            spacing: 4
            visible: root.eventInputs.length > 0 || root.eventOutputs.length > 0

            Repeater {
                model: root.eventInputs
                delegate: Rectangle {
                    id: eventInputDelegate
                    required property var modelData
                    required property int index
                    implicitWidth: eventLabel.implicitWidth + 14
                    implicitHeight: 18
                    radius: 3
                    color: Qt.rgba(0.13, 0.78, 0.59, 0.15)
                    border.width: 1
                    border.color: Qt.rgba(0.13, 0.78, 0.59, 0.3)

                    Text {
                        id: eventLabel
                        anchors.centerIn: parent
                        text: "▷ " + (eventInputDelegate.modelData.name || "")
                        color: root.accentColor
                        font.pixelSize: 8
                        font.family: root.monoFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.portClicked(
                            eventInputDelegate.modelData.name,
                            "event",
                            "input",
                            eventInputDelegate.index
                        )
                    }
                }
            }

            Repeater {
                model: root.eventOutputs
                delegate: Rectangle {
                    id: eventOutputDelegate
                    required property var modelData
                    required property int index
                    implicitWidth: eventLabel2.implicitWidth + 14
                    implicitHeight: 18
                    radius: 3
                    color: Qt.rgba(0.13, 0.78, 0.59, 0.15)
                    border.width: 1
                    border.color: Qt.rgba(0.13, 0.78, 0.59, 0.3)

                    Text {
                        id: eventLabel2
                        anchors.centerIn: parent
                        text: (eventOutputDelegate.modelData.name || "") + " ▷"
                        color: root.accentColor
                        font.pixelSize: 8
                        font.family: root.monoFont
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: root.portClicked(
                            eventOutputDelegate.modelData.name,
                            "event",
                            "output",
                            eventOutputDelegate.index
                        )
                    }
                }
            }
        }

        // ECC 状态显示（BASIC 类型）
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 16
            visible: root.fbTypeLabel === "BASIC"
            color: Qt.rgba(1, 1, 1, 0.04)
            radius: 3

            Text {
                anchors.centerIn: parent
                text: "ECC: " + (root.eventInputs.length > 0 ? root.eventInputs[0].name || "" : "—")
                color: root.mutedInkColor
                font.pixelSize: 8
                font.family: root.monoFont
            }
        }
    }

    // ── 交互 ──
    MouseArea {
        id: mouseArea
        anchors.fill: parent
        hoverEnabled: true
        drag.target: root
        drag.axis: Drag.XAndYAxis
        drag.smoothed: false
        cursorShape: Qt.OpenHandCursor

        onPressed: {
            root.selectionRequested(root.blockIndex)
            cursorShape = Qt.ClosedHandCursor
        }

        onReleased: {
            cursorShape = Qt.OpenHandCursor
            root.dragStarted(root.blockIndex, root.x, root.y)
        }

        onDoubleClicked: {
            // 选中并通知 canvas 显示属性
            root.selectionRequested(root.blockIndex)
        }
    }

    // ── 右键上下文菜单 ──
    MouseArea {
        id: rightClickArea
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        z: 2

        onClicked: function(mouse) {
            root.selectionRequested(root.blockIndex)
            contextMenu.popup(mouse.x, mouse.y)
        }
    }

    Menu {
        id: contextMenu

        MenuItem {
            text: "置于顶层"
            onTriggered: root.bringToFrontRequested(root.fbName)
        }
        MenuItem {
            text: "置于底层"
            onTriggered: root.sendToBackRequested(root.fbName)
        }
        MenuItem {
            text: "上移一层"
            onTriggered: root.raiseLayerRequested(root.fbName)
        }
        MenuItem {
            text: "下移一层"
            onTriggered: root.lowerLayerRequested(root.fbName)
        }
        MenuSeparator {}
        MenuItem {
            text: "删除块"
            onTriggered: root.deleteBlockRequested(root.fbName)
        }
    }

    // ── 端口锚点组件 ──
    component FBPortAnchor: Item {
        id: portItem
        property string portLabel: ""
        property string portColor: tokens.pageAccentPrimary
        property string side: "left"
        property string bodyFont: "Segoe UI"
        property color mutedInkColor: tokens.pageTextSecondary
        signal portClicked()

        implicitWidth: portLabel.length > 0 ? portDot.width + label.implicitWidth + 6 : portDot.width
        implicitHeight: 16

        RowLayout {
            anchors.fill: parent
            spacing: 3
            layoutDirection: portItem.side === "right" ? Qt.RightToLeft : Qt.LeftToRight

            Rectangle {
                id: portDot
                implicitWidth: 8
                implicitHeight: 8
                radius: 4
                color: portItem.portColor
                border.width: 1
                border.color: Qt.lighter(portItem.portColor, 1.3)
            }

            Text {
                id: label
                text: portItem.portLabel
                color: portItem.mutedInkColor
                font.pixelSize: 8
                font.family: portItem.bodyFont
                visible: portItem.portLabel.length > 0
            }
        }

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.CrossCursor
            onClicked: portItem.portClicked()
        }
    }
}
