pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyTrend
    \brief Mini trend sparkline for real-time data display.

    Shows the last N data points as a compact sparkline with:
    - Auto-scaling Y axis
    - Color-coded line (green=normal, orange=warning, red=alarm)
    - Current value label
    - Quality stamp indicator
    - Smooth updates
*/

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Array of data points [{value, quality}]
    property var dataPoints: []

    /// Maximum number of data points to display
    property int maxPoints: 60

    /// Current value (latest)
    property real value: 0.0

    /// Full tag path for binding
    property string tagPath: ""

    /// Tag quality: 0=Good, 1=Bad, 2=Uncertain
    property int tagQuality: 0

    /// Tag freshness (canonical TagFreshness): "never-observed" | "fresh" | "stale"。
    /// 无样本/陈旧不得被误读为实时 Good（#1177 阶段②诚实合规）。
    property string tagFreshness: "never-observed"

    /// Display label
    property string label: ""

    /// Engineering unit
    property string unit: ""

    /// High alarm threshold (for line coloring)
    property real alarmHigh: 90.0

    /// Display color override
    property color lineColor: tokens.colorAccent

    implicitWidth: 200
    implicitHeight: 80

    // ── Quality colors ─────────────────────────────────────────
    readonly property color colorGood:    tokens.colorSuccess
    readonly property color colorBad:     tokens.pageDanger
    readonly property color colorUncertain: tokens.pageWarningAmber

    // 新鲜度优先于质量：无样本(never-observed)/陈旧(stale) 必须显式标出。
    readonly property color __qualityColor:
        tagFreshness === "never-observed" ? tokens.pageTextNeutral :
        tagFreshness === "stale" ? tokens.colorWarning :
        tagQuality === 0 ? colorGood :
        tagQuality === 1 ? colorBad :
        tagQuality === 2 ? colorUncertain :
        colorGood

    readonly property string __qualityLabel:
        tagFreshness === "never-observed" ? "无数据" :
        tagFreshness === "stale" ? "陈旧" :
        tagQuality === 0 ? "Good" :
        tagQuality === 1 ? "BAD" :
        tagQuality === 2 ? "Uncertain" : ""

    // ── Visual ─────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 6
        color: tokens.pageSurfaceRaised
        border.width: 1
        border.color: tokens.colorBorder

        // Sparkline canvas
        Canvas {
            id: trendCanvas
            anchors.fill: parent
            anchors.margins: 4
            antialiasing: true

            onPaint: {
                var ctx = trendCanvas.getContext("2d")
                var w = trendCanvas.width
                var h = trendCanvas.height
                ctx.clearRect(0, 0, w, h)

                var data = root.dataPoints
                if (!data || data.length < 2) {
                    ctx.fillStyle = tokens.pageTextDim
                    ctx.font = "11px 'Noto Sans SC'"
                    ctx.textAlign = "center"
                    ctx.fillText("No data", w / 2, h / 2 + 4)
                    return
                }

                // Find min/max
                var minVal = Infinity, maxVal = -Infinity
                for (var i = 0; i < data.length; i++) {
                    var v = data[i].value !== undefined ? data[i].value : data[i]
                    if (v < minVal) minVal = v
                    if (v > maxVal) maxVal = v
                }
                if (minVal === maxVal) {
                    minVal -= 10
                    maxVal += 10
                }

                var range = maxVal - minVal
                var padding = range * 0.1
                minVal -= padding
                maxVal += padding

                // Draw grid line
                ctx.strokeStyle = tokens.pageSurfaceRaised
                ctx.lineWidth = 0.5
                ctx.beginPath()
                ctx.moveTo(0, h / 2)
                ctx.lineTo(w, h / 2)
                ctx.stroke()

                // Draw sparkline
                var plotLeft = 0
                var plotRight = w
                var plotTop = 0
                var plotBottom = h
                var plotW = plotRight - plotLeft
                var plotH = plotBottom - plotTop

                ctx.strokeStyle = root.__qualityColor
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                ctx.lineCap = "round"
                ctx.beginPath()

                var stepX = plotW / Math.max(data.length - 1, 1)
                for (var di = 0; di < data.length; di++) {
                    var dv = data[di].value !== undefined ? data[di].value : data[di]
                    var px = plotLeft + di * stepX
                    var py = plotTop + plotH - ((dv - minVal) / (maxVal - minVal)) * plotH
                    if (di === 0) ctx.moveTo(px, py)
                    else ctx.lineTo(px, py)
                }
                ctx.stroke()

                // Fill area under the line
                ctx.lineTo(plotLeft + (data.length - 1) * stepX, plotBottom)
                ctx.lineTo(0, plotBottom)
                ctx.closePath()
                ctx.fillStyle = root.__qualityColor
                ctx.globalAlpha = 0.1
                ctx.fill()
                ctx.globalAlpha = 1.0
            }
        }

        // Label (top-left)
        Text {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: 6
            text: root.label
            font.pixelSize: 10
            color: tokens.pageTextMutedAlt
        }

        // Value (top-right)（无样本时显 "—"，不冒充实时值）
        Text {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 6
            text: root.tagFreshness === "never-observed" ? "—"
                  : root.value.toFixed(1) + (root.unit ? " " + root.unit : "")
            font.pixelSize: 12
            font.bold: true
            color: root.__qualityColor
        }

        // Quality label (bottom-left)：显式标注 无数据/陈旧/Good/BAD/Uncertain
        Text {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.margins: 6
            text: root.__qualityLabel
            font.pixelSize: 9
            font.bold: true
            color: root.__qualityColor
        }

        // Quality dot (bottom-right)
        Rectangle {
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.margins: 6
            width: 8
            height: 8
            radius: 4
            color: root.__qualityColor
        }
    }
}
