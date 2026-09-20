pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../theme" as Theme
/*!
    \qmltype HyTrendPanel
    \brief Full-size historical trend chart for Huayan Runtime.

    Features:
    - Canvas-based multi-tag trend chart rendering
    - Time range selector: preset buttons (1h/6h/24h) + custom date picker
    - Multi-tag overlay with colored lines and legend
    - Zoom/pan basic interaction via drag
    - HTTP data fetching from history service (port 8086)
    - Industrial dark theme following HyDesignTokens

    Data protocol:
        Fetches from GET /api/v1/trend?tags=a,b&from=ISO&to=ISO
        Response: { tags: [...], data: { tagName: [{ts, value, quality}, ...] } }
*/

Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// History service URL
    property string serviceUrl: "http://localhost:8086"

    /// Tags to display (comma-separated: "tag1,tag2")
    property string tagList: ""

    /// Tag display labels
    property var tagLabels: ({})

    /// Tag units
    property var tagUnits: ({})

    /// Time range preset in hours (1, 6, 24)
    property int rangeHours: 6

    /// Custom time range
    property string fromTime: ""
    property string toTime: ""

    /// Chart title
    property string title: "Historical Trend"

    /// Y-axis label
    property string yLabel: "Value"

    /// Auto-refresh enabled
    property bool autoRefresh: false

    /// Refresh interval in seconds
    property int refreshInterval: 10

    /// Is data loading
    readonly property bool loading: __http.status === XmlHttpRequest.LOADING

    // ── Colors ─────────────────────────────────────────────────
    property var tagColors: [
        tokens.colorAccent, tokens.colorSuccess, tokens.colorWarning, tokens.colorDanger,
        tokens.chartSeries3, tokens.chartSeries2, tokens.pageWarningSoft, tokens.shadowColorBase,
        tokens.pageTextDim, tokens.chartSeries4
    ]

    readonly property color colorBg: tokens.colorBgBase
    readonly property color colorGrid: tokens.pageSurfaceRaised
    readonly property color colorGridLine: tokens.pageSurfaceRaised
    readonly property color colorText: tokens.pageTextMutedAlt
    readonly property color colorTextValue: tokens.colorTextPrimary
    readonly property color colorBorder: tokens.pageSurfaceRaised

    implicitWidth: 600
    implicitHeight: 400
    color: colorBg
    radius: 8
    border.width: 1
    border.color: colorBorder

    // ── Internal State ─────────────────────────────────────────
    property var __trendData: ({})
    property var __tagNames: []
    property var __activeTags: []

    // Pan/zoom state
    property real __panOffsetX: 0
    property real __zoomLevel: 1.0
    property real __dragStartX: 0

    // ── HTTP Client ────────────────────────────────────────────
    QtObject {
        id: __http

        property int status: 0
        property var responseData: null

        function fetchTrend() {
            if (!root.tagList) return

            var tagNames = root.tagList.split(",").map(function(t) {
                return t.trim()
            }).filter(function(t) { return t.length > 0 })

            if (tagNames.length === 0) return

            // Build time range
            var to = root.toTime
            var from = root.fromTime
            if (!to || !from) {
                var now = new Date()
                to = now.toISOString()
                from = new Date(now.getTime() - root.rangeHours * 3600000).toISOString()
            }

            var url = root.serviceUrl + "/api/v1/trend"
                + "?tags=" + encodeURIComponent(tagNames.join(","))
                + "&from=" + encodeURIComponent(from)
                + "&to=" + encodeURIComponent(to)
                + "&limit=5000"

            var xhr = new XMLHttpRequest()
            xhr.open("GET", url)
            xhr.onreadystatechange = function() {
                __http.status = xhr.readyState
                if (xhr.readyState === XMLHttpRequest.DONE) {
                    if (xhr.status === 200) {
                        try {
                            var resp = JSON.parse(xhr.responseText)
                            __http.responseData = resp
                            root.__trendData = resp.data || {}
                            root.__tagNames = resp.tags || []
                            root.__activeTags = root.__tagNames.slice()
                            root.__panOffsetX = 0
                            root.__zoomLevel = 1.0
                            trendChart.requestPaint()
                        } catch (e) {
                            console.warn("HyTrendPanel: parse error", e)
                        }
                    } else {
                        console.warn("HyTrendPanel: HTTP", xhr.status, xhr.responseText)
                    }
                }
            }
            xhr.send()
        }
    }

    // ── Auto-refresh timer ─────────────────────────────────────
    Timer {
        interval: root.refreshInterval * 1000
        running: root.autoRefresh && root.tagList !== ""
        repeat: true
        onTriggered: __http.fetchTrend()
    }

    // ── Layout ─────────────────────────────────────────────────
    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 8
        spacing: 6

        // ── Header: Title + Controls ───────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            // Title
            Text {
                text: root.title
                font.pixelSize: 14
                font.bold: true
                color: colorTextValue
            }

            Item { Layout.fillWidth: true }

            // Time range presets
            RowLayout {
                spacing: 4

                Repeater {
                    model: [1, 6, 24]

                    Rectangle {
                        property int hours: modelData
                        Layout.preferredWidth: label.width + 16
                        Layout.preferredHeight: 24
                        radius: 4
                        color: root.rangeHours === hours ? tokens.pageAccentStrong : tokens.pageSurfaceRaised
                        border.width: 1
                        border.color: root.rangeHours === hours ? tokens.pageAccentStrong : tokens.pageSurfaceRaised

                        Text {
                            id: label
                            anchors.centerIn: parent
                            text: hours + "h"
                            font.pixelSize: 11
                            color: root.rangeHours === hours ? tokens.colorTextPrimary : tokens.pageTextMuted
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.rangeHours = hours
                                __http.fetchTrend()
                            }
                        }
                    }
                }
            }

            // Refresh button
            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 24
                radius: 4
                color: tokens.pageSurfaceRaised
                border.width: 1
                border.color: tokens.pageSurfaceRaised

                Text {
                    anchors.centerIn: parent
                    text: "↻"
                    font.pixelSize: 14
                    color: tokens.pageTextMuted
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: __http.fetchTrend()
                }
            }
        }

        // ── Chart Area ─────────────────────────────────────────
        Canvas {
            id: trendChart
            Layout.fillWidth: true
            Layout.fillHeight: true
            antialiasing: true

            onPaint: {
                var ctx = trendChart.getContext("2d")
                var w = trendChart.width
                var h = trendChart.height
                ctx.clearRect(0, 0, w, h)

                // Layout margins
                var marginTop = 10
                var marginBottom = 30
                var marginLeft = 50
                var marginRight = 20
                var plotLeft = marginLeft
                var plotTop = marginTop
                var plotRight = w - marginRight
                var plotBottom = h - marginBottom
                var plotW = plotRight - plotLeft
                var plotH = plotBottom - plotTop

                drawGrid(ctx, plotLeft, plotTop, plotW, plotH)
                drawData(ctx, plotLeft, plotTop, plotW, plotH)
                drawLegend(ctx, w, h)
                drawLoading(ctx, w, h)
                drawTooltip(ctx, w, h)
            }

            // ── Draw grid ───────────────────────────────────────
            function drawGrid(ctx, left, top, w, h) {
                // Background
                ctx.fillStyle = tokens.pageSurfaceDeep
                ctx.fillRect(left, top, w, h)

                // Horizontal grid lines
                var gridLines = 5
                ctx.strokeStyle = tokens.pageSurfaceRaised
                ctx.lineWidth = 0.5
                for (var i = 0; i <= gridLines; i++) {
                    var y = top + (h * i / gridLines)
                    ctx.beginPath()
                    ctx.moveTo(left, y)
                    ctx.lineTo(left + w, y)
                    ctx.stroke()
                }

                // Vertical grid lines
                var vLines = 6
                for (var j = 0; j <= vLines; j++) {
                    var x = left + (w * j / vLines)
                    ctx.beginPath()
                    ctx.moveTo(x, top)
                    ctx.lineTo(x, top + h)
                    ctx.stroke()
                }

                // Border
                ctx.strokeStyle = tokens.pageSurfaceRaised
                ctx.lineWidth = 1
                ctx.strokeRect(left, top, w, h)
            }

            // ── Draw data series ────────────────────────────────
            function drawData(ctx, left, top, w, h) {
                var data = root.__trendData
                var activeTags = root.__activeTags
                if (!activeTags || activeTags.length === 0) return

                // Compute global min/max across all active tags
                // Apply pan/zoom
                var offsetX = root.__panOffsetX
                var zoom = root.__zoomLevel
                var visibleW = w * zoom
                var visibleLeft = left - offsetX * zoom

                var minVal = Infinity
                var maxVal = -Infinity
                var minTs = Infinity
                var maxTs = -Infinity

                for (var ti = 0; ti < activeTags.length; ti++) {
                    var tag = activeTags[ti]
                    var points = data[tag]
                    if (!points || points.length === 0) continue
                    for (var pi = 0; pi < points.length; pi++) {
                        var p = points[pi]
                        var ts = new Date(p.ts).getTime()
                        if (ts < minTs) minTs = ts
                        if (ts > maxTs) maxTs = ts
                        if (p.value < minVal) minVal = p.value
                        if (p.value > maxVal) maxVal = p.value
                    }
                }

                if (minVal === Infinity) return
                if (minVal === maxVal) { minVal -= 10; maxVal += 10 }

                var range = maxVal - minVal
                var padding = range * 0.05
                minVal -= padding
                maxVal += padding
                var tsRange = maxTs - minTs
                if (tsRange <= 0) tsRange = 3600000

                // Draw each tag series
                for (var si = 0; si < activeTags.length; si++) {
                    var seriesTag = activeTags[si]
                    var seriesPoints = data[seriesTag]
                    if (!seriesPoints || seriesPoints.length < 1) continue

                    var color = root.tagColors[si % root.tagColors.length]

                    // Draw line
                    ctx.strokeStyle = color
                    ctx.lineWidth = 2
                    ctx.lineJoin = "round"
                    ctx.lineCap = "round"
                    ctx.beginPath()

                    var firstPoint = true
                    for (var spi = 0; spi < seriesPoints.length; spi++) {
                        var sp = seriesPoints[spi]
                        var sts = new Date(sp.ts).getTime()
                        var px = left + ((sts - minTs) / tsRange) * w
                        var py = top + h - ((sp.value - minVal) / (maxVal - minVal)) * h

                        if (firstPoint) {
                            ctx.moveTo(px, py)
                            firstPoint = false
                        } else {
                            ctx.lineTo(px, py)
                        }

                        // Draw quality markers for bad/uncertain
                        if (sp.quality && sp.quality !== 0) {
                            ctx.save()
                            ctx.fillStyle = sp.quality === 1 ? tokens.pageDanger : tokens.pageWarningAmber
                            ctx.beginPath()
                            ctx.arc(px, py, 3, 0, 2 * Math.PI)
                            ctx.fill()
                            ctx.restore()
                        }
                    }
                    ctx.stroke()

                    // Fill area under curve
                    if (seriesPoints.length > 1) {
                        var lastPx = left + ((new Date(seriesPoints[seriesPoints.length - 1].ts).getTime() - minTs) / tsRange) * w
                        ctx.lineTo(lastPx, top + h)
                        ctx.lineTo(left + ((new Date(seriesPoints[0].ts).getTime() - minTs) / tsRange) * w, top + h)
                        ctx.closePath()
                        ctx.fillStyle = color
                        ctx.globalAlpha = 0.05
                        ctx.fill()
                        ctx.globalAlpha = 1.0
                    }
                }

                // Y-axis labels
                ctx.fillStyle = tokens.pageTextDim
                ctx.font = "10px 'Noto Sans SC'"
                ctx.textAlign = "right"
                for (var yi = 0; yi <= 5; yi++) {
                    var val = maxVal - (maxVal - minVal) * yi / 5
                    var yPos = top + h * yi / 5
                    ctx.fillText(val.toFixed(1), left - 6, yPos + 3)
                }

                // X-axis time labels
                ctx.textAlign = "center"
                for (var xi = 0; xi <= 6; xi++) {
                    var tsVal = minTs + tsRange * xi / 6
                    var d = new Date(tsVal)
                    var label = d.getHours().toString().padStart(2, "0") + ":"
                        + d.getMinutes().toString().padStart(2, "0")
                    var xPos = left + w * xi / 6
                    ctx.fillText(label, xPos, top + h + 16)
                }
            }

            // ── Draw legend ─────────────────────────────────────
            function drawLegend(ctx, w, h) {
                var activeTags = root.__activeTags
                if (!activeTags || activeTags.length === 0) return
                if (activeTags.length === 1 && !root.__trendData[activeTags[0]]) return

                var x = 56
                var y = 14
                ctx.textAlign = "left"
                ctx.font = "10px 'Noto Sans SC'"

                for (var i = 0; i < activeTags.length; i++) {
                    var tag = activeTags[i]
                    var color = root.tagColors[i % root.tagColors.length]
                    var label = root.tagLabels[tag] || tag
                    var unit = root.tagUnits[tag] || ""

                    // Color swatch
                    ctx.fillStyle = color
                    ctx.fillRect(x, y - 6, 10, 10)

                    // Label
                    ctx.fillStyle = tokens.colorTextPrimary
                    var displayLabel = label + (unit ? " (" + unit + ")" : "")
                    ctx.fillText(displayLabel, x + 14, y + 2)
                    x += ctx.measureText(displayLabel).width + 28
                }
            }

            // ── Draw loading indicator ──────────────────────────
            function drawLoading(ctx, w, h) {
                if (!root.loading) return
                ctx.fillStyle = tokens.pageTextMutedAlt
                ctx.font = "13px 'Noto Sans SC'"
                ctx.textAlign = "center"
                ctx.fillText("Loading...", w / 2, h / 2)
            }

            // ── Draw empty state ────────────────────────────────
            function drawTooltip(ctx, w, h) {
                var activeTags = root.__activeTags
                if (activeTags && activeTags.length > 0) return
                if (root.loading) return
                ctx.fillStyle = tokens.pageTextDim
                ctx.font = "13px 'Noto Sans SC'"
                ctx.textAlign = "center"
                ctx.fillText("No data — select tags and time range", w / 2, h / 2 - 10)
            }

            // ── Mouse interaction ───────────────────────────────
            MouseArea {
                anchors.fill: parent
                hoverEnabled: true

                onPressed: function(mouse) {
                    root.__dragStartX = mouse.x
                }

                onPositionChanged: function(mouse) {
                    if (pressed) {
                        root.__panOffsetX += (root.__dragStartX - mouse.x)
                        root.__dragStartX = mouse.x
                        trendChart.requestPaint()
                    }
                }

                onWheel: function(wheel) {
                    var delta = wheel.angleDelta.y / 120
                    root.__zoomLevel = Math.max(0.5, Math.min(5.0,
                        root.__zoomLevel + delta * 0.2))
                    trendChart.requestPaint()
                }
            }
        }

        // ── Tag Selector Row ────────────────────────────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Text {
                text: "Tags:"
                font.pixelSize: 11
                color: tokens.pageTextMuted
            }

            Repeater {
                model: root.__tagNames

                Rectangle {
                    required property string modelData
                    required property int index

                    property string tagName: modelData
                    property bool isActive: root.__activeTags.indexOf(tagName) >= 0

                    Layout.preferredWidth: tagLabel.width + 16
                    Layout.preferredHeight: 22
                    radius: 4
                    color: isActive ? root.tagColors[index % root.tagColors.length]
                                    : tokens.pageSurfaceRaised
                    border.width: 1
                    border.color: isActive ? root.tagColors[index % root.tagColors.length]
                                           : tokens.pageSurfaceRaised

                    Text {
                        id: tagLabel
                        anchors.centerIn: parent
                        text: root.tagLabels[tagName] || tagName
                        font.pixelSize: 10
                        color: isActive ? "#FFFFFF" : tokens.pageTextDim
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            var active = root.__activeTags.slice()
                            var idx = active.indexOf(tagName)
                            if (idx >= 0) {
                                active.splice(idx, 1)
                            } else {
                                active.push(tagName)
                            }
                            root.__activeTags = active
                            trendChart.requestPaint()
                        }
                    }
                }
            }

            Item { Layout.fillWidth: true }

            // Loading spinner
            Text {
                text: root.loading ? "⟳" : ""
                font.pixelSize: 14
                color: tokens.pageTextMuted
                visible: root.loading
            }
        }
    }

    // ── Component lifecycle ──────────────────────────────────────
    Component.onCompleted: {
        if (root.tagList) {
            __http.fetchTrend()
        }
    }

    onTagListChanged: {
        __http.fetchTrend()
    }

    onRangeHoursChanged: {
        __http.fetchTrend()
    }
}
