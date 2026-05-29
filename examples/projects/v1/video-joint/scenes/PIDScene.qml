pragma ComponentBehavior: Bound

import QtQuick
import "../../../../../shared/qml/components/process"

/*!
    \qmltype PIDScene
    \brief P&ID scene for the video-joint baseline project.

    Loads topology data from \c video-joint-pid.json and renders it through
    HyPIDCanvas with state-colored device symbols, animated pipe flows,
    and data overlay labels.

    Device-type mapping (video-surveillance → P&ID symbol):
      camera  → sensor   (observation / detection)
      server  → motor    (processing unit)
      monitor → gauge    (display / indicator)
      storage → tank     (storage vessel)
      alarm   → sensor   (alert / detection)

    Medium mapping (pipe colours):
      video  → blue  (water medium)
      data   → brown (material medium)
      signal → cyan  (air medium)
*/

Item {
    id: root

    /* ----- public size (800x600 typical Runtime page) ----- */
    width:  800
    height: 600

    // ── Dark industrial background ──
    Rectangle {
        anchors.fill: parent
        color: "#1a1d23"
    }

    // ── JSON data model ──
    property var __pidData: ({})
    property var hyNodes: []
    property var hyEdges: []
    property var hyStates: []

    Component.onCompleted: __loadPidData()

    /*! Load and parse video-joint-pid.json via qrc resource. */
    function __loadPidData() {
        var xhr = new XMLHttpRequest()
        xhr.open("GET", "qrc:/examples/projects/v1/video-joint/scenes/video-joint-pid.json")
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 200) {
                    __pidData = JSON.parse(xhr.responseText)
                    __transformData()
                } else {
                    console.warn("PIDScene: failed to load PID data –", xhr.status, xhr.statusText)
                }
            }
        }
        xhr.send()
    }

    /*! Transform raw JSON into HyPIDCanvas-compatible arrays. */
    function __transformData() {
        var data = __pidData
        if (!data || !data.nodes || data.nodes.length === 0) {
            console.warn("PIDScene: empty or invalid PID data")
            return
        }

        // Build id → index lookup
        var idMap = {}
        var nodesOut = []
        var statesOut = []

        for (var i = 0; i < data.nodes.length; i++) {
            var src = data.nodes[i]
            idMap[src.id] = i

            // Convert dataFields ["k: v", …] → {k: v, …}
            var dataObj = {}
            if (src.dataFields) {
                for (var f = 0; f < src.dataFields.length; f++) {
                    var pos = src.dataFields[f].indexOf(": ")
                    if (pos > 0) {
                        var key = src.dataFields[f].substring(0, pos)
                        var val = src.dataFields[f].substring(pos + 2)
                        dataObj[key] = val
                    } else {
                        dataObj["#" + f] = src.dataFields[f]
                    }
                }
            }

            nodesOut.push({
                deviceType:   __typeToSymbol(src.type),
                x:            src.x,
                y:            src.y,
                label:        src.label,
                data:         dataObj
            })

            statesOut.push(src.deviceStateIndex !== undefined ? src.deviceStateIndex : 0)
        }

        // Convert edge from/to string IDs to numeric indices
        var edgesOut = []
        if (data.edges) {
            for (var e = 0; e < data.edges.length; e++) {
                var edge = data.edges[e]
                var fi = idMap[edge.from]
                var ti = idMap[edge.to]
                if (fi !== undefined && ti !== undefined) {
                    edgesOut.push({
                        from:   fi,
                        to:     ti,
                        medium: __mapMedium(edge.medium),
                        label:  edge.label || ""
                    })
                }
            }
        }

        hyNodes = nodesOut
        hyEdges = edgesOut
        hyStates = statesOut
    }

    /*! Map video-surveillance device types to HyPIDCanvas P&ID symbols. */
    function __typeToSymbol(type) {
        switch (type) {
        case "camera":  return "sensor"
        case "server":  return "motor"
        case "monitor": return "gauge"
        case "storage": return "tank"
        case "alarm":   return "sensor"
        default:        return "generic"
        }
    }

    /*! Map video-joint medium types to HyPIDCanvas built-in mediums
        so pipes render with meaningful colours instead of gray fallback. */
    function __mapMedium(medium) {
        switch (medium) {
        case "video":  return "water"     // blue — visual stream
        case "data":   return "material"  // brown — data storage
        case "signal": return "air"       // cyan — signalling/events
        default:       return medium || ""
        }
    }

    // ════════════════════════════════════════════════════════════════
    //  HyPIDCanvas — P&ID rendering engine
    // ════════════════════════════════════════════════════════════════

    HyPIDCanvas {
        id: pidCanvas
        anchors.fill: parent
        anchors.margins: 16

        nodes:             root.hyNodes
        edges:             root.hyEdges
        deviceStateStore:  root.hyStates
        flowAnimationEnabled: true
        animationSpeed:    1.0
        nodeSize:          48

        onNodeClicked: function(index) {
            var n = hyNodes[index]
            if (n) console.log("PIDScene: nodeClicked –", n.label)
        }
    }
}
