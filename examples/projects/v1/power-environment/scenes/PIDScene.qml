pragma ComponentBehavior: Bound

import QtQuick
import Huayan.Shared.Components.Process

/*!
    \qmltype PIDScene
    \inqmlmodule Huayan.Examples.PowerEnvironment
    \brief P&ID (Piping & Instrumentation Diagram) scene for power-environment
           baseline monitoring.

    Loads node/edge data from \c power-environment-pid.json, transforms it into
    the format expected by HyPIDCanvas, and renders the P&ID on a dark industrial
    background matching the Runtime page style.

    Device types not yet supported by HyPIDCanvas symbols (transformer, switchgear,
    heater, cooler) fall back to the generic circle-"?" renderer.
*/
Item {
    id: root
    width: 800
    height: 600

    // ── Dark industrial background ──
    Rectangle {
        id: background
        anchors.fill: parent
        color: "#0d1722"
    }

    // ── Subdued grid pattern for depth ──
    Rectangle {
        anchors.fill: parent
        color: "transparent"
        border.color: Qt.rgba(1, 1, 1, 0.015)
        border.width: 0

        Canvas {
            anchors.fill: parent
            opacity: 0.25
            onPaint: {
                var ctx = getContext("2d");
                var w = width;
                var h = height;
                ctx.clearRect(0, 0, w, h);
                ctx.strokeStyle = "#1a3450";
                ctx.lineWidth = 0.5;

                var spacing = 40;
                for (var x = 0; x < w; x += spacing) {
                    ctx.beginPath();
                    ctx.moveTo(x, 0);
                    ctx.lineTo(x, h);
                    ctx.stroke();
                }
                for (var y = 0; y < h; y += spacing) {
                    ctx.beginPath();
                    ctx.moveTo(0, y);
                    ctx.lineTo(w, y);
                    ctx.stroke();
                }
            }
        }
    }

    // ── Scene title ──
    Text {
        id: titleText
        anchors.top: parent.top
        anchors.topMargin: 8
        anchors.horizontalCenter: parent.horizontalCenter
        text: "配电与环境状态监控 P&ID"
        font.pixelSize: 14
        font.bold: true
        color: "#8aabca"
        opacity: 0.7
        z: 10
    }

    // ── PID Canvas ──
    HyPIDCanvas {
        id: pidCanvas
        anchors.fill: parent
        anchors.topMargin: 28
        anchors.leftMargin: 8
        anchors.rightMargin: 8
        anchors.bottomMargin: 8

        nodes: []
        edges: []
        deviceStateStore: []
        nodeSize: 44
        flowAnimationEnabled: true
        animationSpeed: 1.0
    }

    // ── Loading status indicator ──
    Text {
        id: statusText
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 8
        anchors.right: parent.right
        anchors.rightMargin: 12
        text: "加载中…"
        font.pixelSize: 10
        color: "#4a6a8a"
        z: 10
    }

    // ════════════════════════════════════════════════════════════════
    //  JSON loading & data transformation
    // ════════════════════════════════════════════════════════════════

    /*!
        Loads and parses \c power-environment-pid.json, then transforms the data
        into HyPIDCanvas-compatible format and applies it to the canvas.
    */
    function loadPIDData() {
        var xhr = new XMLHttpRequest();
        xhr.open("GET", "power-environment-pid.json");
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 0 || xhr.status === 200) {
                    try {
                        var data = JSON.parse(xhr.responseText);
                        transformAndApply(data);
                    } catch (e) {
                        console.error("PIDScene: JSON parse error", e);
                        statusText.text = "JSON 解析失败";
                    }
                } else {
                    console.error("PIDScene: Failed to load JSON —", xhr.status);
                    statusText.text = "数据加载失败 (" + xhr.status + ")";
                }
            }
        };
        xhr.send();
    }

    /*!
        Transforms raw JSON data into the node/edge format expected by HyPIDCanvas
        and applies it to the canvas properties.

        JSON field mappings:
          - type           → deviceType
          - dataFields[]   → data { key: value }  (parsing "key: value" strings)
          - deviceStateIndex → deviceStateStore[index]
          - edges.from/to (string IDs) → integer indices via id→index lookup
    */
    function transformAndApply(data) {
        if (!data || !data.nodes || !data.edges) {
            console.error("PIDScene: Invalid data — missing nodes or edges");
            statusText.text = "数据格式无效";
            return;
        }

        // Build id → index lookup
        var idToIndex = ({});
        for (var i = 0; i < data.nodes.length; i++) {
            idToIndex[data.nodes[i].id] = i;
        }

        // Transform nodes & build deviceStateStore
        var transformedNodes = [];
        var stateStore = [];
        for (var j = 0; j < data.nodes.length; j++) {
            var src = data.nodes[j];

            // Parse dataFields string array → data key/value object
            var dataObj = ({});
            if (src.dataFields) {
                for (var k = 0; k < src.dataFields.length; k++) {
                    var field = src.dataFields[k];
                    var colonIdx = field.indexOf(":");
                    if (colonIdx > 0) {
                        var key = field.substring(0, colonIdx).trim();
                        var value = field.substring(colonIdx + 1).trim();
                        dataObj[key] = value;
                    }
                }
            }

            transformedNodes.push({
                deviceType: src.type,
                x: src.x,
                y: src.y,
                label: src.label,
                data: dataObj
            });

            stateStore.push(src.deviceStateIndex !== undefined ? src.deviceStateIndex : 0);
        }

        // Transform edges (string IDs → integer indices)
        var transformedEdges = [];
        for (var m = 0; m < data.edges.length; m++) {
            var e = data.edges[m];
            var fromIdx = idToIndex[e.from];
            var toIdx = idToIndex[e.to];
            if (fromIdx === undefined || toIdx === undefined) {
                console.warn("PIDScene: Edge references unknown node ID", e.from, e.to);
                continue;
            }
            transformedEdges.push({
                from: fromIdx,
                to: toIdx,
                medium: e.medium,
                label: e.label
            });
        }

        // Apply transformed data to canvas
        pidCanvas.nodes = transformedNodes;
        pidCanvas.edges = transformedEdges;
        pidCanvas.deviceStateStore = stateStore;

        var nodeCount = transformedNodes.length;
        var edgeCount = transformedEdges.length;
        console.log("PIDScene: loaded", nodeCount, "nodes,", edgeCount, "edges");
        statusText.text = nodeCount + " 设备 · " + edgeCount + " 管路 已加载";
    }

    Component.onCompleted: {
        loadPIDData();
    }
}
