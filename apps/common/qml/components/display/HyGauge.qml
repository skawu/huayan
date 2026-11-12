pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Item {
    id: root

    property real value: 0.0
    property real rangeMin: 0.0
    property real rangeMax: 100.0
    property string unit: ""
    property real alarmHigh: 90.0
    property real alarmLow: 10.0
    property real warnHigh: 80.0
    property real warnLow: 20.0
    property int decimals: 1
    property string label: ""
    property int currentState: 0

    implicitWidth: 140
    implicitHeight: 140

    Rectangle {
        anchors.fill: parent
        radius: 70
        color: currentState === 2 ? HyThemeTokens.stateBgAlarm : currentState === 3 ? HyThemeTokens.stateBgWarn : HyThemeTokens.stateBgIdle
        border.width: 2
        border.color: currentState === 0 ? HyThemeTokens.colorSuccess : currentState === 2 ? HyThemeTokens.pageDanger : currentState === 3 ? HyThemeTokens.pageWarningAmber : HyThemeTokens.colorTextSecondary

        Canvas {
            anchors.fill: parent
            anchors.margins: 8
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)
                var cx = width / 2, cy = height / 2 + 5
                var r = Math.min(width, height) / 2 - 5

                // arc background
                ctx.beginPath()
                ctx.arc(cx, cy, r, Math.PI * 0.75, Math.PI * 2.25)
                ctx.strokeStyle = HyThemeTokens.colorTextPrimary
                ctx.lineWidth = 12
                ctx.stroke()

                // alarm zone (red)
                var alarmStart = Math.PI * 0.75 + (root.alarmHigh - root.rangeMin) / (root.rangeMax - root.rangeMin) * Math.PI * 1.5
                ctx.beginPath()
                ctx.arc(cx, cy, r, alarmStart, Math.PI * 2.25)
                ctx.strokeStyle = HyThemeTokens.stateBorderAlarm
                ctx.lineWidth = 12
                ctx.stroke()

                // warn zone (yellow)
                var warnStart = Math.PI * 0.75 + (root.warnHigh - root.rangeMin) / (root.rangeMax - root.rangeMin) * Math.PI * 1.5
                ctx.beginPath()
                ctx.arc(cx, cy, r, warnStart, alarmStart)
                ctx.strokeStyle = HyThemeTokens.stateBorderWarn
                ctx.lineWidth = 12
                ctx.stroke()

                // value arc
                var valAngle = Math.PI * 0.75 + ((root.value - root.rangeMin) / (root.rangeMax - root.rangeMin)) * Math.PI * 1.5
                ctx.beginPath()
                ctx.arc(cx, cy, r, Math.PI * 0.75, Math.min(valAngle, Math.PI * 2.25))
                ctx.strokeStyle = root.value > root.alarmHigh ? HyThemeTokens.pageDanger : root.value > root.warnHigh ? HyThemeTokens.colorWarning : HyThemeTokens.colorSuccess
                ctx.lineWidth = 12
                ctx.lineCap = "round"
                ctx.stroke()

                // ticks
                for (var i = 0; i <= 10; i++) {
                    var tickAngle = Math.PI * 0.75 + (i / 10) * Math.PI * 1.5
                    ctx.beginPath()
                    ctx.moveTo(cx + Math.cos(tickAngle) * (r - 6), cy + Math.sin(tickAngle) * (r - 6))
                    ctx.lineTo(cx + Math.cos(tickAngle) * (r + 2), cy + Math.sin(tickAngle) * (r + 2))
                    ctx.strokeStyle = HyThemeTokens.colorTextMuted
                    ctx.lineWidth = 1
                    ctx.stroke()
                }
            }
        }

        // pointer
        Rectangle {
            id: pointer
            anchors.centerIn: parent
            width: 4
            height: 50
            radius: 2
            color: currentState === 1 ? HyThemeTokens.colorTextSecondary : currentState === 2 ? HyThemeTokens.pageDanger : HyThemeTokens.colorBorderSoft
            transformOrigin: Item.Bottom
            rotation: 135 + ((root.value - root.rangeMin) / (root.rangeMax - root.rangeMin)) * 270

            Behavior on rotation {
                NumberAnimation { duration: 300; easing.type: Easing.OutQuad }
            }
        }

        // center dot
        Rectangle {
            anchors.centerIn: parent
            width: 12
            height: 12
            radius: 6
            color: "#333"
        }

        // value text
        Text {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -8
            text: root.value.toFixed(root.decimals)
            font.pixelSize: 18
            font.bold: true
            color: currentState === 2 ? HyThemeTokens.pageDanger : currentState === 4 ? HyThemeTokens.colorWarning : "#333"
        }
        Text {
            anchors.top: parent.verticalCenter
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 2
            text: root.unit
            font.pixelSize: 10
            color: HyThemeTokens.colorTextSecondary
        }
        Text {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: 4
            text: root.label
            font.pixelSize: 10
            color: HyThemeTokens.colorTextSecondary
        }
    }
}