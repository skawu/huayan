pragma ComponentBehavior: Bound

import QtQuick

/*!
    \qmltype HyGauge
    \brief Industrial analog gauge with real-time tag value and quality stamp.

    Displays a rotating pointer gauge with:
    - Color-coded value arc (green=normal, orange=warning, red=alarm)
    - Quality stamp indicator (Good=green, Bad=red, Uncertain=yellow)
    - Tag path label and unit display
    - Smooth pointer animation on value changes
*/

import "../theme" as Theme
Item {
    property var tokens: Theme.HyDesignTokens
    id: root

    // ── Public Properties ──────────────────────────────────────

    /// Current value
    property real value: 0.0

    /// Gauge range minimum
    property real rangeMin: 0.0

    /// Gauge range maximum
    property real rangeMax: 100.0

    /// Engineering unit string
    property string unit: ""

    /// Display label
    property string label: ""

    /// Full tag path (area/device/tag) for binding
    property string tagPath: ""

    /// Tag quality code: 0=Good, 1=Bad, 2=Uncertain
    property int tagQuality: 0

    /// Tag freshness (canonical TagFreshness): "never-observed" | "fresh" | "stale"。
    /// 用于诚实呈现：无样本/陈旧不得被误读为实时 Good（#1177 阶段②诚实合规）。
    property string tagFreshness: "never-observed"

    /// High alarm threshold
    property real alarmHigh: 90.0

    /// High warning threshold
    property real warnHigh: 80.0

    /// Display decimals
    property int decimals: 1

    implicitWidth: 160
    implicitHeight: 180

    // ── Color helpers ──────────────────────────────────────────
    readonly property color colorGood:    tokens.colorSuccess
    readonly property color colorBad:     tokens.pageDanger
    readonly property color colorUncertain: tokens.pageWarningAmber

    readonly property color qualityBadBg:    tokens.stateBgAlarm
    readonly property color qualityUncertainBg: tokens.stateBgWarn
    readonly property color qualityGoodBg:    tokens.stateBgOk

    readonly property color colorNormal:  tokens.colorSuccess
    readonly property color colorWarning: tokens.colorWarning
    readonly property color colorAlarm:   tokens.pageDanger

    // ── Computed status colors ─────────────────────────────────
    readonly property color __valueColor:
        value > alarmHigh ? colorAlarm :
        value > warnHigh  ? colorWarning :
        colorNormal

    // 新鲜度优先于质量：无样本(never-observed)/陈旧(stale) 必须显式标出，不得冒充实时 Good。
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

    readonly property color __qualityBgColor:
        tagQuality === 0 ? qualityGoodBg :
        tagQuality === 1 ? qualityBadBg :
        tagQuality === 2 ? qualityUncertainBg :
        qualityGoodBg

    // ── Gauge dimensions ───────────────────────────────────────
    readonly property real __gaugeSize: Math.min(width, height - 40)
    readonly property real __cx: width / 2
    readonly property real __cy: __gaugeSize / 2 + 10

    // ── Visual ─────────────────────────────────────────────────
    Rectangle {
        anchors.fill: parent
        radius: 8
        color: __qualityBgColor
        border.width: 1
        border.color: __qualityColor

        // ── Canvas gauge ───────────────────────────────────────
        Canvas {
            id: gaugeCanvas
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            height: __gaugeSize
            antialiasing: true

            onPaint: {
                var ctx = gaugeCanvas.getContext("2d")
                var w = gaugeCanvas.width
                var h = gaugeCanvas.height
                ctx.clearRect(0, 0, w, h)

                var cx = w / 2
                var cy = h / 2 + 8
                var r = Math.min(w, h) / 2 - 10
                var arcStart = Math.PI * 0.75
                var arcEnd = Math.PI * 2.25
                var arcRange = arcEnd - arcStart

                // Background arc
                ctx.beginPath()
                ctx.arc(cx, cy, r, arcStart, arcEnd)
                ctx.strokeStyle = tokens.colorBorder
                ctx.lineWidth = 10
                ctx.stroke()

                // Warning zone (yellow)
                var warnStartAngle = arcStart + ((root.warnHigh - root.rangeMin) / (root.rangeMax - root.rangeMin)) * arcRange
                var alarmStartAngle = arcStart + ((root.alarmHigh - root.rangeMin) / (root.rangeMax - root.rangeMin)) * arcRange
                ctx.beginPath()
                ctx.arc(cx, cy, r, warnStartAngle, alarmStartAngle)
                ctx.strokeStyle = tokens.stateBorderWarn
                ctx.lineWidth = 10
                ctx.stroke()

                // Alarm zone (red)
                ctx.beginPath()
                ctx.arc(cx, cy, r, alarmStartAngle, arcEnd)
                ctx.strokeStyle = tokens.stateBorderAlarm
                ctx.lineWidth = 10
                ctx.stroke()

                // Value arc
                var valAngle = arcStart + ((root.value - root.rangeMin) / (root.rangeMax - root.rangeMin)) * arcRange
                valAngle = Math.min(valAngle, arcEnd)
                valAngle = Math.max(valAngle, arcStart + 0.01)

                ctx.beginPath()
                ctx.arc(cx, cy, r, arcStart, valAngle)
                ctx.strokeStyle = root.__valueColor
                ctx.lineWidth = 10
                ctx.lineCap = "round"
                ctx.stroke()

                // Ticks
                for (var i = 0; i <= 10; i++) {
                    var tickAngle = arcStart + (i / 10) * arcRange
                    ctx.beginPath()
                    ctx.moveTo(cx + Math.cos(tickAngle) * (r - 8), cy + Math.sin(tickAngle) * (r - 8))
                    ctx.lineTo(cx + Math.cos(tickAngle) * (r + 2), cy + Math.sin(tickAngle) * (r + 2))
                    ctx.strokeStyle = tokens.pageTextMuted
                    ctx.lineWidth = i % 5 === 0 ? 2 : 1
                    ctx.stroke()
                }

                // Value text（无样本时显 "—"，不冒充实时值）
                ctx.fillStyle = root.__valueColor
                ctx.font = "bold 22px 'Noto Sans SC'"
                ctx.textAlign = "center"
                ctx.textBaseline = "middle"
                ctx.fillText(root.tagFreshness === "never-observed" ? "—"
                            : root.value.toFixed(root.decimals), cx, cy - 6)

                // Unit
                ctx.fillStyle = tokens.pageAccentSoft
                ctx.font = "11px 'Noto Sans SC'"
                ctx.fillText(root.unit, cx, cy + 16)
            }
        }

        // Quality stamp indicator (bottom-left of gauge face)
        Rectangle {
            anchors.left: parent.left
            anchors.bottom: labelText.top
            anchors.margins: 6
            width: qualityDot.width + qualityLabel.width + 8
            height: 20
            radius: 10
            color: root.__qualityColor
            opacity: 0.9

            Rectangle {
                id: qualityDot
                anchors.left: parent.left
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 5
                width: 8
                height: 8
                radius: 4
                color: "white"
            }

            Text {
                id: qualityLabel
                anchors.left: qualityDot.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.leftMargin: 4
                text: root.__qualityLabel
                font.pixelSize: 10
                font.bold: true
                color: "white"
            }
        }

        // Label below gauge
        Text {
            id: labelText
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: 4
            text: root.label
            font.pixelSize: 11
            color: tokens.pageAccentSoft
            elide: Text.ElideRight
            width: parent.width - 16
            horizontalAlignment: Text.AlignHCenter
        }
    }
}
