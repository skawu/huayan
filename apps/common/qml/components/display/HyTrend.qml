pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

/*!
    \qmltype HyTrend
    \inqmlmodule Huayan.Components
    \brief Interactive multi-curve trend chart with time range selector, zoom, and legend.

    Supports up to 6 curves simultaneously with auto-scaling Y-axis, mouse drag
    to zoom into a time region, and interactive legend for show/hide toggling.

    \b Backward-compatible: if \c dataSeries (old API) is provided without \c curves,
    it is automatically treated as a single curve for drawing.
*/

Item {
    id: root

    // ════════════════════════════════════════════════════════════════
    // Backward Compat API (unchanged signatures)
    // ════════════════════════════════════════════════════════════════

    /*! Chart title displayed in the top-left corner. */
    property string title: ""

    /*! \deprecated Single data series for backward compatibility.
        Array of \c {value: number} objects.
        Ignored when \c curves is non-empty. */
    property var dataSeries: []

    /*! \deprecated Time range hint in seconds. Mapped internally to affect
        the visible window width when using the old \c dataSeries API. */
    property int timeRange: 3600

    /*! \deprecated Cursor crosshair visibility flag (reserved). */
    property bool showCursor: true

    /*! \deprecated Minimum Y-axis value when using old \c dataSeries API. */
    property real yAxisMin: 0.0

    /*! \deprecated Maximum Y-axis value when using old \c dataSeries API. */
    property real yAxisMax: 100.0

    /*! Array of threshold line descriptors \c {value, color}.
        Drawn as dashed horizontal lines across the plot area. */
    property var thresholdLines: []

    /*! Operational state code for the status indicator. */
    property int currentState: 0

    // ════════════════════════════════════════════════════════════════
    // New Multi-Curve API
    // ════════════════════════════════════════════════════════════════

    /*! Array of curve descriptors.
        Each entry: \c {name, color, data: [{time, value}]}.
        When non-empty, takes precedence over \c dataSeries.
        Maximum 6 curves recommended. */
    property var curves: []

    // ════════════════════════════════════════════════════════════════
    // Internal palette & state
    // ════════════════════════════════════════════════════════════════

    /*! Distinct curve colours visible against the dark card surface. */
    readonly property var __curveColors: [
        HyThemeTokens.colorAccent,  // blue
        HyThemeTokens.colorSuccess,  // green
        HyThemeTokens.colorWarning,  // orange
        HyThemeTokens.chartSeries4,  // pink
        HyThemeTokens.chartSeries3,  // purple
        HyThemeTokens.chartSeries2   // cyan
    ]

    /*! Time range presets displayed as selector buttons. */
    readonly property var __timeRangeOptions: [
        {label: "1h",  seconds: 3600},
        {label: "8h",  seconds: 28800},
        {label: "24h", seconds: 86400},
        {label: "7d",  seconds: 604800}
    ]

    /*! Index into \c __timeRangeOptions for the currently selected range. */
    property int __selectedRangeIndex: 2

    /*! Per-curve visibility flags, synchronised with \c __getEffectiveCurves(). */
    property var __curveVisible: []

    // ── Zoom state ──
    property real __dragStartX: -1
    property real __dragEndX: -1
    property bool  __isDragging: false
    property real __zoomStartTime: -1
    property real __zoomEndTime: -1

    // ── Plot layout margins (px inside Canvas) ──
    readonly property real __plotLeft:   50
    readonly property real __plotTop:    8
    readonly property real __plotRight:  12
    readonly property real __plotBottom: 28

    // ════════════════════════════════════════════════════════════════
    // Property change handlers
    // ════════════════════════════════════════════════════════════════

    onCurvesChanged:      { __resetZoom(); __syncCurveVisibility(); canvas.requestPaint() }
    onDataSeriesChanged:  { __resetZoom(); __syncCurveVisibility(); canvas.requestPaint() }
    onThresholdLinesChanged: { canvas.requestPaint() }

    // ════════════════════════════════════════════════════════════════
    // Helper functions
    // ════════════════════════════════════════════════════════════════

    /*! Returns the active curve descriptors — either from the new \c curves
        API, or synthesised from the legacy \c dataSeries property. */
    function __getEffectiveCurves() {
        if (root.curves && root.curves.length > 0)
            return root.curves

        if (root.dataSeries && root.dataSeries.length > 0) {
            var data = []
            for (var i = 0; i < root.dataSeries.length; i++) {
                var v = root.dataSeries[i]
                if (v === undefined || v === null) continue
                data.push({
                    time: i,
                    value: v.value !== undefined ? v.value : v
                })
            }
            if (data.length < 2) return []
            return [{
                name: root.title || "Series",
                color: root.__curveColors[0],
                data: data
            }]
        }
        return []
    }

    /*! Synchronises \c __curveVisible length with the number of effective curves. */
    function __syncCurveVisibility() {
        var count = root.__getEffectiveCurves().length
        var old = root.__curveVisible
        var arr = []
        for (var i = 0; i < count; i++)
            arr.push(i < old.length ? old[i] : true)
        root.__curveVisible = arr
    }

    /*! Returns the visible time window \c {start, end}.
        When zoomed in, returns the zoom region; otherwise returns
        Now – selectedRange from the latest data timestamp. */
    function __getVisibleTimeRange() {
        // Respect an active zoom
        if (root.__zoomEndTime > root.__zoomStartTime)
            return {start: root.__zoomStartTime, end: root.__zoomEndTime}

        var curves = root.__getEffectiveCurves()
        if (curves.length === 0 || !curves[0].data || curves[0].data.length === 0)
            return {start: 0, end: 1}

        // Find the latest timestamp across all curves
        var latest = -Infinity
        for (var c = 0; c < curves.length; c++) {
            var d = curves[c].data
            if (!d || d.length === 0) continue
            var t = d[d.length - 1].time
            if (t > latest) latest = t
        }
        if (latest === -Infinity) return {start: 0, end: 1}

        var rangeSec = root.__timeRangeOptions[root.__selectedRangeIndex].seconds

        // If data uses real epoch timestamps (time > 1e8) use seconds directly
        // Otherwise treat time as index and rangeSec as "number of points to show"
        if (latest > 100000000) {
            return {start: latest - rangeSec, end: latest}
        }
        // Index-based data: show last N points
        var startIdx = Math.max(0, latest - rangeSec / 60)
        return {start: startIdx, end: latest}
    }

    /*! Returns the visible Y range \c {min, max} for the visible window,
        automatically scaled with \c __niceScale(). */
    function __getVisibleYRange(timeRange) {
        var curves = root.__getEffectiveCurves()
        var minVal = Infinity, maxVal = -Infinity

        for (var c = 0; c < curves.length; c++) {
            if (c >= root.__curveVisible.length || !root.__curveVisible[c]) continue
            var data = curves[c].data
            if (!data) continue
            for (var i = 0; i < data.length; i++) {
                var dp = data[i]
                if (dp.time >= timeRange.start && dp.time <= timeRange.end) {
                    if (dp.value < minVal) minVal = dp.value
                    if (dp.value > maxVal) maxVal = dp.value
                }
            }
        }

        if (minVal === Infinity) { minVal = 0; maxVal = 100 }
        if (minVal === maxVal) { minVal -= 10; maxVal += 10 }

        // Pad by 10 %
        var range = maxVal - minVal
        minVal -= range * 0.1
        maxVal += range * 0.1

        // Apply nice rounding for clean axis labels
        return root.__niceScale(minVal, maxVal, 5)
    }

    /*! Compute "nice" numeric axis bounds — produces clean, human-readable
        tick values (e.g. 0, 20, 40, 60, 80, 100). */
    function __niceScale(min, max, maxTicks) {
        if (min === max) {
            min -= 1; max += 1
        }
        var range = max - min
        var roughStep = range / (maxTicks || 5)
        var mag = Math.pow(10, Math.floor(Math.log10(roughStep)))
        var residual = roughStep / mag
        var niceStep
        if (residual <= 1.5)      niceStep = 1 * mag
        else if (residual <= 3.5) niceStep = 2 * mag
        else if (residual <= 7.5) niceStep = 5 * mag
        else                      niceStep = 10 * mag

        var niceMin = Math.floor(min / niceStep) * niceStep
        var niceMax = Math.ceil(max / niceStep) * niceStep
        if (niceMin === niceMax) niceMax = niceMin + niceStep
        return {min: niceMin, max: niceMax, step: niceStep}
    }

    /*! Format a time value for X-axis labels.
        Epoch timestamps → HH:MM or MM/DD depending on range width.
        Index values → plain integer. */
    function __formatTime(t) {
        if (t > 100000000) {
            var d = new Date(t * 1000)
            var rangeSec = (root.__zoomEndTime > root.__zoomStartTime)
                ? (root.__zoomEndTime - root.__zoomStartTime)
                : root.__timeRangeOptions[root.__selectedRangeIndex].seconds
            if (rangeSec <= 86400) {
                var hh = ("0" + d.getHours()).slice(-2)
                var mm = ("0" + d.getMinutes()).slice(-2)
                return hh + ":" + mm
            }
            var mo = ("0" + (d.getMonth() + 1)).slice(-2)
            var dd = ("0" + d.getDate()).slice(-2)
            return mo + "/" + dd
        }
        return t.toFixed(0)
    }

    /*! Format a numeric value for Y-axis labels. */
    function __formatValue(v) {
        if (Math.abs(v) >= 1000) return v.toFixed(0)
        if (Math.abs(v) >= 10)   return v.toFixed(1)
        return v.toFixed(2)
    }

    /*! Reset zoom state back to the full time range. */
    function __resetZoom() {
        root.__zoomStartTime = -1
        root.__zoomEndTime = -1
        root.__dragStartX = -1
        root.__dragEndX = -1
        root.__isDragging = false
    }

    /*! Convert a time value to canvas X pixel coordinate. */
    function __timeToX(t, timeRange, plotW) {
        return root.__plotLeft
            + (t - timeRange.start) / (timeRange.end - timeRange.start) * plotW
    }

    /*! Convert a data value to canvas Y pixel coordinate. */
    function __valueToY(v, yRange, plotH) {
        return root.__plotTop
            + plotH - (v - yRange.min) / (yRange.max - yRange.min) * plotH
    }

    /*! Convert a canvas X pixel to time value (inverse of __timeToX). */
    function __xToTime(px, timeRange, plotW) {
        return timeRange.start
            + (px - root.__plotLeft) / plotW * (timeRange.end - timeRange.start)
    }

    // ════════════════════════════════════════════════════════════════
    // Visual layout
    // ════════════════════════════════════════════════════════════════

    implicitWidth: 320
    implicitHeight: 200

    // ── Card background ──
    Rectangle {
        anchors.fill: parent
        color: HyThemeTokens.colorBgSurface
        radius: HyThemeTokens.radiusMd
        border.width: 1
        border.color: HyThemeTokens.colorBorder
    }

    // ── Top bar: title + time range selector ──
    Item {
        id: topBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: HyThemeTokens.spaceSm
        height: 28

        Text {
            id: titleText
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            text: root.title
            font.pixelSize: HyThemeTokens.fontLabel
            font.family: HyThemeTokens.fontBody
            color: HyThemeTokens.colorTextSecondary
            elide: Text.ElideRight
            width: Math.max(40, parent.width - timeBtnRow.width - HyThemeTokens.spaceLg)
            visible: root.title !== ""
        }

        Row {
            id: timeBtnRow
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Repeater {
                model: root.__timeRangeOptions

                delegate: Rectangle {
                    required property var modelData
                    required property int index

                    width: 32
                    height: 22
                    radius: HyThemeTokens.radiusSm
                    color: root.__selectedRangeIndex === index
                           ? HyThemeTokens.colorAccent
                           : "transparent"
                    border.width: 1
                    border.color: root.__selectedRangeIndex === index
                                  ? HyThemeTokens.colorAccent
                                  : HyThemeTokens.colorBorder

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        font.pixelSize: HyThemeTokens.fontAux
                        font.family: HyThemeTokens.fontBody
                        color: root.__selectedRangeIndex === index
                               ? HyThemeTokens.onAccentText
                               : HyThemeTokens.colorTextSecondary
                    }

                    MouseArea {
                        anchors.fill: parent
                        hoverEnabled: true
                        onClicked: {
                            root.__selectedRangeIndex = index
                            root.__resetZoom()
                            canvas.requestPaint()
                        }
                        onEntered: {
                            if (root.__selectedRangeIndex !== index)
                                parent.color = HyThemeTokens.colorBgOverlay
                        }
                        onExited: {
                            if (root.__selectedRangeIndex !== index)
                                parent.color = "transparent"
                        }
                    }
                }
            }
        }
    }

    // ── Chart canvas ──
    Canvas {
        id: canvas
        anchors.top: topBar.bottom
        anchors.bottom: legendBar.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 4
        antialiasing: true

        onPaint: {
            var ctx = canvas.getContext("2d")
            ctx.clearRect(0, 0, canvas.width, canvas.height)

            var effectiveCurves = root.__getEffectiveCurves()
            if (effectiveCurves.length === 0) {
                ctx.fillStyle = HyThemeTokens.colorTextMuted
                ctx.font = HyThemeTokens.fontBody + "px " + HyThemeTokens.fontBody
                ctx.textAlign = "center"
                ctx.fillText("No data", canvas.width / 2, canvas.height / 2)
                return
            }

            root.__syncCurveVisibility()

            var timeRange = root.__getVisibleTimeRange()
            var yRange = root.__getVisibleYRange(timeRange)

            var pl = root.__plotLeft
            var pt = root.__plotTop
            var pr = root.__plotRight
            var pb = root.__plotBottom
            var pw = canvas.width - pl - pr
            var ph = canvas.height - pt - pb

            if (pw < 10 || ph < 10) return

            // ── helper: compute nice Y step ──
            var yStep = yRange.step

            // ════════════════════════════════════════════════════════
            // 1. Horizontal grid lines
            // ════════════════════════════════════════════════════════
            ctx.strokeStyle = HyThemeTokens.colorBorder
            ctx.lineWidth = 0.5
            var yGridStart = Math.ceil(yRange.min / yStep) * yStep
            var yGridCount = 0
            for (var yv = yGridStart; yv <= yRange.max + yStep * 0.01; yv += yStep) {
                var gy = root.__valueToY(yv, yRange, ph)
                ctx.beginPath()
                ctx.moveTo(pl, gy)
                ctx.lineTo(pl + pw, gy)
                ctx.stroke()
                yGridCount++
            }

            // ════════════════════════════════════════════════════════
            // 2. Vertical grid lines
            // ════════════════════════════════════════════════════════
            var vGridCount = 6
            for (var vi = 0; vi <= vGridCount; vi++) {
                var gx = pl + (pw / vGridCount) * vi
                ctx.beginPath()
                ctx.moveTo(gx, pt)
                ctx.lineTo(gx, pt + ph)
                ctx.stroke()
            }

            // ════════════════════════════════════════════════════════
            // 3. Y-axis labels
            // ════════════════════════════════════════════════════════
            ctx.fillStyle = HyThemeTokens.colorTextMuted
            ctx.font = HyThemeTokens.fontAux + "px " + HyThemeTokens.fontMono
            ctx.textAlign = "right"
            ctx.textBaseline = "middle"
            for (var yv2 = yGridStart; yv2 <= yRange.max + yStep * 0.01; yv2 += yStep) {
                var ly = root.__valueToY(yv2, yRange, ph)
                ctx.fillText(root.__formatValue(yv2), pl - 6, ly)
            }

            // ════════════════════════════════════════════════════════
            // 4. X-axis time labels
            // ════════════════════════════════════════════════════════
            ctx.fillStyle = HyThemeTokens.colorTextMuted
            ctx.font = HyThemeTokens.fontAux + "px " + HyThemeTokens.fontMono
            ctx.textAlign = "center"
            ctx.textBaseline = "top"
            for (var xi = 0; xi <= vGridCount; xi++) {
                var lx = pl + (pw / vGridCount) * xi
                var ts = timeRange.start + (timeRange.end - timeRange.start) / vGridCount * xi
                ctx.fillText(root.__formatTime(ts), lx, pt + ph + 6)
            }

            // ════════════════════════════════════════════════════════
            // 5. Threshold lines (backward compat)
            // ════════════════════════════════════════════════════════
            if (root.thresholdLines && root.thresholdLines.length > 0) {
                ctx.setLineDash([4, 4])
                ctx.lineWidth = 1
                for (var ti = 0; ti < root.thresholdLines.length; ti++) {
                    var th = root.thresholdLines[ti]
                    var thy = root.__valueToY(th.value, yRange, ph)
                    if (thy < pt || thy > pt + ph) continue
                    ctx.strokeStyle = th.color || HyThemeTokens.pageDanger
                    ctx.beginPath()
                    ctx.moveTo(pl, thy)
                    ctx.lineTo(pl + pw, thy)
                    ctx.stroke()

                    // Threshold label
                    ctx.setLineDash([])
                    ctx.fillStyle = th.color || HyThemeTokens.pageDanger
                    ctx.font = HyThemeTokens.fontAux + "px " + HyThemeTokens.fontMono
                    ctx.textAlign = "left"
                    ctx.textBaseline = "bottom"
                    ctx.fillText(th.label || "", pl + 4, thy - 2)
                    ctx.setLineDash([4, 4])
                }
                ctx.setLineDash([])
            }

            // ════════════════════════════════════════════════════════
            // 6. Curve data lines
            // ════════════════════════════════════════════════════════
            for (var ci = 0; ci < effectiveCurves.length; ci++) {
                if (ci >= root.__curveVisible.length || !root.__curveVisible[ci])
                    continue

                var curve = effectiveCurves[ci]
                var color = curve.color || root.__curveColors[ci % root.__curveColors.length]
                var data = curve.data
                if (!data || data.length < 2) continue

                ctx.strokeStyle = color
                ctx.lineWidth = 2
                ctx.lineJoin = "round"
                ctx.lineCap = "round"
                ctx.beginPath()

                var started = false
                for (var di = 0; di < data.length; di++) {
                    var dp = data[di]
                    if (dp.time < timeRange.start || dp.time > timeRange.end)
                        continue

                    var px = root.__timeToX(dp.time, timeRange, pw)
                    var py = root.__valueToY(dp.value, yRange, ph)

                    if (!started) {
                        ctx.moveTo(px, py)
                        started = true
                    } else {
                        ctx.lineTo(px, py)
                    }
                }
                ctx.stroke()
            }

            // ════════════════════════════════════════════════════════
            // 7. Zoom selection rectangle
            // ════════════════════════════════════════════════════════
            if (root.__isDragging) {
                var zx1 = Math.min(root.__dragStartX, root.__dragEndX)
                var zx2 = Math.max(root.__dragStartX, root.__dragEndX)
                var zw = zx2 - zx1
                if (zw > 5) {
                    ctx.fillStyle = "rgba(33, 150, 243, 0.12)"
                    ctx.fillRect(zx1, pt, zw, ph)
                    ctx.strokeStyle = HyThemeTokens.colorAccent
                    ctx.lineWidth = 1
                    ctx.setLineDash([3, 3])
                    ctx.strokeRect(zx1, pt, zw, ph)
                    ctx.setLineDash([])
                }
            }
        }
    }

    // ── Mouse interaction for chart zoom ──
    MouseArea {
        id: chartMouse
        anchors.fill: canvas
        anchors.margins: 4
        cursorShape: Qt.PointingHandCursor

        onPressed: function(mouse) {
            // Only respond if within plot area
            if (mouse.x < root.__plotLeft
                || mouse.x > canvas.width - root.__plotRight
                || mouse.y < root.__plotTop
                || mouse.y > canvas.height - root.__plotBottom)
                return

            root.__dragStartX = mouse.x
            root.__dragEndX = mouse.x
            root.__isDragging = true
        }

        onPositionChanged: function(mouse) {
            if (!root.__isDragging) return
            root.__dragEndX = Math.max(root.__plotLeft,
                               Math.min(mouse.x, canvas.width - root.__plotRight))
            canvas.requestPaint()
        }

        onReleased: function(mouse) {
            if (!root.__isDragging) return
            root.__isDragging = false

            var dragDist = Math.abs(root.__dragEndX - root.__dragStartX)
            if (dragDist < 8) {
                canvas.requestPaint()
                return
            }

            // Calculate time range from drag selection
            var effectiveCurves = root.__getEffectiveCurves()
            if (effectiveCurves.length === 0) { canvas.requestPaint(); return }

            var pw = canvas.width - root.__plotLeft - root.__plotRight
            if (pw <= 0) { canvas.requestPaint(); return }

            var timeRange = root.__getVisibleTimeRange()
            var t1 = root.__xToTime(Math.min(root.__dragStartX, root.__dragEndX), timeRange, pw)
            var t2 = root.__xToTime(Math.max(root.__dragStartX, root.__dragEndX), timeRange, pw)

            root.__zoomStartTime = Math.min(t1, t2)
            root.__zoomEndTime = Math.max(t1, t2)

            root.__dragStartX = -1
            root.__dragEndX = -1
            canvas.requestPaint()
        }

        onDoubleClicked: {
            root.__resetZoom()
            canvas.requestPaint()
        }
    }

    // ── Legend bar ──
    Row {
        id: legendBar
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottomMargin: HyThemeTokens.spaceXs
        anchors.leftMargin: HyThemeTokens.spaceSm
        anchors.rightMargin: HyThemeTokens.spaceSm
        height: 22
        spacing: HyThemeTokens.spaceMd
        clip: true

        Repeater {
            id: legendRepeater
            model: root.__getEffectiveCurves()

            delegate: Rectangle {
                id: legendItem
                required property var modelData
                required property int index

                width: legendLabel.implicitWidth + legendDot.width + HyThemeTokens.spaceXs + 6
                height: 20
                radius: 3
                color: (index < root.__curveVisible.length && root.__curveVisible[index])
                       ? "transparent"
                       : HyThemeTokens.colorBorderSoft
                visible: modelData.name && modelData.name !== ""

                // Click to toggle visibility
                property bool __isVisible: index < root.__curveVisible.length
                                           ? root.__curveVisible[index]
                                           : true

                Row {
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.leftMargin: 4
                    spacing: 4

                    Rectangle {
                        id: legendDot
                        width: 8
                        height: 8
                        radius: 4
                        anchors.verticalCenter: parent.verticalCenter
                        color: modelData.color
                               || root.__curveColors[index % root.__curveColors.length]
                        opacity: legendItem.__isVisible ? 1.0 : 0.4
                    }

                    Text {
                        id: legendLabel
                        anchors.verticalCenter: parent.verticalCenter
                        text: {
                            var name = modelData.name || ""
                            // Append latest value
                            var d = modelData.data
                            if (d && d.length > 0)
                                name += " " + root.__formatValue(d[d.length - 1].value)
                            return name
                        }
                        font.pixelSize: HyThemeTokens.fontAux
                        font.family: HyThemeTokens.fontMono
                        color: legendItem.__isVisible
                               ? HyThemeTokens.colorTextPrimary
                               : HyThemeTokens.colorTextMuted
                        elide: Text.ElideRight
                        maximumLineCount: 1
                    }
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        var arr = root.__curveVisible.slice()
                        arr[index] = !arr[index]
                        root.__curveVisible = arr
                        canvas.requestPaint()
                    }
                }
            }
        }
    }

    // ── State indicator (backward compat) ──
    Text {
        anchors.bottom: legendBar.top
        anchors.right: parent.right
        anchors.margins: HyThemeTokens.spaceXs
        text: currentState === 3 ? "离线"
            : currentState === 4 ? "数据过期"
            : ""
        font.pixelSize: HyThemeTokens.fontAux
        font.family: HyThemeTokens.fontBody
        color: HyThemeTokens.colorTextMuted
        visible: currentState >= 3
    }
}
