pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property string title: ""
    property var dataSeries: []
    property int timeRange: 3600
    property bool showCursor: true
    property real yAxisMin: 0.0
    property real yAxisMax: 100.0
    property var thresholdLines: []
    property int currentState: 0

    onDataSeriesChanged: { canvas.requestPaint() }
    onThresholdLinesChanged: { canvas.requestPaint() }

    Rectangle {
        anchors.fill: parent
        color: ThemeTokens.colorBgSurface
        radius: ThemeTokens.radiusMd
        border.width: 1
        border.color: ThemeTokens.colorBorder
    }

    Text {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.margins: 8
        text: root.title
        font.pixelSize: ThemeTokens.fontSm
        font.family: ThemeTokens.fontBody
        color: ThemeTokens.colorTextSecondary
        visible: root.title !== ""
    }

    Canvas {
        id: canvas
        anchors.fill: parent
        anchors.margins: 4
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            if (root.dataSeries.length < 2) return

            var padding = 20
            var plotW = width - padding * 2
            var plotH = height - padding * 2

            // draw grid
            ctx.strokeStyle = "#E0E0E0"
            ctx.lineWidth = 0.5
            for (var i = 0; i <= 4; i++) {
                var y = padding + (plotH / 4) * i
                ctx.beginPath()
                ctx.moveTo(padding, y)
                ctx.lineTo(padding + plotW, y)
                ctx.stroke()
            }

            // draw threshold lines
            ctx.setLineDash([4, 4])
            for (var t = 0; t < root.thresholdLines.length; t++) {
                var th = root.thresholdLines[t]
                var thy = padding + plotH - ((th.value - root.yAxisMin) / (root.yAxisMax - root.yAxisMin)) * plotH
                ctx.strokeStyle = th.color || "#F44336"
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(padding, thy)
                ctx.lineTo(padding + plotW, thy)
                ctx.stroke()
            }
            ctx.setLineDash([])

            // draw line
            var stepX = plotW / (root.dataSeries.length - 1 || 1)
            ctx.strokeStyle = currentState === 2 ? "#F44336" : "#4CAF50"
            ctx.lineWidth = 2
            ctx.beginPath()
            for (var j = 0; j < root.dataSeries.length; j++) {
                var x = padding + j * stepX
                var yVal = padding + plotH - ((root.dataSeries[j].value - root.yAxisMin) / (root.yAxisMax - root.yAxisMin)) * plotH
                if (j === 0) ctx.moveTo(x, yVal)
                else ctx.lineTo(x, yVal)
            }
            ctx.stroke()
        }
    }

    Text {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 4
        text: currentState === 3 ? "离线" : currentState === 4 ? "数据过期" : ""
        font.pixelSize: 10
        color: "#9E9E9E"
        visible: currentState >= 3
    }
}