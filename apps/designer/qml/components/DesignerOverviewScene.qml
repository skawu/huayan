import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Qt5Compat.GraphicalEffects

Item {
    id: root

    implicitWidth: 1920
    implicitHeight: 1080

    property color inkColor: "#e6f0fb"
    property color mutedInkColor: "#8da5bf"
    property color panelColor: "#101a26"
    property color panelAltColor: "#162332"
    property color panelSoftColor: "#1b2c3d"
    property color borderColor: "#23425f"
    property color accentColor: "#2563eb"
    property color highlightColor: "#4eb2ff"
    property string headingFontFamily: "Segoe UI"
    property string bodyFontFamily: "Segoe UI"
    property string monoFontFamily: "Cascadia Mono"

    // 深色渐变背景
    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#0c1824" }
            GradientStop { position: 0.5; color: "#0a1520" }
            GradientStop { position: 1.0; color: "#07101a" }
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
                width: 44
                height: 44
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
                    width: 22
                    height: 22
                    radius: 11
                    color: root.accentColor
                    Text {
                        anchors.centerIn: parent
                        text: "E"
                        color: "#061018"
                        font.pixelSize: 11
                        font.bold: true
                    }
                }
            }
        }
    }

    // Left status panels
    StatusPanel {
        x: 36
        y: 110
        width: 300
        height: 178
        title: "系统状态"
        rows: [
            { label: "系统运行", value: "正常", dotColor: "#24d18b" },
            { label: "总启/总停", value: "已启用", dotColor: "#24d18b", isBadge: true },
            { label: "故障", value: "2", dotColor: "#ef5350", isBadge: true },
            { label: "报警", value: "5", dotColor: "#ff9f43", isBadge: true }
        ]
    }

    ProductionPanel {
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
            ctx.fillStyle = "#4eb2ff"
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

        NumberAnimation on dashOffset {
            from: 0
            to: 48
            duration: 1500
            loops: Animation.Infinite
            running: true
        }
    }

    // Conveyors
    ConveyorBlock {
        x: 420
        y: 150
        width: 620
        height: 92
        title: "1#皮带机"
        statusText: "运行"
        statusColor: "#24d18b"
        speed: "2.35 m/s"
        current: "56.3 A"
        selected: true
    }

    ConveyorBlock {
        x: 500
        y: 370
        width: 640
        height: 92
        title: "2#皮带机"
        statusText: "运行"
        statusColor: "#24d18b"
        speed: "2.30 m/s"
        current: "54.1 A"
        rotation: 8
    }

    ConveyorBlock {
        x: 400
        y: 600
        width: 650
        height: 92
        title: "3#皮带机"
        statusText: "停止"
        statusColor: "#ef5350"
        speed: "0.00 m/s"
        current: "0.0 A"
    }

    // Transfer nodes
    TransferNode {
        x: 1060
        y: 130
        title: "转载点1"
        statusText: "运行"
        statusColor: "#24d18b"
    }

    TransferNode {
        x: 1200
        y: 340
        title: "转载点2"
        statusText: "故障"
        statusColor: "#ff9f43"
    }

    TransferNode {
        x: 1080
        y: 580
        title: "转载点3"
        statusText: "运行"
        statusColor: "#24d18b"
    }

    // Pump room
    PumpRoom {
        x: 130
        y: 760
        width: 520
        height: 190
    }

    // Coal silo
    SiloPanel {
        x: 1340
        y: 540
        width: 300
        height: 280
    }

    // Cameras
    CameraTag { x: 980; y: 105; text: "摄像头1" }
    CameraTag { x: 1240; y: 315; text: "摄像头2" }
    CameraTag { x: 980; y: 555; text: "摄像头3" }

    // Global controls
    GlobalControls {
        x: 720
        y: 860
        width: 540
        height: 90
    }

    // Inline components
    component StatusPanel: Rectangle {
        id: panelRoot
        property string title: "系统状态"
        property var rows: []
        radius: 12
        color: "#132332"
        border.width: 1
        border.color: "#2b5676"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
            color: "#000000"; opacity: 0.45
        }
        layer.samples: 2
        // 顶部渐变高光线
        Rectangle {
            anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
            height: 1; radius: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "#00ffffff" }
                GradientStop { position: 0.3; color: "#40a0c080" }
                GradientStop { position: 0.7; color: "#40a0c080" }
                GradientStop { position: 1.0; color: "#00ffffff" }
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 12

            Text {
                text: panelRoot.title
                color: "#e6f0fb"
                font.pixelSize: 17
                font.bold: true
                font.family: root.headingFontFamily
            }

            ColumnLayout {
                spacing: 12
                Repeater {
                    model: panelRoot.rows
                    delegate: RowLayout {
                        spacing: 10
                        property bool isBadge: !!modelData.isBadge
                        Rectangle {
                            width: isBadge ? Math.max(48, badgeText.implicitWidth + 16) : 10
                            height: isBadge ? 20 : 10
                            radius: isBadge ? 4 : 5
                            color: modelData.dotColor
                            visible: !modelData.hideDot
                            Text {
                                id: badgeText
                                anchors.centerIn: parent
                                visible: isBadge
                                text: modelData.value
                                color: "#061018"
                                font.pixelSize: 11
                                font.bold: true
                                font.family: root.bodyFontFamily
                            }
                        }
                        Text {
                            text: modelData.label
                            color: "#9fb3c8"
                            font.pixelSize: 13
                            font.family: root.bodyFontFamily
                            Layout.preferredWidth: 90
                        }
                        Text {
                            text: isBadge ? "" : modelData.value
                            color: "#e6f0fb"
                            font.pixelSize: 13
                            font.bold: true
                            font.family: root.bodyFontFamily
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }
    }

    component ProductionPanel: Rectangle {
        id: prodPanel
        property var metrics: []
        radius: 12
        color: "#132332"
        border.width: 1
        border.color: "#2b5676"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
            color: "#000000"; opacity: 0.45
        }
        layer.samples: 2

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 10

            Text {
                text: "生产统计"
                color: "#e6f0fb"
                font.pixelSize: 17
                font.bold: true
                font.family: root.headingFontFamily
            }

            ColumnLayout {
                spacing: 10
                Repeater {
                    model: prodPanel.metrics
                    delegate: RowLayout {
                        spacing: 10
                        Text {
                            text: modelData.label
                            color: "#9fb3c8"
                            font.pixelSize: 13
                            font.family: root.bodyFontFamily
                            Layout.preferredWidth: 90
                        }
                        Text {
                            text: modelData.value
                            color: "#9fd3ff"
                            font.pixelSize: 13
                            font.bold: true
                            font.family: root.monoFontFamily
                        }
                    }
                }
            }
        }
    }

    component ConveyorBlock: Item {
        id: conv
        property string title: "皮带机"
        property string statusText: "运行"
        property color statusColor: "#24d18b"
        property string speed: "0.00 m/s"
        property string current: "0.0 A"
        property bool selected: false
        property real rotation: 0
        property bool running: statusText === "运行"

        width: 620
        height: 92

        transform: Rotation {
            origin.x: conv.width / 2
            origin.y: conv.height / 2
            angle: conv.rotation
        }

        Rectangle {
            anchors.fill: parent
            radius: 10
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#182a3a" }
                GradientStop { position: 1.0; color: "#0f1e2c" }
            }
            border.width: 1
            border.color: conv.selected ? "#4eb2ff" : "#2b5676"
            layer.enabled: true
            layer.effect: DropShadow {
                horizontalOffset: 0; verticalOffset: 3; radius: 10; samples: 13
                color: "#000000"; opacity: conv.selected ? 0.6 : 0.35
            }
            layer.samples: 2
        }

        // Belt frame drawn with crisp SVG for realistic look
        Image {
            x: 86
            y: 28
            width: parent.width - 180
            height: (sourceSize.height / sourceSize.width) * width
            source: "qrc:/assets/primitives/devices/material/device-belt-conveyor.svg"
            fillMode: Image.PreserveAspectFit
            smooth: true
            opacity: conv.running ? 1.0 : 0.75
        }

        // Animated coal particles and flow arrows on belt
        Row {
            x: 120
            y: 48
            width: conv.width - 260
            height: 20
            spacing: 36
            visible: conv.running
            Repeater {
                model: 10
                delegate: Text {
                    text: index % 3 === 0 ? "●" : "▶"
                    color: index % 3 === 0 ? "#3a2f22" : "#4eb2ff"
                    font.pixelSize: index % 3 === 0 ? 7 : 10
                    opacity: 0.5 + 0.5 * Math.abs(Math.sin((index / 10) * Math.PI * 2 + flowPhase.phase))
                }
            }
        }

        // Motor box
        Rectangle {
            x: 10
            y: 24
            width: 70
            height: 44
            radius: 6
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#152536" }
                GradientStop { position: 1.0; color: "#0a151e" }
            }
            border.width: 1
            border.color: conv.running ? "#24d18b" : "#4eb2ff"
            // 运行中发光
            Rectangle {
                anchors.fill: parent
                anchors.margins: -3
                radius: parent.radius + 3
                color: "transparent"
                border.width: 1
                border.color: "#24d18b"
                opacity: conv.running ? 0.4 : 0.15
                visible: true
            }
            Text {
                anchors.centerIn: parent
                text: "M"
                color: "#ffc857"
                font.pixelSize: 20
                font.bold: true
            }
        }

        Text {
            x: 14
            y: 6
            text: conv.title
            color: "#e6f0fb"
            font.pixelSize: 13
            font.bold: true
            font.family: root.bodyFontFamily
        }

        Rectangle {
            x: 90
            y: 6
            width: 70
            height: 24
            radius: 12
            color: conv.statusColor
            opacity: 0.9
            Text {
                anchors.centerIn: parent
                text: conv.statusText
                color: "#061018"
                font.pixelSize: 11
                font.bold: true
            }
        }

        Text {
            x: parent.width - 170
            y: 6
            text: "带速 " + conv.speed
            color: "#9fd3ff"
            font.pixelSize: 12
            font.family: root.monoFontFamily
        }

        Text {
            x: parent.width - 80
            y: 6
            text: "电流 " + conv.current
            color: "#9fd3ff"
            font.pixelSize: 12
            font.family: root.monoFontFamily
        }

        Rectangle {
            visible: conv.selected
            anchors.fill: parent
            anchors.margins: -6
            color: "transparent"
            border.width: 2
            border.color: "#4eb2ff"
            radius: 14
        }
    }

    // Shared phase animation for flow arrows
    QtObject {
        id: flowPhase
        property real phase: 0
        NumberAnimation on phase {
            from: 0
            to: Math.PI * 2
            duration: 2000
            loops: Animation.Infinite
            running: true
        }
    }

    component TransferNode: Rectangle {
        id: tn
        property string title: "转载点"
        property string statusText: "运行"
        property color statusColor: "#24d18b"
        property bool running: statusText === "运行"
        width: 150
        height: 120
        radius: 12
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#1a2d42" }
            GradientStop { position: 1.0; color: "#13202e" }
        }
        border.width: 1
        border.color: "#345f80"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 3; radius: 10; samples: 13
            color: "#000000"; opacity: 0.4
        }
        layer.samples: 2

        // Hopper tower and coal pile drawn with canvas
        Canvas {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 24
            width: 110
            height: 88
            onPaint: {
                var ctx = getContext("2d")
                ctx.clearRect(0, 0, width, height)

                // Support legs
                ctx.strokeStyle = "#4a6a84"
                ctx.lineWidth = 2
                ctx.beginPath()
                ctx.moveTo(30, 40)
                ctx.lineTo(25, height)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(width - 30, 40)
                ctx.lineTo(width - 25, height)
                ctx.stroke()

                // Hopper funnel
                ctx.fillStyle = "#1e3a52"
                ctx.strokeStyle = "#4eb2ff"
                ctx.lineWidth = 1.5
                ctx.beginPath()
                ctx.moveTo(20, 0)
                ctx.lineTo(width - 20, 0)
                ctx.lineTo(width - 35, 40)
                ctx.lineTo(35, 40)
                ctx.closePath()
                ctx.fill()
                ctx.stroke()

                // Coal pile at the base
                ctx.fillStyle = "#2a2118"
                ctx.beginPath()
                ctx.moveTo(10, height)
                ctx.quadraticCurveTo(width / 2, height - 32, width - 10, height)
                ctx.closePath()
                ctx.fill()

                // Coal highlight
                ctx.fillStyle = "#3a2f22"
                ctx.beginPath()
                ctx.moveTo(18, height)
                ctx.quadraticCurveTo(width / 2 + 5, height - 22, width - 18, height)
                ctx.closePath()
                ctx.fill()

                // Top rim of hopper
                ctx.fillStyle = "#2a4a64"
                ctx.beginPath()
                ctx.ellipse(width / 2, 0, width / 2 - 18, 6)
                ctx.fill()
            }
        }

        // Animated falling coal particles
        Column {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 28
            width: 20
            height: 40
            spacing: 12
            visible: tn.running
            Repeater {
                model: 3
                delegate: Rectangle {
                    width: 4; height: 4; radius: 2
                    color: "#5a4a3a"
                    opacity: 0.5 + 0.5 * Math.abs(Math.sin(flowPhase.phase + index * 2.1))
                }
            }
        }

        Text {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            text: tn.title
            color: "#e6f0fb"
            font.pixelSize: 13
            font.bold: true
            font.family: root.bodyFontFamily
        }

        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            y: 90
            width: 72
            height: 22
            radius: 11
            color: tn.statusColor
            Text {
                anchors.centerIn: parent
                text: tn.statusText
                color: "#061018"
                font.pixelSize: 11
                font.bold: true
            }
        }
    }

    component PumpRoom: Rectangle {
        radius: 12
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#182a3a" }
            GradientStop { position: 1.0; color: "#0f1e2c" }
        }
        border.width: 1
        border.color: "#2b5676"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
            color: "#000000"; opacity: 0.45
        }
        layer.samples: 2

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 8

            Text {
                text: "水泵房"
                color: "#e6f0fb"
                font.pixelSize: 17
                font.bold: true
                font.family: root.headingFontFamily
            }

            RowLayout {
                spacing: 12
                PumpUnit { title: "水泵1"; status: "运行"; pressure: "0.42 MPa"; current: "12.4 A"; statusColor: "#24d18b" }
                PumpUnit { title: "水泵2"; status: "停止"; pressure: "0.00 MPa"; current: "0.0 A"; statusColor: "#ef5350" }
            }
        }
    }

    component PumpUnit: Rectangle {
        id: pump
        property string title: "水泵"
        property string status: "运行"
        property string pressure: "0.00 MPa"
        property string current: "0.0 A"
        property color statusColor: "#24d18b"
        width: 220
        height: 98
        radius: 10
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#152536" }
            GradientStop { position: 1.0; color: "#0a151e" }
        }
        border.width: 1
        border.color: "#345f80"

        RowLayout {
            anchors.fill: parent
            anchors.margins: 10
            spacing: 10

            Image {
                width: 64
                height: 64
                source: "qrc:/assets/primitives/devices/fluid/device-pump-generic.svg"
                fillMode: Image.PreserveAspectFit
                smooth: true
            }

            ColumnLayout {
                spacing: 4
                Text {
                    text: pump.title
                    color: "#e6f0fb"
                    font.pixelSize: 13
                    font.bold: true
                }
                Text {
                    text: pump.pressure
                    color: "#9fd3ff"
                    font.pixelSize: 12
                    font.family: root.monoFontFamily
                }
                Text {
                    text: pump.current
                    color: "#9fd3ff"
                    font.pixelSize: 12
                    font.family: root.monoFontFamily
                }
            }

            Item { Layout.fillWidth: true }

            Rectangle {
                width: 48
                height: 22
                radius: 11
                color: pump.statusColor
                Text {
                    anchors.centerIn: parent
                    text: pump.status
                    color: "#061018"
                    font.pixelSize: 10
                    font.bold: true
                }
            }
        }
    }

    component SiloPanel: Rectangle {
        id: silo
        property real fillLevel: 0.72
        radius: 12
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#182a3a" }
            GradientStop { position: 1.0; color: "#0f1e2c" }
        }
        border.width: 1
        border.color: "#2b5676"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 4; radius: 16; samples: 17
            color: "#000000"; opacity: 0.45
        }
        layer.samples: 2

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 10

            Text {
                text: "煤仓料位"
                color: "#e6f0fb"
                font.pixelSize: 17
                font.bold: true
                font.family: root.headingFontFamily
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                Image {
                    anchors.centerIn: parent
                    width: 160
                    height: 160
                    source: "qrc:/assets/primitives/devices/material/device-coal-bunker.svg"
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                }

                // Fill level bar on the right side of silo
                Rectangle {
                    x: parent.width / 2 + 72
                    y: 20
                    width: 8
                    height: 120
                    radius: 4
                    color: "#1a2b3a"
                    border.width: 1
                    border.color: "#3d617a"

                    Rectangle {
                        anchors.bottom: parent.bottom
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.margins: 2
                        height: (parent.height - 4) * silo.fillLevel
                        radius: 3
                        color: silo.fillLevel > 0.8 ? "#ef5350" : (silo.fillLevel > 0.5 ? "#ff9f43" : "#24d18b")
                    }
                }

                // Level value badge
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: 86
                    width: 96
                    height: 30
                    radius: 6
                    color: "#0f1e2c"
                    border.width: 1
                    border.color: "#3d617a"
                    Text {
                        anchors.centerIn: parent
                        text: "3.25 m"
                        color: "#9fd3ff"
                        font.pixelSize: 14
                        font.bold: true
                        font.family: root.monoFontFamily
                    }
                }
            }

            Text {
                text: "料位 " + (silo.fillLevel * 100).toFixed(0) + "%"
                color: "#9fd3ff"
                font.pixelSize: 16
                font.bold: true
                font.family: root.monoFontFamily
                Layout.alignment: Qt.AlignHCenter
            }
        }
    }

    component CameraTag: Rectangle {
        id: cam
        property string text: "摄像头"
        width: 110
        height: 34
        radius: 17
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#153048" }
            GradientStop { position: 1.0; color: "#0a1a28" }
        }
        border.width: 1
        border.color: "#4eb2ff"

        Image {
            x: 8
            anchors.verticalCenter: parent.verticalCenter
            width: 18
            height: 18
            source: "qrc:/assets/primitives/devices/material/device-camera-node.svg"
            fillMode: Image.PreserveAspectFit
            smooth: true
        }

        Text {
            x: 32
            anchors.verticalCenter: parent.verticalCenter
            text: cam.text
            color: "#dbe8f2"
            font.pixelSize: 12
            font.family: root.bodyFontFamily
        }
    }

    component GlobalControls: Rectangle {
        radius: 14
        gradient: Gradient {
            GradientStop { position: 0.0; color: "#182a3a" }
            GradientStop { position: 1.0; color: "#0f1e2c" }
        }
        border.width: 1
        border.color: "#2b5676"
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 3; radius: 12; samples: 13
            color: "#000000"; opacity: 0.4
        }
        layer.samples: 2

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 8

            Text {
                text: "系统控制"
                color: "#e6f0fb"
                font.pixelSize: 15
                font.bold: true
            }

            RowLayout {
                spacing: 10
                ControlButton { label: "启动系统"; fillColor: "#24d18b" }
                ControlButton { label: "停止系统"; fillColor: "#ef5350" }
                ControlButton { label: "故障复位"; fillColor: "#4eb2ff" }
                ControlButton { label: "消音"; fillColor: "#6b7886" }
            }
        }
    }

    component ControlButton: Rectangle {
        id: cb
        property string label: "按钮"
        property color fillColor: "#4eb2ff"
        property bool pressed: false
        width: 104
        height: 34
        radius: 6
        gradient: Gradient {
            GradientStop { position: 0.0; color: Qt.lighter(cb.fillColor, 1.15) }
            GradientStop { position: 1.0; color: cb.fillColor }
        }
        border.width: 1
        border.color: Qt.lighter(cb.fillColor, 1.3)
        // 微弱阴影
        layer.enabled: true
        layer.effect: DropShadow {
            horizontalOffset: 0; verticalOffset: 2; radius: 4; samples: 9
            color: "#000000"; opacity: 0.3
        }
        layer.samples: 2
        Text {
            anchors.centerIn: parent
            text: cb.label
            color: "#061018"
            font.pixelSize: 12
            font.bold: true
            font.family: root.bodyFontFamily
        }
    }
}
