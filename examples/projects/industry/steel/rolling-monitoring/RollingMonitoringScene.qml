pragma ComponentBehavior: Bound

/*!
    \qmltype RollingMonitoringScene
    \brief Hot rolling mill monitoring overview scene (force, temperature, thickness).

    Multi-page prototype scene for steel hot rolling production monitoring
    per GB/T 11263-2017 standards. Displays real-time rolling parameters
    including rolling force, temperature, thickness, speed, and AGC compensation
    across overview, AGC monitoring, and quality detail pages.

    Pages: Overview (P0) → AGC Monitoring (P1) → Quality Detail (P2)
    Data source: mock/data.json
*/

import QtQuick
import "../../../../../shared/qml/components/base"
import "../../../../../shared/qml/components/display"
import "../../../../../shared/qml/components/alarm"
import "../../../../../shared/qml/components/equipment"
import "../../../../../shared/qml/components/process"
import "../../../../../shared/qml/components/video"
import "../../../../../shared/qml/components/state"
import "../../../../../apps/common/qml/scenegraph"

Item {
    id: root
    width: 640
    height: 600

    readonly property string sceneJsonPath: Qt.resolvedUrl("rolling-monitoring-scene.json")
    property int currentPage: 0

    /* ----- Data model ----- */

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#1a1a2e"
    }

    /* ----- Appearance ----- */

    // SceneGraph components
    HySceneTemplate {
        id: sceneLoader
        onSceneLoaded: function(sceneId) {
            console.log("Scene loaded:", sceneId)
            statusText.text = "轧线场景已加载: " + sceneId
        }
        onSceneError: function(msg) {
            console.error("Scene error:", msg)
            statusText.text = "场景错误: " + msg
        }
    }

    HySceneInstance {
        id: sceneInstance
        onInstanceReady: { console.log("Instance ready") }
    }

    HySceneDataBinder {
        id: dataBinder
    }

    HySceneRenderer {
        id: sceneRenderer
        onRenderComplete: {
            console.log("Render complete")
            statusText.text = "轧线场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */

    // ── Navigation bar ──
    Rectangle {
        id: navBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 32
        color: "#0f1628"
        z: 10

        Row {
            anchors.centerIn: parent
            spacing: 4

            Repeater {
                model: ["总览", "AGC监控", "质量详情"]
                Rectangle {
                    width: 120; height: 24
                    radius: 4
                    color: index === currentPage ? "#1a5a8a" : "#1a2a3a"
                    border.width: 1
                    border.color: index === currentPage ? "#4a9aff" : "#2a3a5a"
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        font.pixelSize: 11
                        color: index === currentPage ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            currentPage = index
                            statusText.text = "轧线监控 - " + modelData
                        }
                    }
                }
            }
        }
    }

    // ── Page area (below nav bar) ──
    Item {
        id: pageArea
        anchors.top: navBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28

        Loader {
            id: pageLoader
            anchors.fill: parent
            anchors.margins: 8
            sourceComponent: currentPage === 0 ? pageOverview
                          : currentPage === 1 ? pageAGC
                          : pageQuality
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 1: Overview — Rolling mill longitudinal layout
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageOverview

        Item {
            id: overviewPage

            // Summary strip
            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "轧制速度", value: "12.5", unit: "m/s", state: 0},
                    {label: "终轧温度", value: "880", unit: "℃", state: 0},
                    {label: "成品厚度", value: "3.2", unit: "mm", state: 0},
                    {label: "轧制力 F7", value: "39.8", unit: "MN", state: 0},
                    {label: "成材率", value: "98.2", unit: "%", state: 0}
                ]
            }

            // ── Rolling mill longitudinal layout ──
            Rectangle {
                x: 0; y: 42
                width: parent.width; height: 200
                radius: 8
                color: "#0f1628"
                border.width: 1
                border.color: "#1a2a4a"

                // Flow arrows between stations
                Canvas {
                    anchors.fill: parent
                    anchors.margins: 8
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.strokeStyle = "#2a5a8a"
                        ctx.lineWidth = 2
                        var stations = [90, 190, 290, 390, 490]
                        for (var i = 0; i < stations.length - 1; i++) {
                            var sx = stations[i] + 30
                            var sy = 80
                            var ex = stations[i + 1] - 30
                            ctx.beginPath()
                            ctx.moveTo(sx, sy)
                            ctx.lineTo(ex, sy)
                            // Arrowhead
                            ctx.moveTo(ex - 6, sy - 4)
                            ctx.lineTo(ex, sy)
                            ctx.lineTo(ex - 6, sy + 4)
                            ctx.stroke()
                        }
                    }
                }

                // Reheat Furnace
                Rectangle {
                    x: 15; y: 30; width: 60; height: 100
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "加热炉"; font.pixelSize: 10; color: "#FFD43B"; font.bold: true }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 60; text: "1180℃"; font.pixelSize: 9; color: "#FF9800" }
                }
                // R1/R2
                Rectangle {
                    x: 90; y: 30; width: 60; height: 100
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "粗轧\nR1/R2"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 60; text: "36.8MN"; font.pixelSize: 9; color: "#81C784" }
                }
                // Flying Shear
                Rectangle {
                    x: 180; y: 30; width: 40; height: 100
                    radius: 4; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "飞剪"; font.pixelSize: 9; color: "#CE93D8"; font.bold: true }
                }
                // F1-F7
                Rectangle {
                    x: 240; y: 20; width: 110; height: 120
                    radius: 6; color: "#0a1a2a"; border.width: 1; border.color: "#3a7a5a"
                    Text { x: 5; y: 5; text: "精轧 F1-F7"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                    Column {
                        x: 5; y: 22; spacing: 3
                        Text { text: "F3 轧制力 44.5MN"; font.pixelSize: 8; color: "#E0E0E0" }
                        Text { text: "F7 轧制力 39.8MN"; font.pixelSize: 8; color: "#E0E0E0" }
                        Text { text: "出口 880℃"; font.pixelSize: 8; color: "#FFA726" }
                        Text { text: "厚度 3.2mm"; font.pixelSize: 8; color: "#81C784" }
                    }
                }
                // Laminar Cooling
                Rectangle {
                    x: 365; y: 30; width: 60; height: 100
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "层冷"; font.pixelSize: 10; color: "#29B6F6"; font.bold: true }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 60; text: "3800m³/h"; font.pixelSize: 9; color: "#81C784" }
                }
                // Coiler
                Rectangle {
                    x: 440; y: 30; width: 60; height: 100
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "卷曲机"; font.pixelSize: 10; color: "#CE93D8"; font.bold: true }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 60; text: "520m"; font.pixelSize: 9; color: "#81C784" }
                }

                // Process flow label
                Text {
                    x: 15; y: 140
                    text: "加热炉 → 粗轧 → 飞剪 → 精轧机列 (F1-F7) → 层流冷却 → 卷取"
                    font.pixelSize: 8; color: "#616161"
                }
            }

            // ── Motor current panel ──
            HyPanel {
                x: 0; y: 250
                width: parent.width * 0.48; height: 170
                title: "主电机电流 (A)"
                statusState: 0

                Grid {
                    x: 10; y: 35
                    columns: 2; spacing: 8

                    Repeater {
                        model: [
                            {stand: "F1", val: "1850", st: 0},
                            {stand: "F3", val: "2010", st: 0},
                            {stand: "F5", val: "2150", st: 0},
                            {stand: "F7", val: "2200", st: 0}
                        ]
                        Rectangle {
                            width: 130; height: 50; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Column {
                                anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.stand; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.val + " A"; font.pixelSize: 14; color: modelData.st === 2 ? "#F44336" : "#81C784"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Rolling force panel ──
            HyPanel {
                x: parent.width * 0.5; y: 250
                width: parent.width * 0.48; height: 170
                title: "轧制力 (MN)"
                statusState: 0

                Grid {
                    x: 10; y: 35
                    columns: 2; spacing: 8

                    Repeater {
                        model: [
                            {stand: "F1", val: "28.5", st: 0},
                            {stand: "F3", val: "36.8", st: 0},
                            {stand: "F5", val: "44.5", st: 0},
                            {stand: "F7", val: "39.8", st: 0}
                        ]
                        Rectangle {
                            width: 130; height: 50; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Column {
                                anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.stand; font.pixelSize: 10; color: "#CE93D8"; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.val + " MN"; font.pixelSize: 14; color: modelData.st === 2 ? "#F44336" : "#FFD43B"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Production statistics ──
            HyPanel {
                x: 0; y: 428
                width: parent.width; height: 95
                title: "生产统计"
                statusState: 0

                Row {
                    x: 10; y: 35; spacing: 12
                    Repeater {
                        model: [
                            {label: "卷长", value: "520", unit: "m"},
                            {label: "卷重", value: "12.8", unit: "t"},
                            {label: "成材率", value: "98.2", unit: "%"},
                            {label: "速度", value: "12.5", unit: "m/s"},
                            {label: "振动", value: "4.2", unit: "mm/s"}
                        ]
                        Rectangle {
                            width: 100; height: 48; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Column {
                                anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.value + " " + modelData.unit; font.pixelSize: 12; color: "#81C784"; font.bold: true }
                            }
                        }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 2: AGC Display — Roll gap, force compensation, deviation
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageAGC

        Item {
            id: agcPage

            // Summary
            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "AGC状态", value: "正常", unit: "", state: 0},
                    {label: "辊缝位置", value: "3.15", unit: "mm", state: 0},
                    {label: "厚度偏差", value: "0.03", unit: "mm", state: 0},
                    {label: "目标厚度", value: "3.20", unit: "mm", state: 0},
                    {label: "压下率", value: "42.5", unit: "%", state: 0}
                ]
            }

            // ── AGC Parameters ──
            HyPanel {
                x: 0; y: 42
                width: parent.width * 0.48; height: 180
                title: "AGC 参数"
                statusState: 0

                Column {
                    x: 12; y: 35; spacing: 8
                    Repeater {
                        model: [
                            {label: "AGC 模式", value: "GM-AGC (反馈+前馈)"},
                            {label: "辊缝设定", value: "3.15 mm"},
                            {label: "辊缝反馈", value: "3.14 mm"},
                            {label: "轧制力补偿", value: "+2.8 MN"},
                            {label: "前馈补偿", value: "+0.02 mm"},
                            {label: "油膜补偿", value: "0.01 mm"}
                        ]
                        Rectangle {
                            width: 280; height: 20; radius: 3
                            color: "#0f1628"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 120; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                            }
                        }
                    }
                }
            }

            HyPanel {
                x: parent.width * 0.5; y: 42; width: parent.width * 0.48; height: 180
                title: "机架轧制力 (MN)"; statusState: 0
                Item {
                    x: 10; y: 35; width: parent.width - 20; height: 130
                    Row {
                        spacing: 6
                        Repeater {
                            model: [
                                {label: "F1", val: 28.5, max: 70}, {label: "F2", val: 32.1, max: 70},
                                {label: "F3", val: 36.8, max: 70}, {label: "F4", val: 40.2, max: 70},
                                {label: "F5", val: 44.5, max: 70}, {label: "F6", val: 42.3, max: 70},
                                {label: "F7", val: 39.8, max: 70}
                            ]
                            Item {
                                width: 30; height: 130
                                Column {
                                    anchors.bottom: parent.bottom; spacing: 4
                                    Rectangle {
                                        width: 28; height: (modelData.val / modelData.max) * 100; radius: 3
                                        color: modelData.val > 50 ? "#F44336" : modelData.val > 40 ? "#FFA726" : "#4CAF50"
                                    }
                                    Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                                }
                            }
                        }
                    }
                }
            }

            HyPanel {
                x: 0; y: 230; width: parent.width * 0.48; height: 170
                title: "厚度偏差 (mm)"; statusState: 0
                Item {
                    x: 10; y: 35; width: parent.width - 20; height: 120
                    Rectangle { anchors.centerIn: parent; width: parent.width; height: 1; color: "#3a5a7a" }
                    Text { anchors.horizontalCenter: parent.horizontalCenter; y: 48; text: "0"; font.pixelSize: 8; color: "#616161" }
                    Row {
                        anchors.centerIn: parent; spacing: 8
                        Repeater {
                            model: [
                                {label: "F1", val: -0.02}, {label: "F2", val: 0.01},
                                {label: "F3", val: -0.01}, {label: "F4", val: 0.02},
                                {label: "F5", val: 0.03}, {label: "F6", val: -0.01}, {label: "F7", val: 0.02}
                            ]
                            Item {
                                width: 28; height: 88
                                Rectangle {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    y: modelData.val >= 0 ? 44 - (modelData.val * 200) : 44
                                    width: 22; height: Math.abs(modelData.val) * 200; radius: 2
                                    color: Math.abs(modelData.val) > 0.08 ? "#F44336" : Math.abs(modelData.val) > 0.04 ? "#FFA726" : "#4CAF50"
                                }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; y: 90; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                            }
                        }
                    }
                    Rectangle { y: 28; width: parent.width; height: 1; color: "#FFA726"; opacity: 0.5 }
                    Rectangle { y: 60; width: parent.width; height: 1; color: "#FFA726"; opacity: 0.5 }
                }
            }

            // ── Tension and speed ──
            HyPanel {
                x: parent.width * 0.5; y: 230
                width: parent.width * 0.48; height: 170
                title: "张力 & 温度"
                statusState: 0

                Grid {
                    x: 12; y: 35; columns: 2; spacing: 8

                    Repeater {
                        model: [
                            {label: "F1入口温度", value: "1050 ℃", st: 0},
                            {label: "F7出口温度", value: "880 ℃", st: 0},
                            {label: "F1-F2张力", value: "28 kN", st: 0},
                            {label: "辊缝润滑", value: "正常", st: 0},
                            {label: "轧辊振动", value: "4.2 mm/s", st: 0},
                            {label: "轴承温度", value: "72.5 ℃", st: 0}
                        ]
                        Rectangle {
                            width: 130; height: 55; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Column {
                                anchors.centerIn: parent; spacing: 3
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.value; font.pixelSize: 12; color: modelData.st === 2 ? "#F44336" : "#81C784"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── AGC Status indicator ──
            HyPanel {
                x: 0; y: 408
                width: parent.width; height: 55
                title: ""
                statusState: 0

                Row {
                    x: 15; y: 15; spacing: 20
                    Rectangle {
                        width: 28; height: 28; radius: 14; color: "#1a3a2a"; border.width: 2; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "✓"; font.pixelSize: 14; color: "#4CAF50"; font.bold: true }
                    }
                    Column {
                        spacing: 4
                        Text { text: "AGC 系统运行正常"; font.pixelSize: 12; color: "#4CAF50"; font.bold: true }
                        Text { text: "厚度偏差 ±0.03mm (目标 ±0.05mm)"; font.pixelSize: 9; color: "#9E9E9E" }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 3: Quality Detail — Temperature profile, quality table
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageQuality

        Item {
            id: qualityPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "成材率", value: "98.2", unit: "%", state: 0},
                    {label: "合格率", value: "99.5", unit: "%", state: 0},
                    {label: "废品率", value: "0.5", unit: "%", state: 0},
                    {label: "本班产量", value: "1250", unit: "t", state: 0},
                    {label: "改判量", value: "8.5", unit: "t", state: 0}
                ]
            }

            // ── Temperature profile ──
            HyPanel {
                x: 0; y: 42
                width: parent.width; height: 170
                title: "温度曲线"
                statusState: 0

                // Simplified temperature profile graph
                Canvas {
                    x: 10; y: 35
                    width: parent.width - 20; height: 120
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)

                        // Grid lines
                        ctx.strokeStyle = "#1a2a4a"
                        ctx.lineWidth = 1
                        for (var g = 0; g < 5; g++) {
                            var gy = 15 + g * 25
                            ctx.beginPath(); ctx.moveTo(0, gy); ctx.lineTo(width, gy); ctx.stroke()
                        }

                        // Temperature profile line
                        ctx.strokeStyle = "#FF6B35"
                        ctx.lineWidth = 2
                        ctx.beginPath()
                        var points = [
                            {x: 20, y: 1050}, {x: 60, y: 1020},
                            {x: 100, y: 980}, {x: 140, y: 950},
                            {x: 180, y: 920}, {x: 220, y: 900},
                            {x: 260, y: 880}, {x: 300, y: 860}
                        ]

                        var minT = 800, maxT = 1100
                        var xScale = (width - 40) / (points.length - 1)
                        var yScale = 100 / (maxT - minT)

                        for (var p = 0; p < points.length; p++) {
                            var px = 20 + p * xScale
                            var py = 120 - (points[p].y - minT) * yScale
                            if (p === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py)
                        }
                        ctx.stroke()

                        // Target zone
                        ctx.fillStyle = "#2a5a3a"
                        ctx.globalAlpha = 0.2
                        ctx.fillRect(0, 120 - (880 - minT) * yScale, width, (880 - 830) * yScale)
                        ctx.globalAlpha = 1.0

                        // Labels
                        ctx.fillStyle = "#9E9E9E"
                        ctx.font = "9px sans-serif"
                        ctx.fillText("R1入口 1050℃", 15, 15)
                        ctx.fillText("F7出口 880℃", 190, 98)
                    }
                }
            }

            // ── Quality data table ──
            HyPanel {
                x: 0; y: 218
                width: parent.width; height: 200
                title: "质量数据表"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 2

                    // Header
                    Rectangle {
                        width: parent.parent.width - 20; height: 22; radius: 4
                        color: "#1a3a5a"
                        Row {
                            anchors.fill: parent; anchors.margins: 4
                            Text { width: 80; text: "参数"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                            Text { width: 60; text: "实际值"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                            Text { width: 60; text: "目标值"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                            Text { width: 50; text: "偏差"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                            Text { width: 50; text: "判定"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                        }
                    }

                    Repeater {
                        model: [
                            {param: "成品厚度", actual: "3.20", target: "3.20", dev: "0.00", pass: "合格"},
                            {param: "终轧温度", actual: "880", target: "880", dev: "0", pass: "合格"},
                            {param: "卷取温度", actual: "685", target: "680", dev: "+5", pass: "合格"},
                            {param: "宽度", actual: "1520", target: "1520", dev: "0", pass: "合格"},
                            {param: "凸度", actual: "0.035", target: "0.030", dev: "+0.005", pass: "合格"},
                            {param: "平坦度", actual: "12", target: "15", dev: "-3", pass: "合格"},
                            {param: "表面缺陷", actual: "0", target: "0", dev: "0", pass: "合格"}
                        ]
                        Rectangle {
                            width: parent.parent.width - 20; height: 20; radius: 2
                            color: index % 2 === 0 ? "#0f1628" : "#0a1220"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 80; text: modelData.param; font.pixelSize: 8; color: "#E0E0E0" }
                                Text { width: 60; text: modelData.actual; font.pixelSize: 8; color: "#81C784" }
                                Text { width: 60; text: modelData.target; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { width: 50; text: modelData.dev; font.pixelSize: 8; color: modelData.dev.charAt(0) === '+' ? "#FFA726" : "#81C784" }
                                Text { width: 50; text: modelData.pass; font.pixelSize: 8; color: "#4CAF50"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Alarm status ──
            HyAlarmBar {
                x: 0; y: 425
                width: parent.width; height: 50
                alarms: [
                    {level: "重要", message: "F5轧辊振动 4.2mm/s 正常范围内", timestamp: "2026-05-30 10:15:00", isAcknowledged: true},
                    {level: "一般", message: "冷却流量 3800m³/h 稳定", timestamp: "2026-05-30 10:00:00", isAcknowledged: true}
                ]
            }
        }
    }

    /* ----- Status bar ----- */

    // ── Status bar ──
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "轧线监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
