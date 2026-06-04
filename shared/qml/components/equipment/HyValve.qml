pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property real opening: 0.0
    property bool isManual: true
    property bool isSealed: true
    property bool hasAlarm: false
    property int currentState: 0

    implicitWidth: 60
    implicitHeight: 100

    // state color palette: normal / offline / alarm / warning
    readonly property var __stateColors: ["#00FF7F", "#808080", "#FF0000", "#FFA500"]

    Canvas {
        id: canvas
        anchors.fill: parent

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            var w = width
            var h = height
            var state = Math.min(Math.max(root.currentState, 0), 3)
            var sc = root.__stateColors
            var borderColor = sc[state]

            // background fill per state
            var bgColor = state === 0 ? "#F0FFF0" :
                          state === 1 ? "#F5F5F5" :
                          state === 2 ? "#FFF0F0" : "#FFF8F0"

            // ---- helpers ----
            function roundRect(x, y, w, h, r) {
                ctx.moveTo(x + r, y)
                ctx.lineTo(x + w - r, y)
                ctx.quadraticCurveTo(x + w, y, x + w, y + r)
                ctx.lineTo(x + w, y + h - r)
                ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
                ctx.lineTo(x + r, y + h)
                ctx.quadraticCurveTo(x, y + h, x, y + h - r)
                ctx.lineTo(x, y + r)
                ctx.quadraticCurveTo(x, y, x + r, y)
            }

            function drawFlowArrow(cx, cy, dir) {
                ctx.beginPath()
                ctx.moveTo(cx + dir * 3, cy)
                ctx.lineTo(cx, cy - 3)
                ctx.lineTo(cx, cy + 3)
                ctx.closePath()
                ctx.fill()
            }

            // 1. background
            ctx.fillStyle = bgColor
            ctx.beginPath()
            roundRect(0, 0, w, h, 8)
            ctx.fill()

            // 2. state border
            ctx.strokeStyle = borderColor
            ctx.lineWidth = 2
            ctx.beginPath()
            roundRect(1, 1, w - 2, h - 2, 8)
            ctx.stroke()

            // ---- pipe connections ----
            var bodyX = 10
            var bodyY = 22
            var bodyW = 40
            var bodyH = 50
            var bodyCX = bodyX + bodyW / 2
            var pipeH = 12
            var pipeY = bodyY + bodyH / 2 - pipeH / 2

            // left pipe
            ctx.fillStyle = "#BDBDBD"
            ctx.beginPath()
            roundRect(0, pipeY, bodyX, pipeH, 2)
            ctx.fill()
            ctx.strokeStyle = "#9E9E9E"
            ctx.lineWidth = 1
            ctx.beginPath()
            roundRect(0, pipeY, bodyX, pipeH, 2)
            ctx.stroke()

            // right pipe
            ctx.fillStyle = "#BDBDBD"
            ctx.beginPath()
            roundRect(bodyX + bodyW, pipeY, w - bodyX - bodyW, pipeH, 2)
            ctx.fill()
            ctx.strokeStyle = "#9E9E9E"
            ctx.lineWidth = 1
            ctx.beginPath()
            roundRect(bodyX + bodyW, pipeY, w - bodyX - bodyW, pipeH, 2)
            ctx.stroke()

            // ---- valve body ----
            ctx.fillStyle = "#E0E0E0"
            ctx.beginPath()
            roundRect(bodyX, bodyY, bodyW, bodyH, 4)
            ctx.fill()
            ctx.strokeStyle = "#BDBDBD"
            ctx.lineWidth = 1
            ctx.beginPath()
            roundRect(bodyX, bodyY, bodyW, bodyH, 4)
            ctx.stroke()

            // ---- gate position indicator ----
            var gateW = 14
            var gateH = 18
            var gatePad = 4
            var gateMinY = bodyY + gatePad
            var gateMaxY = bodyY + bodyH - gateH - gatePad
            // opening 0 → gate at bottom (closed); opening=100 → gate at top (open)
            var openingPct = Math.min(Math.max(root.opening, 0), 100)
            var gateY = gateMaxY - (gateMaxY - gateMinY) * (openingPct / 100)
            var gateCX = bodyCX

            ctx.fillStyle = openingPct > 0 ? "#4CAF50" : "#9E9E9E"
            ctx.beginPath()
            roundRect(gateCX - gateW / 2, gateY, gateW, gateH, 3)
            ctx.fill()

            // ---- stem (handwheel to body) ----
            var stemX = bodyCX - 2
            var stemW = 4
            var stemTop = 11
            var stemBottom = bodyY

            ctx.fillStyle = "#9E9E9E"
            ctx.fillRect(stemX, stemTop, stemW, stemBottom - stemTop)

            // ---- handwheel ----
            var hwW = 28
            var hwH = 7
            var hwX = bodyCX - hwW / 2
            var hwY = 3

            ctx.fillStyle = "#757575"
            ctx.beginPath()
            roundRect(hwX, hwY, hwW, hwH, 3)
            ctx.fill()

            // handwheel grip grooves
            ctx.strokeStyle = "#9E9E9E"
            ctx.lineWidth = 1
            for (var i = 0; i < 4; i++) {
                var lx = hwX + 4 + i * 7
                ctx.beginPath()
                ctx.moveTo(lx, hwY + 1)
                ctx.lineTo(lx, hwY + hwH - 1)
                ctx.stroke()
            }

            // ---- flow arrows (when open) ----
            if (openingPct > 1) {
                ctx.fillStyle = "#66BB6A"
                var arrowCY = pipeY + pipeH / 2
                // left pipe → right
                drawFlowArrow(bodyX - 1, arrowCY, -1)
                // right pipe → right
                drawFlowArrow(bodyX + bodyW + 1, arrowCY, 1)
            }

            // ---- opening percentage text ----
            ctx.fillStyle = "#333333"
            ctx.font = "bold 10px sans-serif"
            ctx.textAlign = "center"
            ctx.textBaseline = "middle"
            ctx.fillText(openingPct.toFixed(0) + "%", bodyCX, bodyY + bodyH / 2)

            // ---- manual / auto label ----
            ctx.fillStyle = "#9E9E9E"
            ctx.font = "9px sans-serif"
            ctx.textAlign = "center"
            ctx.textBaseline = "bottom"
            ctx.fillText(root.isManual ? "手动" : "自动", bodyCX, h - 10)

            // ---- sealed indicator dot (bottom-right) ----
            ctx.fillStyle = root.isSealed ? "#4CAF50" : "#F44336"
            ctx.beginPath()
            ctx.arc(w - 8, h - 8, 3, 0, Math.PI * 2)
            ctx.fill()

            // ---- alarm indicator (top-right exclamation) ----
            if (root.hasAlarm) {
                ctx.fillStyle = "#FF0000"
                ctx.font = "bold 12px sans-serif"
                ctx.textAlign = "right"
                ctx.textBaseline = "top"
                ctx.fillText("!", w - 5, 3)
            }
        }

        // repaint on property changes
        Connections {
            target: root
            function onOpeningChanged() { canvas.requestPaint() }
            function onIsManualChanged() { canvas.requestPaint() }
            function onIsSealedChanged() { canvas.requestPaint() }
            function onHasAlarmChanged() { canvas.requestPaint() }
            function onCurrentStateChanged() { canvas.requestPaint() }
        }
    }
}
