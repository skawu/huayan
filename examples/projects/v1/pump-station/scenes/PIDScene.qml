pragma ComponentBehavior: Bound

import QtQuick
import Huayan.Shared.Components.Process

/*!
    \qmltype PIDScene
    \inqmlmodule Huayan.Examples.Projects.V1.PumpStation.Scenes
    \brief 泵站 P&ID（工艺管道及仪表流程图）监控场景。

    从 pump-station-pid.json 加载泵站设备节点与管线数据，使用 HyPIDCanvas
    渲染完整的 P&ID 工艺图，包含设备状态着色、流向动画和数据覆盖层。

    节点类型：吸水井(tank)、排水泵(pump)、电动阀(valve)、手动阀(valve)、
    管道过滤器(filter)、电机(motor)、出水总阀(valve)。

    管线连接展示给水/排水/汇流路径，带介质颜色标识和流向动画。
*/
Item {
    id: root
    width: 800
    height: 600

    /* ----- background ----- */
    Rectangle {
        anchors.fill: parent
        color: "#1A1A1A"
    }

    /* ----- title bar ----- */
    Rectangle {
        id: titleBar
        anchors { top: parent.top; left: parent.left; right: parent.right }
        height: 32
        color: "#242424"

        Rectangle {
            anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
            height: 1
            color: "#3A3A3A"
        }

        Text {
            anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            text: "泵站压力流量监控 P&ID"
            color: "#E0E0E0"
            font.pixelSize: 13
            font.bold: true
        }

        Text {
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            text: qsTr("%1 × %2").arg(root.width).arg(root.height)
            color: "#666666"
            font.pixelSize: 10
        }
    }

    /* ----- P&ID canvas ----- */
    HyPIDCanvas {
        id: pidCanvas
        anchors {
            top: titleBar.bottom
            left: parent.left
            right: parent.right
            bottom: statusBar.top
            margins: 6
        }
        nodeSize: 44
        flowAnimationEnabled: true
        animationSpeed: 1.0
    }

    /* ----- status bar ----- */
    Rectangle {
        id: statusBar
        anchors { bottom: parent.bottom; left: parent.left; right: parent.right }
        height: 24
        color: "#242424"

        Rectangle {
            anchors { top: parent.top; left: parent.left; right: parent.right }
            height: 1
            color: "#3A3A3A"
        }

        Text {
            id: statusText
            anchors { left: parent.left; leftMargin: 12; verticalCenter: parent.verticalCenter }
            text: "初始化中..."
            color: "#888888"
            font.pixelSize: 10
        }

        Text {
            id: nodeCountText
            anchors { right: parent.right; rightMargin: 12; verticalCenter: parent.verticalCenter }
            text: ""
            color: "#666666"
            font.pixelSize: 10
        }
    }

    /* ----- data loading ----- */

    Component.onCompleted: loadSceneData()

    /*!
        Load and parse the pump-station-pid.json data file via XMLHttpRequest.
        On success, transforms JSON into HyPIDCanvas-compatible arrays and
        applies them to the canvas.
    */
    function loadSceneData() {
        var xhr = new XMLHttpRequest()
        xhr.open("GET", "pump-station-pid.json")
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 200 || xhr.status === 0) {
                    try {
                        var json = JSON.parse(xhr.responseText)
                        applySceneData(json)
                    } catch (e) {
                        statusText.text = "JSON 解析错误"
                        console.error("PIDScene: JSON parse error:", e)
                    }
                } else {
                    statusText.text = "加载失败 (HTTP " + xhr.status + ")"
                    console.error("PIDScene: failed to load JSON, HTTP", xhr.status)
                }
            }
        }
        xhr.send()
    }

    /*!
        Transform loaded JSON into HyPIDCanvas arrays.
        Handles: string ID → numeric index mapping, dataFields → data object,
        deviceStateIndex → deviceStateStore array.
    */
    function applySceneData(json) {
        if (!json || !json.nodes) {
            statusText.text = "无效数据"
            return
        }

        // ── Build node index map and node array ──
        var indexMap = {}
        var nodes = []

        for (var i = 0; i < json.nodes.length; i++) {
            var n = json.nodes[i]
            indexMap[n.id] = i

            // Convert dataFields string array to data object
            var data = {}
            if (n.dataFields) {
                for (var f = 0; f < n.dataFields.length; f++)
                    data["f" + f] = n.dataFields[f]
            }

            nodes.push({
                deviceType: n.type || "generic",
                x: n.x,
                y: n.y,
                label: n.label || "",
                data: data
            })
        }

        // ── Build edge array with numeric indices ──
        var edges = []
        if (json.edges) {
            for (var j = 0; j < json.edges.length; j++) {
                var e = json.edges[j]
                var fi = indexMap[e.from]
                var ti = indexMap[e.to]
                if (fi !== undefined && ti !== undefined) {
                    edges.push({
                        from: fi,
                        to: ti,
                        medium: e.medium || "water",
                        label: e.label || ""
                    })
                }
            }
        }

        // ── Build device state store ──
        var states = []
        for (var k = 0; k < json.nodes.length; k++)
            states.push(json.nodes[k].deviceStateIndex !== undefined
                        ? json.nodes[k].deviceStateIndex : 0)

        // ── Apply to canvas ──
        pidCanvas.nodes = nodes
        pidCanvas.edges = edges
        pidCanvas.deviceStateStore = states

        statusText.text = qsTr("已加载 · %1 个设备, %2 条管线")
            .arg(nodes.length).arg(edges.length)
        nodeCountText.text = qsTr("场景 %1 × %2")
            .arg(json.width || "?").arg(json.height || "?")
    }

    /* ----- hover info overlay (simple tooltip) ----- */
    Text {
        id: tooltip
        visible: false
        color: "#DDDDDD"
        font.pixelSize: 10
        style: Text.Outline
        styleColor: "#222222"
        padding: 6
        background: Rectangle {
            color: "#2A2A2A"
            radius: 3
            border { color: "#444444"; width: 1 }
        }
    }

    Connections {
        target: pidCanvas
        function onNodeClicked(index) {
            var n = pidCanvas.nodes[index]
            if (n) {
                tooltip.text = n.label || ("Node " + index)
                tooltip.x = Math.min(n.x + 20, root.width - tooltip.implicitWidth - 10)
                tooltip.y = Math.max(n.y - 30, 40)
                tooltip.visible = true

                // Auto-hide after 3 seconds
                hideTimer.restart()
            }
        }
    }

    Timer {
        id: hideTimer
        interval: 3000
        onTriggered: tooltip.visible = false
    }
}
