pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

/// @brief 功能块画布
///
/// 功能块编辑的主画布区域。包含：
/// - 网格背景（20px 网格，支持吸附）
/// - HyFBBlockItem 列表（功能块实例）
/// - HyConnectionLine 覆盖层（连接线绘制）
/// - Drag & Drop 接入（从 HyFBComponentLibPanel 拖入新 FB）
/// - 拖拽连接预览线（从端口拖出连线）
/// - 右键菜单（删除选中、清空画布）
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    // ── 公共属性 ──
    property var controller: null

    property color panelColor: tokens.pageSurfaceDeep
    property color panelSoftColor: tokens.shadowColorBase
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color selectionColor: tokens.colorAccent
    property color gridColor: Qt.rgba(0.14, 0.26, 0.42, 0.4)
    property color canvasBackgroundColor: tokens.pageSurfaceDeep
    property string headingFont: "Segoe UI"
    property string bodyFont: "Segoe UI"
    property string monoFont: "Cascadia Mono"

    // ── 网格配置 ──
    property int gridSize: 20
    property bool gridVisible: true
    property bool snapToGridEnabled: true
    readonly property real canvasWidth: 4000
    readonly property real canvasHeight: 3000

    color: root.canvasBackgroundColor
    clip: true
    focus: true

    Keys.onPressed: function(event) {
        if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) {
            root.deleteSelected()
            event.accepted = true
        } else if ((event.modifiers & Qt.ControlModifier) && event.key === Qt.Key_Z) {
            if (event.modifiers & Qt.ShiftModifier) {
                // Ctrl+Shift+Z → Redo
                if (root.controller) root.controller.redo()
            } else {
                // Ctrl+Z → Undo
                if (root.controller) root.controller.undo()
            }
            event.accepted = true
        }
    }

    // ── 内部状态 ──
    property var fbModel: []            // ListModel-like: [{fbName, fbType, x, y, eventInputs, eventOutputs, dataInputs, dataOutputs}]
    property var connectionModel: []    // [{type, x1, y1, x2, y2, sourceBlock, sourcePort, targetBlock, targetPort}]
    property int selectedFBIndex: -1
    property int selectedConnectionIndex: -1

    // 拖拽连接状态
    property bool isDraggingConnection: false
    property real dragConnX1: 0
    property real dragConnY1: 0
    property real dragConnX2: 0
    property real dragConnY2: 0
    property string dragConnSourceBlock: ""
    property string dragConnSourcePort: ""

    signal fbSelected(int index)
    signal fbDeselected()
    signal connectionAdded(string sourceBlock, string sourcePort, string targetBlock, string targetPort, string type)
    signal connectionRemoved(int index)
    signal fbMoved(int index, real newX, real newY)
    signal fbAdded(string fbName, string fbType, real x, real y)
    signal fbRemoved(int index)
    signal clearCanvasRequested()

    // ── 从数据加载 ──
    function loadFromData(functionBlocks, connections) {
        root.clearCanvas()

        for (var i = 0; i < functionBlocks.length; i++) {
            var fb = functionBlocks[i]
            root.fbModel.push({
                fbName: fb.fbName || "",
                fbType: fb.fbType || "BASIC",
                x: fb.x || 0,
                y: fb.y || 0,
                eventInputs: fb.eventInputs || [],
                eventOutputs: fb.eventOutputs || [],
                dataInputs: fb.dataInputs || [],
                dataOutputs: fb.dataOutputs || []
            })
        }

        for (var j = 0; j < connections.length; j++) {
            var conn = connections[j]
            root.connectionModel.push({
                type: conn.type || "event",
                x1: conn.x1 || 0,
                y1: conn.y1 || 0,
                x2: conn.x2 || 0,
                y2: conn.y2 || 0,
                sourceBlock: conn.sourceBlock || "",
                sourcePort: conn.sourcePort || "",
                targetBlock: conn.targetBlock || "",
                targetPort: conn.targetPort || ""
            })
        }

        root.fbModel = root.fbModel  // trigger binding
        root.connectionModel = root.connectionModel  // trigger binding
    }

    // ── Snapping ──
    function snapToGrid(value) {
        if (!root.snapToGridEnabled) return value
        return Math.round(value / root.gridSize) * root.gridSize
    }

    // ── 添加功能块 ──
    function addFunctionBlock(fbName, fbType, eventInputs, eventOutputs, dataInputs, dataOutputs) {
        // Place at center of visible area with random offset
        var cx = Math.max(100, flickable.contentX + root.width / 2 - 80)
        var cy = Math.max(100, flickable.contentY + root.height / 2 - 40)
        cx = root.snapToGrid(cx + Math.random() * 100 - 50)
        cy = root.snapToGrid(cy + Math.random() * 60 - 30)

        var entry = {
            fbName: fbName,
            fbType: fbType || "BASIC",
            x: cx,
            y: cy,
            eventInputs: eventInputs || [],
            eventOutputs: eventOutputs || [],
            dataInputs: dataInputs || [],
            dataOutputs: dataOutputs || []
        }
        root.fbModel.push(entry)
        root.fbModel = root.fbModel  // trigger binding
        root.fbAdded(fbName, fbType || "BASIC", cx, cy)
    }

    // ── 添加连接（通过控制器，支持撤销）──
    function addConnection(sourceBlock, sourcePort, targetBlock, targetPort, connType) {
        if (root.controller) {
            root.controller.addConnection(sourceBlock, sourcePort, targetBlock, targetPort, connType || "event")
        } else {
            // Fallback: 直接添加到模型（无撤销支持）
            var srcIdx = -1, tgtIdx = -1
            for (var i = 0; i < root.fbModel.length; i++) {
                if (root.fbModel[i].fbName === sourceBlock) srcIdx = i
                if (root.fbModel[i].fbName === targetBlock) tgtIdx = i
            }
            if (srcIdx < 0 || tgtIdx < 0) return

            var srcBlock = root.fbModel[srcIdx]
            var tgtBlock = root.fbModel[tgtIdx]

            var srcPortY = srcBlock.y + 50
            var tgtPortY = tgtBlock.y + 50
            var srcPortX = srcBlock.x + 160
            var tgtPortX = tgtBlock.x

            var conn = {
                type: connType || "event",
                x1: srcPortX,
                y1: srcPortY,
                x2: tgtPortX,
                y2: tgtPortY,
                sourceBlock: sourceBlock,
                sourcePort: sourcePort,
                targetBlock: targetBlock,
                targetPort: targetPort
            }
            root.connectionModel.push(conn)
            root.connectionModel = root.connectionModel
            root.connectionAdded(sourceBlock, sourcePort, targetBlock, targetPort, connType || "event")
        }
    }

    // ── 通过控制器删除功能块（支持撤销）──
    function deleteBlock(fbName) {
        if (!fbName || fbName.length === 0) return

        // Call controller for undoable deletion (pushes RemoveFBCommand)
        // RemoveFBCommand handles both FB removal and associated connection removal
        if (root.controller) {
            root.controller.removeFunctionBlock(fbName)
        }

        root.selectedFBIndex = -1
        root.fbDeselected()
    }

    // ── 删除选中（兼容旧调用）──
    function deleteSelected() {
        if (root.selectedFBIndex >= 0 && root.selectedFBIndex < root.fbModel.length) {
            root.deleteBlock(root.fbModel[root.selectedFBIndex].fbName)
        }
    }

    // ── 清空画布 ──
    function clearCanvas() {
        root.fbModel = []
        root.connectionModel = []
        root.selectedFBIndex = -1
        root.selectedConnectionIndex = -1
        root.clearCanvasRequested()
    }

    // ── 使用 Canvas 绘制网格 ──
    Canvas {
        id: gridCanvas
        anchors.fill: parent
        z: 0
        visible: root.gridVisible

        onPaint: {
            var ctx = getContext("2d")
            ctx.reset()

            // Draw grid
            ctx.strokeStyle = root.gridColor
            ctx.lineWidth = 0.5

            var offsetX = flickable.contentX % root.gridSize
            var offsetY = flickable.contentY % root.gridSize

            // Vertical lines
            for (var vx = -offsetX; vx < root.width + root.gridSize; vx += root.gridSize) {
                ctx.beginPath()
                ctx.moveTo(vx, 0)
                ctx.lineTo(vx, root.height)
                ctx.stroke()
            }

            // Horizontal lines
            for (var hy = -offsetY; hy < root.height + root.gridSize; hy += root.gridSize) {
                ctx.beginPath()
                ctx.moveTo(0, hy)
                ctx.lineTo(root.width, hy)
                ctx.stroke()
            }
        }

        Connections {
            target: flickable
            function onContentXChanged() { gridCanvas.requestPaint() }
            function onContentYChanged() { gridCanvas.requestPaint() }
        }

        Connections {
            target: root
            function onGridSizeChanged() { gridCanvas.requestPaint() }
            function onGridVisibleChanged() { gridCanvas.requestPaint() }
        }
    }

    // ── Flickable 画布 ──
    Flickable {
        id: flickable
        anchors.fill: parent
        contentWidth: root.canvasWidth
        contentHeight: root.canvasHeight
        interactive: true
        boundsBehavior: Flickable.StopAtBounds
        flickDeceleration: 1500
        z: 1

        // ── FB Block 列表 ──
        Repeater {
            model: root.fbModel

            delegate: HyFBBlockItem {
                required property var modelData
                required property int index

                x: modelData.x
                y: modelData.y
                fbName: modelData.fbName
                fbTypeLabel: modelData.fbType
                eventInputs: modelData.eventInputs
                eventOutputs: modelData.eventOutputs
                dataInputs: modelData.dataInputs
                dataOutputs: modelData.dataOutputs
                fbZ: modelData.z !== undefined ? modelData.z : index
                blockIndex: index
                accentColor: root.accentColor
                inkColor: root.inkColor
                mutedInkColor: root.mutedInkColor
                borderColor: root.borderColor
                selectionColor: root.selectionColor
                panelColor: root.panelSoftColor
                headingFont: root.headingFont
                bodyFont: root.bodyFont
                monoFont: root.monoFont

                isCurrent: root.selectedFBIndex === index

                onSelectionRequested: function(blockIndex) {
                    root.selectedFBIndex = blockIndex
                    root.fbSelected(blockIndex)
                }

                onPortClicked: function(portName, portType, direction, portIndex) {
                    // Start drag-connection workflow
                    var blockX = root.fbModel[index].x
                    var blockY = root.fbModel[index].y
                    // Port position depends on direction
                    var portX, portY
                    if (direction === "output") {
                        portX = blockX + 160  // right side
                    } else {
                        portX = blockX       // left side
                    }
                    portY = blockY + 50 + portIndex * 18

                    if (!root.isDraggingConnection) {
                        root.isDraggingConnection = true
                        root.dragConnX1 = portX
                        root.dragConnY1 = portY
                        root.dragConnX2 = portX
                        root.dragConnY2 = portY
                    } else {
                        // Complete connection if different block
                        if (root.dragConnSourceBlock !== modelData.fbName) {
                            root.addConnection(
                                root.dragConnSourceBlock,
                                root.dragConnSourcePort,
                                modelData.fbName,
                                portName,
                                portType === "event" ? "event" : "data"
                            )
                        }
                        root.isDraggingConnection = false
                    }
                    root.dragConnSourceBlock = modelData.fbName
                    root.dragConnSourcePort = portName
                }

                onDragStarted: function(blockIndex, dragX, dragY) {
                    if (blockIndex >= 0 && blockIndex < root.fbModel.length) {
                        root.fbModel[blockIndex].x = root.snapToGrid(dragX)
                        root.fbModel[blockIndex].y = root.snapToGrid(dragY)
                        root.fbModel = root.fbModel
                        root.fbMoved(blockIndex, root.fbModel[blockIndex].x, root.fbModel[blockIndex].y)
                    }
                }

                onDeleteBlockRequested: function(fbName) {
                    root.deleteBlock(fbName)
                }

                onBringToFrontRequested: function(fbName) {
                    if (root.controller) {
                        root.controller.bringToFront(fbName)
                    }
                }

                onSendToBackRequested: function(fbName) {
                    if (root.controller) {
                        root.controller.sendToBack(fbName)
                    }
                }

                onRaiseLayerRequested: function(fbName) {
                    if (root.controller) {
                        root.controller.raiseLayer(fbName)
                    }
                }

                onLowerLayerRequested: function(fbName) {
                    if (root.controller) {
                        root.controller.lowerLayer(fbName)
                    }
                }
            }
        }

        // ── Connection lines layer ──
        Repeater {
            model: root.connectionModel

            delegate: HyConnectionLine {
                required property var modelData
                required property int index

                x1: modelData.x1
                y1: modelData.y1
                x2: modelData.x2
                y2: modelData.y2
                connectionType: modelData.type
                sourceBlockName: modelData.sourceBlock || ""
                sourcePortName: modelData.sourcePort || ""
                targetBlockName: modelData.targetBlock || ""
                targetPortName: modelData.targetPort || ""
                accentColor: root.accentColor
                inkColor: root.inkColor
                selectionColor: root.selectionColor

                onDeleteRequested: {
                    if (root.controller) {
                        root.controller.removeConnection(index)
                    } else {
                        root.connectionModel.splice(index, 1)
                        root.connectionModel = root.connectionModel
                        root.connectionRemoved(index)
                    }
                }
            }
        }

        // ── Drag-connect preview line ──
        HyConnectionLine {
            visible: root.isDraggingConnection
            x1: root.dragConnX1
            y1: root.dragConnY1
            x2: root.dragConnX2
            y2: root.dragConnY2
            isPreview: true
            z: 10
        }
    }

    // ── 拖拽状态下跟随鼠标 ──
    MouseArea {
        anchors.fill: parent
        enabled: root.isDraggingConnection
        z: 10
        acceptedButtons: Qt.LeftButton
        hoverEnabled: true
        propagateComposedEvents: true

        onPositionChanged: function(mouse) {
            root.dragConnX2 = flickable.contentX + mouse.x
            root.dragConnY2 = flickable.contentY + mouse.y
        }

        onClicked: function(mouse) {
            root.isDraggingConnection = false
        }
    }

    // ── 拖放接受区域 ──
    DropArea {
        id: dropArea
        anchors.fill: parent
        z: 5

        keys: ["application/x-fb-component"]

        onEntered: function(drag) {
            drag.accepted = true
        }

        onDropped: function(drop) {
            var fbData = drop.getDataAsString("application/x-fb-component")
            if (fbData) {
                try {
                    var fbInfo = JSON.parse(fbData)
                    root.addFunctionBlock(
                        fbInfo.name || "FB",
                        fbInfo.fbType || "BASIC",
                        fbInfo.eventInputs || [],
                        fbInfo.eventOutputs || [],
                        fbInfo.dataInputs || [],
                        fbInfo.dataOutputs || []
                    )
                } catch (e) {
                    console.warn("HyFBCanvasItem: invalid drag data", e)
                }
            }
        }
    }

    // ── 右键上下文菜单 ──
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.RightButton
        z: 5
        onClicked: function(mouse) {
            contextMenu.popup(mouse.x + flickable.contentX, mouse.y + flickable.contentY)
        }
    }

    Menu {
        id: contextMenu
        x: 0; y: 0

        MenuItem {
            text: "删除选中"
            enabled: root.selectedFBIndex >= 0
            onTriggered: root.deleteSelected()
        }
        MenuItem {
            text: "全选"
            onTriggered: {
                if (root.fbModel.length > 0) {
                    root.selectedFBIndex = 0
                }
            }
        }
        MenuSeparator {}
        MenuItem {
            text: "清空画布"
            onTriggered: {
                if (root.controller) {
                    root.controller.clearAll()
                } else {
                    root.clearCanvas()
                }
            }
        }
    }

    // ── 空状态提示 ──
    Column {
        anchors.centerIn: parent
        visible: root.fbModel.length === 0
        spacing: 8
        z: 1

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "◈"
            color: root.mutedInkColor
            font.pixelSize: 36
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "功能块画布"
            color: root.mutedInkColor
            font.pixelSize: 14
            font.bold: true
            font.family: root.headingFont
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            text: "从左侧组件库拖入功能块，或右键使用菜单"
            color: root.mutedInkColor
            font.pixelSize: 11
            font.family: root.bodyFont
        }
    }

    // ── 控制器数据同步 ──
    Connections {
        target: root.controller
        function onFunctionBlocksChanged() {
            root.fbModel = root.controller.functionBlocks || []
            if (root.selectedFBIndex >= root.fbModel.length) {
                root.selectedFBIndex = -1
            }
        }
        function onConnectionsChanged() {
            root.connectionModel = root.controller.connections || []
        }
    }
}
