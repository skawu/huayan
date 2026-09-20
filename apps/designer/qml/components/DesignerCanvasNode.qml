pragma ComponentBehavior: Bound
import QtQuick

// T6-1 提取：画布节点组件（原 HyDesignerWindow.qml 的 canvasNodeComponent）
import "../../../common/qml/theme" as SharedTokens
Rectangle {
    property var tokens: SharedTokens.HySharedDesignTokens {}
    id: node
    property string nodeId: ""
    property string nodeLabel: "Component"
    property string nodeKind: "indicator"
    property color nodeFill: tokens.colorAccent
    property int nodeZIndex: 0
    property bool nodeLocked: false
    property bool nodeVisible: true
    property var nodeData: ({})

    width: 140
    height: 92
    radius: 16
    color: Qt.lighter(nodeFill, 1.55)
    border.width: designerWindow.selectedItem === node ? 3 : 1
    border.color: designerWindow.selectedItem === node ? designerWindow.accent : Qt.darker(nodeFill, 1.15)
    z: nodeZIndex
    visible: nodeVisible

    Rectangle {
        anchors.fill: parent
        anchors.margins: -6
        radius: 20
        color: "transparent"
        border.width: designerWindow.selectedItem === node ? 2 : 0
        border.color: Qt.rgba(0.31, 0.7, 1.0, 0.55)
    }

    function syncLayer() {
        for (var i = 0; i < layerModel.count; ++i) {
            var entry = layerModel.get(i)
            if (entry.nodeId === node.nodeId) {
                layerModel.setProperty(i, "title", node.nodeLabel)
                layerModel.setProperty(i, "kind", node.nodeKind)
                layerModel.setProperty(i, "xPos", Math.round(node.x))
                layerModel.setProperty(i, "yPos", Math.round(node.y))
                layerModel.setProperty(i, "zPos", node.nodeZIndex)
                layerModel.setProperty(i, "isLocked", node.nodeLocked)
                layerModel.setProperty(i, "isVisible", node.nodeVisible)
                break
            }
        }
        node.nodeData.zIndex = node.nodeZIndex
        node.nodeData.locked = node.nodeLocked
        node.nodeData.visible = node.nodeVisible
    }

    function removeLayer() {
        for (var i = 0; i < layerModel.count; ++i) {
            if (layerModel.get(i).nodeId === node.nodeId) {
                layerModel.remove(i)
                break
            }
        }
        if (designerWindow.selectedItem === node) {
            designerWindow.selectedItem = null
        }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 14
        radius: 12
        color: node.nodeFill
        opacity: 0.15
    }

    Image {
        visible: (node.nodeData.properties && (node.nodeData.properties.assetSource || node.nodeData.properties.iconSource))
        anchors.right: parent.right
        anchors.rightMargin: 14
        anchors.top: parent.top
        anchors.topMargin: 14
        width: 40
        height: 40
        fillMode: Image.PreserveAspectFit
        smooth: true
        opacity: 0.9
        source: node.nodeData.properties ? (node.nodeData.properties.assetSource || node.nodeData.properties.iconSource || "") : ""
    }

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Rectangle {
            width: 42
            height: 6
            radius: 3
            color: node.nodeFill
        }

        Text {
            text: node.nodeLabel
            color: designerWindow.ink
            font.pixelSize: 16
            font.bold: true
        }

        Text {
            text: node.nodeKind
            color: tokens.pageTextDim
            font.pixelSize: 12
        }

        Text {
            visible: node.nodeData.properties && node.nodeData.properties.templateRole !== undefined
            text: node.nodeData.properties ? String(node.nodeData.properties.templateRole) : ""
            color: designerWindow.mutedInk
            font.pixelSize: 10
            font.family: designerWindow.bodyFont
        }
    }

    MouseArea {
        anchors.fill: parent
        cursorShape: Qt.OpenHandCursor
        enabled: currentTool === "select" && !node.nodeLocked
        drag.target: enabled ? parent : null
        drag.minimumX: 0
        drag.minimumY: 0
        drag.maximumX: canvasDropZoneRef.width - node.width
        drag.maximumY: canvasDropZoneRef.height - node.height

        onPressed: {
            designerWindow.selectCanvasItem(node, "Selected " + node.nodeLabel)
        }

        onPositionChanged: node.syncLayer()
        onReleased: {
            node.syncLayer()
            designerWindow.projectDirty = true
            designerWindow.saveCurrentPageState()
            designerWindow.statusMessage = "Placed " + node.nodeLabel + " at " + Math.round(node.x) + ", " + Math.round(node.y)
        }
        onDoubleClicked: {
            node.width = node.width === 140 ? 180 : 140
            node.height = node.height === 92 ? 108 : 92
            node.syncLayer()
            designerWindow.projectDirty = true
            designerWindow.saveCurrentPageState()
        }
    }

    Component.onCompleted: syncLayer()
    onXChanged: syncLayer()
    onYChanged: syncLayer()
}
