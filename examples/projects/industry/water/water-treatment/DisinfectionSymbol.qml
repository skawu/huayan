/*!
    \qmltype DisinfectionSymbol
    \brief UV disinfection tank equipment symbol for water treatment P&ID scene.

    Hybrid scene-graph symbol (QML Item, no Canvas for body).
    A small Canvas is used only for the decorative UV radiation wavy lines.

    Features:
    - Status-based border coloring (normal/offline/alarm/warning)
    - UV lamp pattern with 3 horizontal lines
    - UV active/inactive dimming via uvActive property
    - Status dot top-right
    - Chinese label below
*/

import QtQuick 2.15

Item {
    id: root

    /* ----- Position / size ----- */
    property int symX: 0
    property int symY: 0
    property int symW: 140
    property int symH: 110

    x: symX
    y: symY
    width: symW
    height: symH + 22  // extra space for label

    /* ----- Equipment status ----- */
    property string equipmentStatus: "normal"
    // "normal" → cyan, "offline" → gray, "alarm" → red, "warning" → yellow

    /* ----- UV active ----- */
    property bool uvActive: true

    /* ----- Internal: derive border color from status ----- */
    function _borderColor() {
        switch (equipmentStatus) {
            case "normal":  return "#3ee8ff";  // cyan
            case "offline": return "#666666";  // gray
            case "alarm":   return "#ff4444";  // red
            case "warning": return "#ffaa00";  // yellow/orange
            default:        return "#3ee8ff";
        }
    }

    function _dotColor() {
        switch (equipmentStatus) {
            case "normal":  return "#3ee8ff";
            case "offline": return "#666666";
            case "alarm":   return "#ff4444";
            case "warning": return "#ffaa00";
            default:        return "#3ee8ff";
        }
    }

    function _uvLineColor() {
        return uvActive ? "#3ee8ff" : "#666666";
    }

    /* ================================================================
       Body (dark semi-transparent background with status border)
       ================================================================ */
    Rectangle {
        id: body
        x: 0; y: 0
        width: symW
        height: symH
        radius: 4
        color: "#2a073042"
        border.width: 2
        border.color: _borderColor()
    }

    /* ----- Status dot (top-right, 8px circle) ----- */
    Rectangle {
        id: statusDot
        x: symW - 14
        y: 8
        width: 8
        height: 8
        radius: 4
        color: _dotColor()
    }

    /* ----- UV radiation wavy lines (decorative Canvas) ----- */
    Canvas {
        id: uvWaves
        x: 12
        y: 15
        width: symW - 24
        height: 28
        antialiasing: true
        renderStrategy: Canvas.Cooperative

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var color = _uvLineColor()
            ctx.strokeStyle = color
            ctx.lineWidth = 1.5
            ctx.lineCap = "round"

            // Draw wavy sine pattern across top
            var cx = 0
            var cy = 10
            var amp = 8
            var freq = 22
            ctx.beginPath()
            ctx.moveTo(cx, cy)
            for (var i = 0; i <= width; i += 2) {
                var yy = cy + amp * Math.sin(i * Math.PI / freq)
                ctx.lineTo(i, yy)
            }
            ctx.stroke()

            // Second wave slightly below
            cx = 0
            cy = 20
            amp = 6
            freq = 18
            ctx.beginPath()
            ctx.moveTo(cx, cy)
            for (var j = 0; j <= width; j += 2) {
                var yy2 = cy + amp * Math.sin(j * Math.PI / freq + 1.0)
                ctx.lineTo(j, yy2)
            }
            ctx.stroke()
        }
    }

    /* ----- Query-based redraw on uvActive change ----- */
    Binding {
        target: uvWaves
        property: "visible"
        value: true
    }
    onUvActiveChanged: uvWaves.requestPaint()

    /* ================================================================
       UV lamp pattern — 3 horizontal parallel lines
       ================================================================ */
    Rectangle {
        id: lamp1
        x: 24
        y: 52
        width: symW - 48
        height: 3
        radius: 1
        color: _uvLineColor()
    }

    Rectangle {
        id: lamp2
        x: 24
        y: 62
        width: symW - 48
        height: 3
        radius: 1
        color: _uvLineColor()
    }

    Rectangle {
        id: lamp3
        x: 24
        y: 72
        width: symW - 48
        height: 3
        radius: 1
        color: _uvLineColor()
    }

    /* ----- UV label on body ----- */
    Text {
        anchors.horizontalCenter: body.horizontalCenter
        y: 84
        text: uvActive ? "UV-C 消毒" : "UV 停止"
        font.pixelSize: 10
        color: uvActive ? "#3ee8ff" : "#666666"
        font.family: "Microsoft YaHei, SimHei, sans-serif"
    }

    /* ================================================================
       Chinese label below body
       ================================================================ */
    Text {
        id: label
        anchors.horizontalCenter: body.horizontalCenter
        y: symH + 5
        text: "消毒池/UV"
        font.pixelSize: 12
        font.bold: true
        color: "#e0e0e0"
        font.family: "Microsoft YaHei, SimHei, sans-serif"
    }
}
