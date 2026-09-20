pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyPIDCanvas
    \inqmlmodule Huayan.Shared.Components.Process
    \brief Canvas-based generic P&ID (Piping & Instrumentation Diagram) rendering engine.

    Renders a full piping and instrumentation diagram from node/edge data models.
    Draws state-colored device symbols, pipe bezier connections with animated
    flow dots, data overlay labels, and provides node-click hit detection.

    Usage:
    \code
    HyPIDCanvas {
        anchors.fill: parent
        nodes: [
            { deviceType: "pump", x: 100, y: 200, label: "P-101",
              data: { flowRate: 50, pressure: 1.2 } },
            { deviceType: "valve", x: 320, y: 200, label: "V-101",
              data: { opening: 75 } }
        ]
        edges: [
            { from: 0, to: 1, medium: "water", label: "DN100" }
        ]
        deviceStateStore: [0, 0]
        onNodeClicked: function(index) { console.log("Node", index, "clicked"); }
    }
    \endcode

    \sa HyPipeConnector, HyPump
*/
Item {
    id: root

    /* ----- public properties ----- */

    /// Array of node objects. Each node: \{ deviceType: string, x: real, y: real,
    /// label: string, data: Object \}
    property var nodes: []

    /// Array of edge objects. Each edge: \{ from: int, to: int, medium: string,
    /// label: string \}
    property var edges: []

    /// Array of device state values (0=normal, 1=offline, 2=alarm, 3=warning)
    /// indexed by node position.
    property var deviceStateStore: []

    /// Enable/disable flow animation along pipe edges.
    property bool flowAnimationEnabled: true

    /// Animation speed multiplier (1.0 = normal). Larger values are faster.
    property real animationSpeed: 1.0

    /// Diameter of each device node in pixels.
    property real nodeSize: 44

    /// Emitted when a node icon is clicked. \a index is the position in \l nodes.
    signal nodeClicked(int index)

    /* ----- internal ----- */

    // State colors: 0=normal, 1=offline, 2=alarm, 3=warning
    readonly property var __stateColors: [
        "#00FF7F",   // 0 normal
        "#808080",   // 1 offline
        "#FF0000",   // 2 alarm
        "#FFA500"    // 3 warning
    ]

    // Lighter fill tints per state (for device icon backgrounds)
    readonly property var __stateBgColors: [
        "#E8FFE8",   // 0 normal
        "#F0F0F0",   // 1 offline
        "#FFE8E8",   // 2 alarm
        "#FFF8E0"    // 3 warning
    ]

    // Medium-to-pipe-colour mapping (matches HyPipeConnector)
    readonly property var __mediumColors: ({
        "water": "#2196F3",
        "air": "#00BCD4",
        "oil": "#FFC107",
        "material": "#795548"
    })

    /*! Resolve pipe colour from medium type string. Falls back to gray. */
    function __mediumColor(medium) {
        var c = root.__mediumColors[medium];
        return c !== undefined ? c : "#9E9E9E";
    }

    /*! Resolve state colour for node at \a index. Defaults to 0 (normal). */
    function __stateColor(index) {
        var state = root.deviceStateStore.length > index ? root.deviceStateStore[index] : 0;
        return root.__stateColors[Math.min(Math.max(state, 0), 3)];
    }

    /*! Resolve background tint colour for node at \a index. */
    function __stateBgColor(index) {
        var state = root.deviceStateStore.length > index ? root.deviceStateStore[index] : 0;
        return root.__stateBgColors[Math.min(Math.max(state, 0), 3)];
    }

    // ── Geometry helpers ──
    readonly property real __iconR: root.nodeSize * 0.42
    readonly property real __halfNode: root.nodeSize * 0.5

    // ── Flow animation (0→1 looping) ──
    property real __flowPos: 0

    SequentialAnimation {
        running: root.flowAnimationEnabled && root.edges.length > 0
        loops: Animation.Infinite

        NumberAnimation {
            target: root; property: "__flowPos"
            from: 0
            to: 1
            duration: 3000 / Math.max(0.1, root.animationSpeed)
            easing.type: Easing.Linear
        }
    }

    // ════════════════════════════════════════════════════════════════
    // Canvas — main rendering surface
    // ════════════════════════════════════════════════════════════════

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true

        onPaint: {
            var ctx = canvas.getContext("2d");
            var w = canvas.width;
            var h = canvas.height;

            ctx.clearRect(0, 0, w, h);
            ctx.lineCap = "round";

            // Layer 1 — pipe edges (behind nodes)
            drawEdges(ctx);

            // Layer 2 — flow animation dots
            if (root.flowAnimationEnabled)
                drawFlowDots(ctx);

            // Layer 3 — device nodes
            drawNodes(ctx);
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Edge (pipe) rendering
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        /*!
            Draws all pipe edges as quadratic bezier curves with a slight
            perpendicular offset for a natural pipe-routing look.
        */
        function drawEdges(ctx) {
            var edges = root.edges;
            var nodes = root.nodes;
            if (!edges || !nodes) return;

            var count = edges.length;
            for (var i = 0; i < count; i++) {
                var e = edges[i];
                if (e.from === undefined || e.to === undefined) continue;

                var fn = nodes[e.from];
                var tn = nodes[e.to];
                if (!fn || !tn) continue;

                var sx = fn.x, sy = fn.y;
                var ex = tn.x, ey = tn.y;
                var dx = ex - sx;
                var dy = ey - sy;
                var len = Math.sqrt(dx * dx + dy * dy);
                if (len < 2) continue;

                // Quadratic bezier control point (perpendicular offset)
                var mx = (sx + ex) / 2;
                var my = (sy + ey) / 2;
                var px = -dy / len;
                var py = dx / len;
                var offset = Math.min(len * 0.15, 50);
                var cpx = mx + px * offset;
                var cpy = my + py * offset;

                var medColor = root.__mediumColor(e.medium);

                // ── Pipe shadow / outline ──
                ctx.beginPath();
                ctx.moveTo(sx, sy);
                ctx.quadraticCurveTo(cpx, cpy, ex, ey);
                ctx.lineWidth = 10;
                ctx.strokeStyle = Qt.darker(medColor, 1.35);
                ctx.stroke();

                // ── Pipe body ──
                ctx.beginPath();
                ctx.moveTo(sx, sy);
                ctx.quadraticCurveTo(cpx, cpy, ex, ey);
                ctx.lineWidth = 7;
                ctx.strokeStyle = medColor;
                ctx.stroke();

                // ── Edge label (midpoint, above curve) ──
                if (e.label) {
                    var t = 0.5;
                    var u = 1 - t;
                    var lx = u * u * sx + 2 * u * t * cpx + t * t * ex;
                    var ly = u * u * sy + 2 * u * t * cpy + t * t * ey;

                    ctx.font = "9px Consolas";
                    var tw = ctx.measureText(e.label).width + 8;
                    var th = 14;

                    // Label background pill
                    ctx.fillStyle = "rgba(255,255,255,0.88)";
                    ctx.beginPath();
                    roundPill(ctx, lx - tw / 2, ly - th / 2 - 6, tw, th, 7);
                    ctx.fill();
                    ctx.strokeStyle = "#DDDDDD";
                    ctx.lineWidth = 0.5;
                    ctx.stroke();

                    // Label text
                    ctx.fillStyle = "#555555";
                    ctx.textAlign = "center";
                    ctx.textBaseline = "middle";
                    ctx.fillText(e.label, lx, ly - 6);
                }
            }
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Flow dot animation
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        /*!
            Draws animated white dots moving along each pipe edge.
            Uses the \l __flowPos animation property (0→1 loop).
        */
        function drawFlowDots(ctx) {
            var edges = root.edges;
            var nodes = root.nodes;
            if (!edges || !nodes) return;

            var flowPos = root.__flowPos;
            var numDots = 5;
            var count = edges.length;

            for (var i = 0; i < count; i++) {
                var e = edges[i];
                if (e.from === undefined || e.to === undefined) continue;

                var fn = nodes[e.from];
                var tn = nodes[e.to];
                if (!fn || !tn) continue;

                var sx = fn.x, sy = fn.y;
                var ex = tn.x, ey = tn.y;
                var dx = ex - sx;
                var dy = ey - sy;
                var len = Math.sqrt(dx * dx + dy * dy);
                if (len < 2) continue;

                var mx = (sx + ex) / 2;
                var my = (sy + ey) / 2;
                var px = -dy / len;
                var py = dx / len;
                var offset = Math.min(len * 0.15, 50);
                var cpx = mx + px * offset;
                var cpy = my + py * offset;

                var dotColor = root.__mediumColor(e.medium);

                for (var j = 0; j < numDots; j++) {
                    var t = (flowPos + j / numDots) % 1.0;
                    var pt = bezierPoint(t, sx, sy, cpx, cpy, ex, ey);

                    ctx.beginPath();
                    ctx.arc(pt.x, pt.y, 3, 0, Math.PI * 2);
                    ctx.fillStyle = "rgba(255,255,255,0.92)";
                    ctx.fill();
                    ctx.strokeStyle = dotColor;
                    ctx.lineWidth = 1.2;
                    ctx.stroke();
                }
            }
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Node (device) rendering
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        /*!
            Draws all device nodes with state-colored icon backgrounds,
            device-specific P&ID symbols, labels, and data overlays.
        */
        function drawNodes(ctx) {
            var nodes = root.nodes;
            if (!nodes) return;

            var r = root.__iconR;
            var half = root.__halfNode;
            var count = nodes.length;

            for (var i = 0; i < count; i++) {
                var node = nodes[i];
                if (!node) continue;

                var cx = node.x;
                var cy = node.y;
                var dt = node.deviceType || "generic";
                var sc = root.__stateColor(i);
                var bgc = root.__stateBgColor(i);

                // ── Device background circle ──
                ctx.fillStyle = bgc;
                ctx.beginPath();
                ctx.arc(cx, cy, r + 3, 0, Math.PI * 2);
                ctx.fill();

                // ── State-coloured outer ring ──
                ctx.strokeStyle = sc;
                ctx.lineWidth = 2.5;
                ctx.beginPath();
                ctx.arc(cx, cy, r + 3, 0, Math.PI * 2);
                ctx.stroke();

                // ── Hover highlight (subtle glow) ──
                if (hitArea.hoveredIndex === i) {
                    ctx.fillStyle = Qt.rgba(1, 1, 1, 0.15);
                    ctx.beginPath();
                    ctx.arc(cx, cy, r + 6, 0, Math.PI * 2);
                    ctx.fill();

                    ctx.strokeStyle = Qt.rgba(1, 1, 1, 0.35);
                    ctx.lineWidth = 2;
                    ctx.beginPath();
                    ctx.arc(cx, cy, r + 6, 0, Math.PI * 2);
                    ctx.stroke();
                }

                // ── Device-specific P&ID symbol ──
                ctx.save();
                switch (dt) {
                case "pump":       drawPump(ctx, cx, cy, r, sc); break;
                case "valve":      drawValve(ctx, cx, cy, r, sc); break;
                case "motor":      drawMotor(ctx, cx, cy, r, sc); break;
                case "tank":       drawTank(ctx, cx, cy, r, sc); break;
                case "fan":        drawFan(ctx, cx, cy, r, sc); break;
                case "compressor": drawCompressor(ctx, cx, cy, r, sc); break;
                case "sensor":     drawSensor(ctx, cx, cy, r, sc); break;
                case "gauge":      drawGauge(ctx, cx, cy, r, sc); break;
                case "conveyor":   drawConveyor(ctx, cx, cy, r, sc); break;
                default:           drawGeneric(ctx, cx, cy, r, sc); break;
                }
                ctx.restore();

                // ── Node label ──
                if (node.label) {
                    ctx.fillStyle = "#333333";
                    ctx.font = "bold 10px sans-serif";
                    ctx.textAlign = "center";
                    ctx.textBaseline = "top";
                    ctx.fillText(node.label, cx, cy + r + 5);
                }

                // ── Data overlay fields (top 3 values shown) ──
                if (node.data) {
                    var dataKeys = Object.keys(node.data);
                    var dataY = cy - r - 12;
                    ctx.font = "9px Consolas";
                    ctx.textAlign = "center";
                    var maxData = Math.min(dataKeys.length, 3);
                    for (var k = 0; k < maxData; k++) {
                        var val = node.data[dataKeys[k]];
                        var displayVal = val !== undefined && val !== null
                            ? (typeof val === "number" ? val.toFixed(1) : String(val))
                            : "";
                        if (displayVal.length > 0) {
                            // Semi-transparent background for readability
                            var txtW = ctx.measureText(displayVal).width + 4;
                            ctx.fillStyle = "rgba(255,255,255,0.75)";
                            ctx.fillRect(cx - txtW / 2, dataY - 7, txtW, 12);
                            ctx.fillStyle = "#555555";
                            ctx.textBaseline = "middle";
                            ctx.fillText(displayVal, cx, dataY);
                        }
                        dataY -= 11;
                    }
                }
            }
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Device-type P&ID symbol renderers
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        /*!
            Draw a centrifugal pump symbol: circle with inscribed triangle.
            \a cx, cy centre, \a r radius, \a color state colour.
        */
        function drawPump(ctx, cx, cy, r, color) {
            var ir = r * 0.65;

            // Inner circle
            ctx.fillStyle = "#F5F5F5";
            ctx.beginPath();
            ctx.arc(cx, cy, ir, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = "#BDBDBD";
            ctx.lineWidth = 1;
            ctx.stroke();

            // Directional triangle (pointing right)
            ctx.fillStyle = color;
            ctx.beginPath();
            ctx.moveTo(cx - ir * 0.45, cy - ir * 0.55);
            ctx.lineTo(cx - ir * 0.45, cy + ir * 0.55);
            ctx.lineTo(cx + ir * 0.55, cy);
            ctx.closePath();
            ctx.fill();

            // Inlet/outlet stubs
            ctx.strokeStyle = "#9E9E9E";
            ctx.lineWidth = 1.5;
            ctx.beginPath();
            ctx.moveTo(cx - r - 2, cy);
            ctx.lineTo(cx - ir, cy);
            ctx.stroke();
            ctx.beginPath();
            ctx.moveTo(cx + ir, cy);
            ctx.lineTo(cx + r + 2, cy);
            ctx.stroke();
        }

        /*!
            Draw a gate valve symbol: pipe stubs with a bow-tie gate.
        */
        function drawValve(ctx, cx, cy, r, color) {
            var gateW = r * 1.1;
            var gateH = r * 0.55;
            var stemH = r * 0.5;

            // Pipe stubs (left/right)
            ctx.strokeStyle = "#BDBDBD";
            ctx.lineWidth = 3;
            ctx.beginPath();
            ctx.moveTo(cx - r - 3, cy);
            ctx.lineTo(cx - gateW / 2, cy);
            ctx.stroke();
            ctx.beginPath();
            ctx.moveTo(cx + gateW / 2, cy);
            ctx.lineTo(cx + r + 3, cy);
            ctx.stroke();

            // Gate bow-tie
            ctx.fillStyle = color;
            ctx.beginPath();
            ctx.moveTo(cx - gateW / 2, cy - gateH / 2);
            ctx.lineTo(cx, cy);
            ctx.lineTo(cx - gateW / 2, cy + gateH / 2);
            ctx.closePath();
            ctx.fill();
            ctx.beginPath();
            ctx.moveTo(cx + gateW / 2, cy - gateH / 2);
            ctx.lineTo(cx, cy);
            ctx.lineTo(cx + gateW / 2, cy + gateH / 2);
            ctx.closePath();
            ctx.fill();

            // Gate outline
            ctx.strokeStyle = Qt.darker(color, 1.3);
            ctx.lineWidth = 1.2;
            ctx.stroke();

            // Stem
            ctx.strokeStyle = "#9E9E9E";
            ctx.lineWidth = 1.5;
            ctx.beginPath();
            ctx.moveTo(cx, cy - gateH / 2);
            ctx.lineTo(cx, cy - gateH / 2 - stemH);
            ctx.stroke();

            // Handwheel
            ctx.fillStyle = "#757575";
            var hwW = r * 0.7;
            var hwH = 3;
            ctx.fillRect(cx - hwW / 2, cy - gateH / 2 - stemH - hwH, hwW, hwH);
        }

        /*!
            Draw a motor symbol: circle with "M" letter.
        */
        function drawMotor(ctx, cx, cy, r, color) {
            // Motor body
            ctx.fillStyle = "#F0F0F0";
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.8, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.stroke();

            // "M" letter
            ctx.fillStyle = color;
            ctx.font = "bold " + Math.round(r * 1.1) + "px sans-serif";
            ctx.textAlign = "center";
            ctx.textBaseline = "middle";
            ctx.fillText("M", cx, cy + 1);

            // Mounting base
            ctx.fillStyle = "#BDBDBD";
            ctx.fillRect(cx - r * 0.5, cy + r * 0.75, r, 3);
        }

        /*!
            Draw a tank/cylinder symbol: rounded rectangle body with
            elliptic top/bottom dishes and a dashed level reference line.
        */
        function drawTank(ctx, cx, cy, r, color) {
            var tw = r * 1.4;
            var th = r * 1.6;
            var tx = cx - tw / 2;
            var ty = cy - th / 2;

            // Shell
            ctx.fillStyle = "#F5F5F5";
            ctx.strokeStyle = color;
            ctx.lineWidth = 1.5;
            ctx.beginPath();
            roundRect(ctx, tx, ty, tw, th, 4);
            ctx.fill();
            ctx.stroke();

            // Top dish (thin ellipse)
            ctx.strokeStyle = Qt.darker(color, 1.2);
            ctx.beginPath();
            ctx.ellipse(cx, ty - 2, tw / 2, 3, 0, 0, Math.PI * 2);
            ctx.stroke();

            // Bottom dish
            ctx.beginPath();
            ctx.ellipse(cx, ty + th - 4, tw / 2, 3, 0, 0, Math.PI * 2);
            ctx.stroke();

            // Level indicator line (50% fill reference)
            ctx.strokeStyle = Qt.rgba(0, 0, 0, 0.08);
            ctx.lineWidth = 1;
            ctx.setLineDash([3, 3]);
            ctx.beginPath();
            ctx.moveTo(tx + 2, cy);
            ctx.lineTo(tx + tw - 2, cy);
            ctx.stroke();
            ctx.setLineDash([]);
        }

        /*!
            Draw a fan symbol: circle with four curved blades (arc-based).
        */
        function drawFan(ctx, cx, cy, r, color) {
            // Outer ring
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.85, 0, Math.PI * 2);
            ctx.stroke();

            // 4 blades using elliptic arcs
            ctx.fillStyle = color;
            ctx.globalAlpha = 0.6;
            var br = r * 0.45;
            for (var i = 0; i < 4; i++) {
                var a = i * Math.PI / 2;    // 0°, 90°, 180°, 270°
                var bx = cx + Math.cos(a) * br * 0.5;
                var by = cy + Math.sin(a) * br * 0.5;
                ctx.beginPath();
                ctx.ellipse(bx, by, br * 0.55, br * 0.2, a, 0, Math.PI * 2);
                ctx.fill();
            }
            ctx.globalAlpha = 1.0;

            // Centre hub
            ctx.fillStyle = "#757575";
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.2, 0, Math.PI * 2);
            ctx.fill();
        }

        /*!
            Draw a compressor symbol: circle with chevron/V inside.
        */
        function drawCompressor(ctx, cx, cy, r, color) {
            // Outer body
            ctx.fillStyle = "#F5F5F5";
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.82, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.stroke();

            // Chevron (V) symbol
            ctx.strokeStyle = color;
            ctx.lineWidth = 2.5;
            ctx.lineCap = "round";
            var vr = r * 0.45;
            ctx.beginPath();
            ctx.moveTo(cx - vr, cy + vr * 0.6);
            ctx.lineTo(cx, cy - vr * 0.6);
            ctx.lineTo(cx + vr, cy + vr * 0.6);
            ctx.stroke();
            ctx.lineCap = "butt";

            // Inlet/outlet markers
            ctx.fillStyle = "#BDBDBD";
            ctx.fillRect(cx - r - 2, cy - 2, 6, 4);
            ctx.fillRect(cx + r - 4, cy - 2, 6, 4);
        }

        /*!
            Draw a sensor symbol: small circle with "S".
        */
        function drawSensor(ctx, cx, cy, r, color) {
            var sr = r * 0.7;

            // Sensor body
            ctx.fillStyle = "#FAFAFA";
            ctx.beginPath();
            ctx.arc(cx, cy, sr, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.stroke();

            // "S" letter
            ctx.fillStyle = color;
            ctx.font = "bold " + Math.round(sr * 1.3) + "px sans-serif";
            ctx.textAlign = "center";
            ctx.textBaseline = "middle";
            ctx.fillText("S", cx, cy + 1);

            // Lead wires (small lines top/bottom)
            ctx.strokeStyle = "#9E9E9E";
            ctx.lineWidth = 1;
            ctx.beginPath();
            ctx.moveTo(cx - sr * 0.4, cy - sr - 3);
            ctx.lineTo(cx + sr * 0.4, cy - sr - 3);
            ctx.stroke();
            ctx.beginPath();
            ctx.moveTo(cx - sr * 0.3, cy - sr - 6);
            ctx.lineTo(cx + sr * 0.3, cy - sr - 6);
            ctx.stroke();
        }

        /*!
            Draw a gauge symbol: circle with arc pointer.
        */
        function drawGauge(ctx, cx, cy, r, color) {
            // Gauge face
            ctx.fillStyle = "#FAFAFA";
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.82, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.stroke();

            // Scale arc (lower 180°)
            ctx.strokeStyle = "#CCCCCC";
            ctx.lineWidth = 1.5;
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.6, Math.PI * 0.1, Math.PI * 0.9);
            ctx.stroke();

            // Pointer (at ~45%)
            var ptrAngle = Math.PI * 0.3;
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.beginPath();
            ctx.moveTo(cx, cy);
            ctx.lineTo(cx + Math.cos(ptrAngle) * r * 0.55,
                       cy - Math.sin(ptrAngle) * r * 0.55);
            ctx.stroke();

            // Centre dot
            ctx.fillStyle = "#757575";
            ctx.beginPath();
            ctx.arc(cx, cy, 2.5, 0, Math.PI * 2);
            ctx.fill();
        }

        /*!
            Draw a conveyor/belt symbol: belt segment with rollers.
        */
        function drawConveyor(ctx, cx, cy, r, color) {
            var bw = r * 1.6;
            var bh = r * 0.5;
            var bx = cx - bw / 2;
            var by = cy - bh / 2;

            // Belt surface
            ctx.fillStyle = "#F0F0F0";
            ctx.beginPath();
            roundRect(ctx, bx, by, bw, bh, 3);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 1.5;
            ctx.stroke();

            // Rollers (left & right)
            ctx.fillStyle = "#BDBDBD";
            var rollerR = bh * 0.45;
            ctx.beginPath();
            ctx.arc(bx + rollerR + 2, cy, rollerR, 0, Math.PI * 2);
            ctx.fill();
            ctx.beginPath();
            ctx.arc(bx + bw - rollerR - 2, cy, rollerR, 0, Math.PI * 2);
            ctx.fill();

            // Belt texture lines
            ctx.strokeStyle = Qt.darker(color, 0.85);
            ctx.globalAlpha = 0.3;
            ctx.lineWidth = 0.5;
            for (var i = 0; i < 4; i++) {
                var lx = bx + 6 + i * (bw - 12) / 3;
                ctx.beginPath();
                ctx.moveTo(lx, by + 2);
                ctx.lineTo(lx, by + bh - 2);
                ctx.stroke();
            }
            ctx.globalAlpha = 1.0;
        }

        /*!
            Fallback generic device symbol: circle with "?".
        */
        function drawGeneric(ctx, cx, cy, r, color) {
            ctx.fillStyle = "#FAFAFA";
            ctx.beginPath();
            ctx.arc(cx, cy, r * 0.82, 0, Math.PI * 2);
            ctx.fill();
            ctx.strokeStyle = color;
            ctx.lineWidth = 2;
            ctx.stroke();

            ctx.fillStyle = color;
            ctx.font = "bold " + Math.round(r * 1.0) + "px sans-serif";
            ctx.textAlign = "center";
            ctx.textBaseline = "middle";
            ctx.fillText("?", cx, cy + 1);
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Canvas geometry helpers
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        /*! Evaluate quadratic bezier at parameter t (0..1). */
        function bezierPoint(t, x0, y0, x1, y1, x2, y2) {
            var u = 1 - t;
            return {
                x: u * u * x0 + 2 * u * t * x1 + t * t * x2,
                y: u * u * y0 + 2 * u * t * y1 + t * t * y2
            };
        }

        /*! Draw a rounded rectangle path (methods 1-5, inclusive). */
        function roundRect(ctx, x, y, w, h, r) {
            var rad = Math.min(r, w / 2, h / 2);
            ctx.moveTo(x + rad, y);
            ctx.lineTo(x + w - rad, y);
            ctx.quadraticCurveTo(x + w, y, x + w, y + rad);
            ctx.lineTo(x + w, y + h - rad);
            ctx.quadraticCurveTo(x + w, y + h, x + w - rad, y + h);
            ctx.lineTo(x + rad, y + h);
            ctx.quadraticCurveTo(x, y + h, x, y + h - rad);
            ctx.lineTo(x, y + rad);
            ctx.quadraticCurveTo(x, y, x + rad, y);
            ctx.closePath();
        }

        /*! Draw a pill/rounded capsule path. */
        function roundPill(ctx, x, y, w, h, r) {
            roundRect(ctx, x, y, w, h, r);
        }

        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
        //  Reactive repaint on property changes
        // ─━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━

        Connections {
            target: root

            function onNodesChanged()               { canvas.requestPaint(); }
            function onEdgesChanged()               { canvas.requestPaint(); }
            function onDeviceStateStoreChanged()    { canvas.requestPaint(); }
            function onFlowAnimationEnabledChanged(){ canvas.requestPaint(); }
            function onAnimationSpeedChanged()      { canvas.requestPaint(); }
            function onNodeSizeChanged()            { canvas.requestPaint(); }
            function on__flowPosChanged()           { canvas.requestPaint(); }
        }
    }

    // ════════════════════════════════════════════════════════════════
    // MouseArea — node click hit detection
    // ════════════════════════════════════════════════════════════════

    MouseArea {
        id: hitArea
        anchors.fill: parent
        acceptedButtons: Qt.LeftButton
        hoverEnabled: true
        cursorShape: Qt.ArrowCursor

        /// Index of the node currently under the cursor, or -1
        property int hoveredIndex: -1

        onClicked: function(mouse) {
            var nodes = root.nodes;
            if (!nodes) return;
            var hitR = root.__halfNode + 6;
            var hitR2 = hitR * hitR;
            for (var i = 0; i < nodes.length; i++) {
                var n = nodes[i];
                if (!n) continue;
                var dx = mouse.x - n.x;
                var dy = mouse.y - n.y;
                if (dx * dx + dy * dy <= hitR2) {
                    root.nodeClicked(i);
                    return;
                }
            }
        }

        onPositionChanged: function(mouse) {
            var nodes = root.nodes;
            if (!nodes) {
                if (hoveredIndex !== -1) {
                    hoveredIndex = -1;
                    canvas.requestPaint();
                }
                return;
            }
            var hitR = root.__halfNode + 6;
            var hitR2 = hitR * hitR;
            var found = -1;
            for (var i = 0; i < nodes.length; i++) {
                var n = nodes[i];
                if (!n) continue;
                var dx = mouse.x - n.x;
                var dy = mouse.y - n.y;
                if (dx * dx + dy * dy <= hitR2) {
                    found = i;
                    break;
                }
            }
            if (found !== hoveredIndex) {
                hoveredIndex = found;
                cursorShape = found >= 0 ? Qt.PointingHandCursor : Qt.ArrowCursor;
                canvas.requestPaint();
            }
        }

        onExited: {
            if (hoveredIndex >= 0) {
                hoveredIndex = -1;
                cursorShape = Qt.ArrowCursor;
                canvas.requestPaint();
            }
        }
    }
}
