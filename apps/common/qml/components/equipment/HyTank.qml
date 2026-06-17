pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyTank
    \inqmlmodule Huayan.Shared.Components.Equipment
    \brief SVG-rendered industrial tank/container equipment component.

    Renders a cylindrical, spherical, or rectangular tank with:
    \list
    \li Liquid level fill with smooth animation
    \li Inlet/outlet pipe indicators
    \li Temperature, pressure, flow rate data overlay
    \li State-color-coded border (normal/offline/alarm/warning)
    \endlist
*/
Item {
    id: root

    // ── Public API ──────────────────────────────────────────────
    /** Liquid fill level in percent (0.0 – 100.0) */
    property real level: 0.0

    /** Total tank capacity in user-defined units */
    property real capacity: 1000.0

    /** Current fluid temperature in °C */
    property real temperature: 0.0

    /** Current internal pressure */
    property real pressure: 0.0

    /** Inlet flow rate */
    property real inletFlow: 0.0

    /** Outlet flow rate */
    property real outletFlow: 0.0

    /** Alarm flag — when true, liquid turns red-tinted */
    property bool hasAlarm: false

    /** Tank geometry shape: 0=Cylinder, 1=Sphere, 2=Rectangular */
    property int tankType: 0

    /** Operating state: 0=normal, 1=offline, 2=alarm, 3=warning */
    property int currentState: 0

    // ── Sizing ──────────────────────────────────────────────────
    implicitWidth: 80
    implicitHeight: 120

    // ── Internal helpers ────────────────────────────────────────
    readonly property real _fillRatio: Math.min(Math.max(root.level / 100.0, 0.0), 1.0)
    readonly property real _tankX: width * 0.18
    readonly property real _tankW: width * 0.64
    readonly property real _tankY: height * 0.14
    readonly property real _tankH: height * 0.56
    readonly property real _pipeLen: width * 0.12
    readonly property real _pipeW: 4

    // Current-state color tokens
    readonly property color _stateBorderColor: {
        if (root.currentState === 2) return "#FF0000"   // alarm
        if (root.currentState === 3) return "#FFA500"   // warning
        if (root.currentState === 1) return "#808080"   // offline
        return "#00FF7F"                                 // normal
    }
    readonly property color _stateBgColor: {
        if (root.currentState === 2) return "#2D0000"   // alarm bg
        if (root.currentState === 3) return "#332200"   // warning bg
        if (root.currentState === 1) return "#1A1A1A"   // offline bg
        return "#0A1A0A"                                 // normal bg
    }
    readonly property color _liquidTopColor: {
        if (root.hasAlarm)  return "#CF6679"
        return "#2196F3"   // water blue default
    }
    readonly property color _liquidBottomColor: {
        if (root.hasAlarm)  return "#B0003A"
        return "#0D47A1"
    }
    readonly property color _tankBodyColor: {
        if (root.currentState === 1) return "#3A3A3A"
        return "#5A5A5A"
    }
    readonly property color _tankBodyHighlight: {
        if (root.currentState === 1) return "#4A4A4A"
        return "#7A7A7A"
    }
    readonly property color _textColor: {
        if (root.currentState === 2) return "#FF6B6B"
        if (root.currentState === 1) return "#808080"
        if (root.currentState === 3) return "#FFB347"
        return "#E0E0E0"
    }
    readonly property color _textMutedColor: {
        if (root.currentState === 1) return "#606060"
        return "#9E9E9E"
    }

    // Smooth level animation
    property real _animFill: root._fillRatio

    on_FillRatioChanged: { _animFill = root._fillRatio }

    Behavior on _animFill {
        NumberAnimation { duration: 500; easing.type: Easing.OutCubic }
    }

    on_AnimFillChanged: { tankCanvas.requestPaint() }

    // Re-paint on any visual property change
    onCurrentStateChanged: { tankCanvas.requestPaint() }
    onHasAlarmChanged:     { tankCanvas.requestPaint() }
    onTankTypeChanged:     { tankCanvas.requestPaint() }

    // ── Canvas: tank shape + liquid + pipes ────────────────────
    Canvas {
        id: tankCanvas
        anchors.fill: parent

        onPaint: {
            var ctx = getContext("2d")
            var w = width
            var h = height
            ctx.clearRect(0, 0, w, h)

            if (w <= 0 || h <= 0) return

            var tx = root._tankX
            var tw = root._tankW
            var ty = root._tankY
            var th = root._tankH
            var fill = root._animFill

            // ── 1. State background panel ──
            drawBackground(ctx, w, h)

            // ── 2. Tank + liquid ──
            if (root.tankType === 1) {
                drawSphereTank(ctx, tx, ty, tw, th, fill)
            } else if (root.tankType === 2) {
                drawRectTank(ctx, tx, ty, tw, th, fill)
            } else {
                drawCylinderTank(ctx, tx, ty, tw, th, fill)
            }

            // ── 3. Pipes ──
            drawPipes(ctx, tx, ty, tw, th)

            // ── 4. Temperature indicator (top-right) ──
            drawTempIndicator(ctx, w, h)
        }

        // ── Drawing helpers ──

        function roundRect(ctx, x, y, w, h, r) {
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

        function drawBackground(ctx, w, h) {
            ctx.save()
            ctx.beginPath()
            roundRect(ctx, 2, 2, w - 4, h - 4, 8)
            ctx.fillStyle = root._stateBgColor
            ctx.fill()
            ctx.strokeStyle = root._stateBorderColor
            ctx.lineWidth = 2
            ctx.stroke()
            ctx.restore()
        }

        function drawCylinderTank(ctx, x, y, w, h, fill) {
            var r = w * 0.18  // corner radius for cylindrical look
            var liquidH = h * fill
            var liquidY = y + h - liquidH

            ctx.save()

            // Tank body path (rounded rect, larger radius top/bottom for cylinder look)
            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.quadraticCurveTo(x, y, x, y + r)
            ctx.lineTo(x, y + h - r)
            ctx.quadraticCurveTo(x, y + h, x + r, y + h)
            ctx.lineTo(x + w - r, y + h)
            ctx.quadraticCurveTo(x + w, y + h, x + w, y + h - r)
            ctx.lineTo(x + w, y + r)
            ctx.quadraticCurveTo(x + w, y, x + w - r, y)
            ctx.closePath()

            // Tank body fill (metallic gradient)
            var bodyGrad = ctx.createLinearGradient(x, y, x + w, y)
            bodyGrad.addColorStop(0, root._tankBodyColor)
            bodyGrad.addColorStop(0.3, root._tankBodyHighlight)
            bodyGrad.addColorStop(0.7, root._tankBodyHighlight)
            bodyGrad.addColorStop(1, root._tankBodyColor)
            ctx.fillStyle = bodyGrad
            ctx.fill()

            // ── Liquid fill (clipped to tank body) ──
            ctx.save()
            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.quadraticCurveTo(x, y, x, y + r)
            ctx.lineTo(x, y + h - r)
            ctx.quadraticCurveTo(x, y + h, x + r, y + h)
            ctx.lineTo(x + w - r, y + h)
            ctx.quadraticCurveTo(x + w, y + h, x + w, y + h - r)
            ctx.lineTo(x + w, y + r)
            ctx.quadraticCurveTo(x + w, y, x + w - r, y)
            ctx.closePath()
            ctx.clip()

            if (liquidH > 0) {
                var liqGrad = ctx.createLinearGradient(x, liquidY, x, y + h)
                liqGrad.addColorStop(0, root._liquidTopColor)
                liqGrad.addColorStop(1, root._liquidBottomColor)
                ctx.fillStyle = liqGrad
                ctx.fillRect(x, liquidY, w, liquidH + 1)

                // Liquid surface line
                if (fill > 0 && fill < 1) {
                    ctx.beginPath()
                    ctx.moveTo(x + 3, liquidY)
                    ctx.quadraticCurveTo(x + w * 0.25, liquidY - 1.5, x + w * 0.5, liquidY)
                    ctx.quadraticCurveTo(x + w * 0.75, liquidY + 1.5, x + w - 3, liquidY)
                    ctx.strokeStyle = Qt.lighter(root._liquidTopColor, 1.4)
                    ctx.lineWidth = 1.5
                    ctx.stroke()
                }
            }

            ctx.restore()

            // Tank outline stroke
            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.quadraticCurveTo(x, y, x, y + r)
            ctx.lineTo(x, y + h - r)
            ctx.quadraticCurveTo(x, y + h, x + r, y + h)
            ctx.lineTo(x + w - r, y + h)
            ctx.quadraticCurveTo(x + w, y + h, x + w, y + h - r)
            ctx.lineTo(x + w, y + r)
            ctx.quadraticCurveTo(x + w, y, x + w - r, y)
            ctx.closePath()
            ctx.strokeStyle = root._stateBorderColor
            ctx.lineWidth = 1.5
            ctx.stroke()

            ctx.restore()
        }

        function drawSphereTank(ctx, cx, cy, diameter, _, fill) {
            // cx, cy is the top-left of the bounding square
            var r = diameter / 2
            var cX = cx + r
            var cY = cy + r
            var liquidH = diameter * fill
            var liquidY = cY + r - liquidH

            ctx.save()

            // Sphere body
            var sphereGrad = ctx.createRadialGradient(cX - r * 0.3, cY - r * 0.3, r * 0.1, cX, cY, r)
            sphereGrad.addColorStop(0, root._tankBodyHighlight)
            sphereGrad.addColorStop(0.7, root._tankBodyColor)
            sphereGrad.addColorStop(1, Qt.darker(root._tankBodyColor, 1.3))
            ctx.beginPath()
            ctx.arc(cX, cY, r, 0, Math.PI * 2)
            ctx.fillStyle = sphereGrad
            ctx.fill()

            // Liquid (clipped to circle)
            ctx.save()
            ctx.beginPath()
            ctx.arc(cX, cY, r, 0, Math.PI * 2)
            ctx.clip()

            if (liquidH > 0) {
                var liqGrad = ctx.createLinearGradient(cX - r, liquidY, cX + r, cY + r)
                liqGrad.addColorStop(0, root._liquidTopColor)
                liqGrad.addColorStop(1, root._liquidBottomColor)
                ctx.fillStyle = liqGrad
                ctx.fillRect(cX - r, liquidY, r * 2, liquidH + 1)

                // Liquid surface
                if (fill > 0 && fill < 1) {
                    ctx.beginPath()
                    ctx.moveTo(cX - r + 3, liquidY)
                    ctx.quadraticCurveTo(cX - r * 0.3, liquidY - 2, cX, liquidY)
                    ctx.quadraticCurveTo(cX + r * 0.3, liquidY + 2, cX + r - 3, liquidY)
                    ctx.strokeStyle = Qt.lighter(root._liquidTopColor, 1.4)
                    ctx.lineWidth = 1.5
                    ctx.stroke()
                }
            }

            ctx.restore()

            // Sphere outline
            ctx.beginPath()
            ctx.arc(cX, cY, r, 0, Math.PI * 2)
            ctx.strokeStyle = root._stateBorderColor
            ctx.lineWidth = 1.5
            ctx.stroke()

            ctx.restore()
        }

        function drawRectTank(ctx, x, y, w, h, fill) {
            var r = 3
            var liquidH = h * fill
            var liquidY = y + h - liquidH

            ctx.save()

            // Body
            ctx.beginPath()
            roundRect(ctx, x, y, w, h, r)
            var bodyGrad = ctx.createLinearGradient(x, y, x + w, y)
            bodyGrad.addColorStop(0, root._tankBodyColor)
            bodyGrad.addColorStop(0.3, root._tankBodyHighlight)
            bodyGrad.addColorStop(0.7, root._tankBodyHighlight)
            bodyGrad.addColorStop(1, root._tankBodyColor)
            ctx.fillStyle = bodyGrad
            ctx.fill()

            // Liquid
            ctx.save()
            ctx.beginPath()
            roundRect(ctx, x, y, w, h, r)
            ctx.clip()

            if (liquidH > 0) {
                var liqGrad = ctx.createLinearGradient(x, liquidY, x, y + h)
                liqGrad.addColorStop(0, root._liquidTopColor)
                liqGrad.addColorStop(1, root._liquidBottomColor)
                ctx.fillStyle = liqGrad
                ctx.fillRect(x, liquidY, w, liquidH + 1)

                if (fill > 0 && fill < 1) {
                    ctx.beginPath()
                    ctx.moveTo(x + 2, liquidY)
                    ctx.lineTo(x + w - 2, liquidY)
                    ctx.strokeStyle = Qt.lighter(root._liquidTopColor, 1.4)
                    ctx.lineWidth = 1.5
                    ctx.stroke()
                }
            }

            ctx.restore()

            // Outline
            ctx.beginPath()
            roundRect(ctx, x, y, w, h, r)
            ctx.strokeStyle = root._stateBorderColor
            ctx.lineWidth = 1.5
            ctx.stroke()

            ctx.restore()
        }

        function drawPipes(ctx, tx, ty, tw, th) {
            var pl = root._pipeLen
            var pw = root._pipeW
            var stateColor = root._stateBorderColor

            ctx.save()

            // Inlet pipe (top-right)
            var inPipeX = tx + tw * 0.7
            var inPipeY = ty - pl
            ctx.fillStyle = root._tankBodyHighlight
            ctx.fillRect(inPipeX, inPipeY, pw, pl)
            ctx.strokeStyle = stateColor
            ctx.lineWidth = 1
            ctx.strokeRect(inPipeX, inPipeY, pw, pl)

            // Inlet arrow
            if (root.inletFlow > 0) {
                var arrCX = inPipeX + pw / 2
                ctx.beginPath()
                ctx.moveTo(arrCX, inPipeY)
                ctx.lineTo(arrCX - 3, inPipeY + 4)
                ctx.moveTo(arrCX, inPipeY)
                ctx.lineTo(arrCX + 3, inPipeY + 4)
                ctx.strokeStyle = root._stateBorderColor
                ctx.lineWidth = 1
                ctx.stroke()
            }

            // Outlet pipe (bottom-left)
            var outPipeX = tx + tw * 0.2
            var outPipeY = ty + th
            ctx.fillStyle = root._tankBodyHighlight
            ctx.fillRect(outPipeX, outPipeY, pw, pl)
            ctx.strokeStyle = stateColor
            ctx.lineWidth = 1
            ctx.strokeRect(outPipeX, outPipeY, pw, pl)

            // Outlet arrow
            if (root.outletFlow > 0) {
                var arrOX = outPipeX + pw / 2
                ctx.beginPath()
                ctx.moveTo(arrOX, outPipeY + pl)
                ctx.lineTo(arrOX - 3, outPipeY + pl - 4)
                ctx.moveTo(arrOX, outPipeY + pl)
                ctx.lineTo(arrOX + 3, outPipeY + pl - 4)
                ctx.strokeStyle = root._stateBorderColor
                ctx.lineWidth = 1
                ctx.stroke()
            }

            ctx.restore()
        }

        function drawTempIndicator(ctx, w, h) {
            if (root.temperature === 0) return

            var labelX = w - 4
            var labelY = 6

            ctx.save()
            ctx.fillStyle = root._textMutedColor
            ctx.font = "9px monospace"
            ctx.textAlign = "right"
            ctx.textBaseline = "top"
            ctx.fillText(root.temperature.toFixed(0) + "°C", labelX, labelY)
            ctx.restore()
        }
    }

    // ── Data overlay texts ─────────────────────────────────────

    // Level % + unit label
    Text {
        id: levelText
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 18
        text: root.level.toFixed(0) + "%"
        font.pixelSize: 13
        font.bold: true
        color: root._textColor
        style: Text.Outline
        styleColor: "#CC000000"
    }

    // Capacity value
    Text {
        id: capacityText
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 4
        text: {
            var cap = root.capacity
            if (cap >= 1000) return (cap / 1000).toFixed(1) + "k"
            return cap.toFixed(0)
        }
        font.pixelSize: 9
        color: root._textMutedColor
        visible: root.capacity > 0
    }

    // Pressure value (top-left)
    Text {
        id: pressureText
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 4
        text: root.pressure.toFixed(1)
        font.pixelSize: 9
        color: root._textMutedColor
        visible: root.pressure > 0
    }

    // Flow labels (only when flows are active)
    Text {
        id: inletFlowText
        anchors.left: parent.left
        anchors.verticalCenter: parent.verticalCenter
        anchors.leftMargin: 2
        text: "▼" + root.inletFlow.toFixed(0)
        font.pixelSize: 7
        color: root._textMutedColor
        visible: root.inletFlow > 0
        rotation: -90
    }

    Text {
        id: outletFlowText
        anchors.right: parent.right
        anchors.verticalCenter: parent.verticalCenter
        anchors.rightMargin: 2
        text: "▲" + root.outletFlow.toFixed(0)
        font.pixelSize: 7
        color: root._textMutedColor
        visible: root.outletFlow > 0
        rotation: 90
    }
}
