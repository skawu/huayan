pragma ComponentBehavior: Bound

import QtQuick
import Huayan.Shared.Components.Process

/*!
    \qmltype PIDScene
    \brief Conveyor-line P&ID (piping & instrumentation diagram) monitoring scene.

    Loads \c conveyor-line-pid.json and renders the full piping & instrumentation
    diagram via \l HyPIDCanvas. The scene includes crushers, conveyor belts,
    vibrating screens, ball mills, magnetic separators, and motors connected by
    material flow pipes with animated flow indication.

    Device-type mapping (conveyor-line → P&ID symbol):
    \list
    \li belt       → conveyor (belt conveyor symbol)
    \li motor      → motor    (motor symbol with "M")
    \li crusher    → generic  (fallback symbol)
    \li screen     → generic  (fallback symbol)
    \li mill       → generic  (fallback symbol)
    \li separator  → generic  (fallback symbol)
    \endlist

    Node states from \c deviceStateIndex map to \l HyPIDCanvas::deviceStateStore
    for state-colored device symbols (0=normal, 1=offline, 2=alarm, 3=warning).
*/
Item {
    id: root
    width: 800
    height: 600

    /* ----- Data model (populated from JSON) ----- */

    property var pidNodes: []
    property var pidEdges: []
    property var pidDeviceStates: []

    readonly property string jsonPath: Qt.resolvedUrl("conveyor-line-pid.json")

    /* ----- Appearance ----- */

    // Dark background
    Rectangle {
        anchors.fill: parent
        color: "#1E1E1E"
    }

    // Title bar
    Rectangle {
        id: titleBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 32
        color: "#2D2D2D"
        z: 1

        Text {
            anchors.centerIn: parent
            text: "输送线 / 转载 / 破碎联动监控  P&ID"
            font.pixelSize: 13
            font.bold: true
            color: "#CCCCCC"
        }
    }

    // P&ID Canvas
    HyPIDCanvas {
        id: pidCanvas
        anchors.top: titleBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: statusBar.top
        anchors.margins: 4

        nodes: pidNodes
        edges: pidEdges
        deviceStateStore: pidDeviceStates
        flowAnimationEnabled: true
        animationSpeed: 1.0
        nodeSize: 44

        onNodeClicked: function(index) {
            var node = pidNodes[index]
            console.log("PID node clicked:", index, node ? node.label : "")
        }
    }

    // Status bar
    Rectangle {
        id: statusBar
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 22
        color: "#2D2D2D"

        Text {
            id: statusText
            anchors.centerIn: parent
            text: "conveyor-line P&ID loading..."
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading & transformation ----- */

    Component.onCompleted: loadPIDData()

    /*!
        Load and parse \c conveyor-line-pid.json via XMLHttpRequest.
        On success, transforms JSON into HyPIDCanvas-compatible arrays and
        applies them to the canvas.
    */
    function loadPIDData() {
        var xhr = new XMLHttpRequest()
        xhr.open("GET", jsonPath, true)
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 0 || xhr.status === 200) {
                    try {
                        var raw = JSON.parse(xhr.responseText)

                        // Build node index map from string IDs
                        var nodeMap = {}
                        var nodes = []
                        var states = []

                        for (var i = 0; i < raw.nodes.length; i++) {
                            var n = raw.nodes[i]
                            nodeMap[n.id] = i

                            // Convert dataFields string array to data object
                            var dataObj = {}
                            if (n.dataFields && n.dataFields.length > 0) {
                                for (var d = 0; d < n.dataFields.length; d++) {
                                    dataObj["f" + d] = n.dataFields[d]
                                }
                            }

                            nodes.push({
                                deviceType: mapDeviceType(n.type),
                                x: n.x,
                                y: n.y,
                                label: n.label,
                                data: dataObj
                            })

                            states.push(n.deviceStateIndex !== undefined ? n.deviceStateIndex : 0)
                        }

                        // Transform edges: string IDs → numeric indices
                        var edges = []
                        for (var e = 0; e < raw.edges.length; e++) {
                            var edge = raw.edges[e]
                            var fromIdx = nodeMap[edge.from]
                            var toIdx = nodeMap[edge.to]
                            if (fromIdx !== undefined && toIdx !== undefined) {
                                edges.push({
                                    from: fromIdx,
                                    to: toIdx,
                                    medium: edge.medium || "",
                                    label: edge.label || ""
                                })
                            }
                        }

                        pidNodes = nodes
                        pidEdges = edges
                        pidDeviceStates = states

                        statusText.text = "已加载: " + nodes.length + " 设备, " + edges.length + " 管道"
                    } catch (err) {
                        statusText.text = "JSON 解析错误"
                        statusText.color = "#FF5252"
                        console.error("PID JSON parse error:", err)
                    }
                } else {
                    statusText.text = "加载失败: HTTP " + xhr.status
                    statusText.color = "#FF5252"
                }
            }
        }
        xhr.onerror = function() {
            statusText.text = "无法加载 PID 数据文件"
            statusText.color = "#FF5252"
        }
        xhr.send()
    }

    /*!
        Map conveyor-line device types to HyPIDCanvas P&ID symbols.
        \a type Raw device type from JSON.
        \return HyPIDCanvas-compatible deviceType string.
    */
    function mapDeviceType(type) {
        switch (type) {
        case "belt":       return "conveyor"
        case "motor":      return "motor"
        case "crusher":    // fall through to generic
        case "screen":     // fall through to generic
        case "mill":       // fall through to generic
        case "separator":  // fall through to generic
        default:           return "generic"
        }
    }
}
