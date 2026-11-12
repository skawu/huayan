import QtQuick
import QtQuick.Layouts

import "../../../common/qml/theme" as SharedTokens

Item {
    property var tokens: SharedTokens.HySharedDesignTokens
    id: root

    implicitWidth: 1920
    implicitHeight: 1080

    property color inkColor: tokens.pageTextPrimary
    property color mutedInkColor: tokens.pageTextSecondary
    property color panelColor: tokens.pageSurfaceDeep
    property color panelAltColor: tokens.pageSurfaceRaised
    property color panelSoftColor: tokens.pageSurfaceRaised
    property color borderColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentStrong
    property color highlightColor: tokens.pageAccentPrimary
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    // 深色渐变背景
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: tokens.pageSurfaceDeep }
            GradientStop { position: 0.5; color: tokens.pageSurfaceDeep }
            GradientStop { position: 1.0; color: tokens.pageSurfaceDeep }
        }
    }

    // Background grid
    Canvas {
        anchors.fill: parent
        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.strokeStyle = Qt.rgba(0.10, 0.22, 0.32, 0.35)
            ctx.lineWidth = 1
            var step = 40
            for (var x = 0; x < width; x += step) {
                ctx.beginPath()
                ctx.moveTo(x + 0.5, 0)
                ctx.lineTo(x + 0.5, height)
                ctx.stroke()
            }
            for (var y = 0; y < height; y += step) {
                ctx.beginPath()
                ctx.moveTo(0, y + 0.5)
                ctx.lineTo(width, y + 0.5)
                ctx.stroke()
            }
        }
    }

    // Header
    RowLayout {
        x: 32
        y: 24
        width: root.width - 64
        spacing: 16

        RowLayout {
            spacing: 12
            Rectangle {
                Layout.preferredWidth: 44
                Layout.preferredHeight: 44
                radius: 10
                color: Qt.rgba(0.18, 0.29, 0.40, 0.8)
                border.width: 1
                border.color: root.borderColor
                Text {
                    anchors.centerIn: parent
                    text: "HY"
                    color: root.highlightColor
                    font.pixelSize: 18
                    font.bold: true
                    font.family: root.headingFontFamily
                }
            }
            ColumnLayout {
                spacing: 2
                Text {
                    text: "HUAYAN TECHNOLOGY"
                    color: root.highlightColor
                    font.pixelSize: 16
                    font.bold: true
                    font.family: root.headingFontFamily
                }
                Text {
                    text: "模型驱动工业应用平台 / Designer Preview"
                    color: root.mutedInkColor
                    font.pixelSize: 12
                    font.family: root.bodyFontFamily
                }
            }
        }

        Item { Layout.fillWidth: true }

        Text {
            text: "煤矿皮带运输系统总览"
            color: root.inkColor
            font.pixelSize: 32
            font.bold: true
            font.family: root.headingFontFamily
        }

        Item { Layout.fillWidth: true }

        ColumnLayout {
            spacing: 2
            Text {
                text: "2025/05/20 10:24:36"
                color: root.inkColor
                font.pixelSize: 16
                font.family: root.monoFontFamily
                Layout.alignment: Qt.AlignRight
            }
            RowLayout {
                spacing: 6
                Layout.alignment: Qt.AlignRight
                Text {
                    text: "当前用户：engineer"
                    color: root.mutedInkColor
                    font.pixelSize: 13
                    font.family: root.bodyFontFamily
                }
                Rectangle {
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    radius: 11
                    color: root.accentColor
                    Text {
                        anchors.centerIn: parent
                        text: "E"
                        color: tokens.pageSurfaceDeep
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
            }
        }
    }

    // Left status panels
    HyOverviewStatusPanel {
        x: 36
        y: 110
        width: 300
        height: 178
        title: "系统状态"
        rows: [
            { label: "系统运行", value: "正常", dotColor: tokens.pageSuccess },
            { label: "总启/总停", value: "已启用", dotColor: tokens.pageSuccess, isBadge: true },
            { label: "故障", value: "2", dotColor: tokens.colorDanger, isBadge: true },
            { label: "报警", value: "5", dotColor: tokens.pageWarning, isBadge: true }
        ]
    }

    HyOverviewProductionPanel {
        x: 36
        y: 306
        width: 300
        height: 190
        metrics: [
            { label: "瞬时流量", value: "1250.6 t/h" },
            { label: "累计产量", value: "12580.3 t" },
            { label: "运行时间", value: "236.5 h" },
            { label: "平均带速", value: "2.35 m/s" }
        ]
    }

    // Flow lines between equipment (drawn behind equipment)
    Canvas {
        id: flowCanvas
        x: 360
        y: 140
        width: 880
        height: 660
        z: 0
        property real dashOffset: 0

        function drawArrowHead(ctx, x, y, angle) {
            var headLen = 10
            ctx.save()
            ctx.translate(x, y)
            ctx.rotate(angle)
            ctx.beginPath()
            ctx.moveTo(0, 0)
            ctx.lineTo(-headLen, -headLen / 2)
            ctx.lineTo(-headLen, headLen / 2)
            ctx.closePath()
            ctx.fillStyle = tokens.pageAccentPrimary
            ctx.fill()
            ctx.restore()
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)

            // Dim base route line
            ctx.strokeStyle = Qt.rgba(0.31, 0.45, 0.55, 0.45)
            ctx.lineWidth = 3
            ctx.lineCap = "round"
            ctx.lineJoin = "round"

            ctx.beginPath()
            ctx.moveTo(180, 60)
            ctx.lineTo(500, 60)
            ctx.lineTo(620, 240)
            ctx.lineTo(760, 240)
            ctx.lineTo(860, 430)
            ctx.lineTo(480, 430)
            ctx.lineTo(380, 540)
            ctx.lineTo(700, 540)
            ctx.stroke()

            // Bright animated material flow line
            ctx.strokeStyle = Qt.rgba(0.31, 0.70, 1.0, 0.85)
            ctx.lineWidth = 4
            ctx.setLineDash([14, 10])
            ctx.lineDashOffset = -dashOffset
            ctx.beginPath()
            ctx.moveTo(180, 60)
            ctx.lineTo(500, 60)
            ctx.lineTo(620, 240)
            ctx.lineTo(760, 240)
            ctx.lineTo(860, 430)
            ctx.lineTo(480, 430)
            ctx.lineTo(380, 540)
            ctx.lineTo(700, 540)
            ctx.stroke()
            ctx.setLineDash([])

            // Arrow heads at key flow direction changes
            drawArrowHead(ctx, 500, 60, 0.785)          // 1# -> transfer down
            drawArrowHead(ctx, 760, 240, 0.785)         // 2# -> transfer down
            drawArrowHead(ctx, 480, 430, 2.356)         // transfer -> 3# left
            drawArrowHead(ctx, 700, 540, 0)             // 3# -> silo right
        }

        // 显式动画（非值源）：`property real dashOffset: 0` 已是对本属性的**绑定**，而 QML 规定
        // **值源与绑定不可并存**（qmllint `duplicate-property-binding`）⇒ 原 `NumberAnimation
        // on dashOffset` 会静默禁用其中之一。改显式动画后初值绑定与动画同时成立（D121-b=A）。
        NumberAnimation {
            target: flowCanvas; property: "dashOffset"
            from: 0
            to: 48
            duration: 1500
            loops: Animation.Infinite
            running: true
        }
    }

    // Conveyors
    HyOverviewConveyorBlock {
        x: 420
        y: 150
        width: 620
        height: 92
        title: "1#皮带机"
        statusText: "运行"
        statusColor: tokens.pageSuccess
        speed: "2.35 m/s"
        current: "56.3 A"
        selected: true
    }

    HyOverviewConveyorBlock {
        x: 500
        y: 370
        width: 640
        height: 92
        title: "2#皮带机"
        statusText: "运行"
        statusColor: tokens.pageSuccess
        speed: "2.30 m/s"
        current: "54.1 A"
        rotation: 8
    }

    HyOverviewConveyorBlock {
        x: 400
        y: 600
        width: 650
        height: 92
        title: "3#皮带机"
        statusText: "停止"
        statusColor: tokens.colorDanger
        speed: "0.00 m/s"
        current: "0.0 A"
    }

    // Transfer nodes
    HyOverviewTransferNode {
        x: 1060
        y: 130
        title: "转载点1"
        statusText: "运行"
        statusColor: tokens.pageSuccess
    }

    HyOverviewTransferNode {
        x: 1200
        y: 340
        title: "转载点2"
        statusText: "故障"
        statusColor: tokens.pageWarning
    }

    HyOverviewTransferNode {
        x: 1080
        y: 580
        title: "转载点3"
        statusText: "运行"
        statusColor: tokens.pageSuccess
    }

    // Pump room
    HyOverviewPumpRoom {
        x: 130
        y: 760
        width: 520
        height: 190
    }

    // Coal silo
    HyOverviewSiloPanel {
        x: 1340
        y: 540
        width: 300
        height: 280
    }

    // Cameras
    HyOverviewCameraTag { x: 980; y: 105; text: "摄像头1" }
    HyOverviewCameraTag { x: 1240; y: 315; text: "摄像头2" }
    HyOverviewCameraTag { x: 980; y: 555; text: "摄像头3" }

    // Global controls
    HyOverviewGlobalControls {
        x: 720
        y: 860
        width: 540
        height: 90
    }
}
