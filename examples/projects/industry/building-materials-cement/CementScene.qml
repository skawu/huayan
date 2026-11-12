pragma ComponentBehavior: Bound

/*!
    \qmltype CementScene
    \brief Building materials cement rotary kiln and emission monitoring scene.

    Multi-page prototype scene for cement production covering rotary kiln temperature profile,
    preheater/calciner stages, grate cooler, raw mill and cement mill monitoring, quality
    indicators (f-CaO, Blaine), SNCR denitrification, bag filter/ESP dust collection, and
    CEMS continuous emission monitoring across kiln, mill, and CEMS pages.

    Pages: Rotary Kiln (P0) → Mill Monitoring (P1) → CEMS Emission (P2)
    Data source: mock/cement-scene.json
*/

import QtQuick
import "../../../../shared/qml/components/base"
import "../../../../shared/qml/components/display"
import "../../../../shared/qml/components/alarm"
import "../../../../shared/qml/components/equipment"
import "../../../../shared/qml/components/process"
import "../../../../shared/qml/components/video"
import "../../../../shared/qml/components/state"
import "../../../../apps/common/qml/scenegraph"

Item {
    id: root
    width: 640
    height: 600

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("cement-scene.json")
    property int currentPage: 0

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2a2218"
    }

    /* ----- Data loading ----- */
    // SceneGraph components
    HySceneTemplate {
        id: sceneLoader
        onSceneLoaded: function(sceneId) {
            console.log("Scene loaded:", sceneId)
            statusText.text = "场景已加载: " + sceneId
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
            statusText.text = "场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */
    // Nav buttons
    Row {
        x: 550; y: 6
        spacing: 4
        Repeater {
            model: ["窑", "磨", "CEMS"]
            Rectangle {
                width: 24; height: 18; radius: 3
                color: currentPage === index ? "#4A9EFF" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#6AB0FF" : "#555"
                Text {
                    anchors.centerIn: parent
                    text: modelData
                    font.pixelSize: 7
                    color: "#E0E0E0"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: currentPage = index
                }
            }
        }
    }

    // Scene container
    Item {
        id: sceneContainer
        anchors.fill: parent
        anchors.margins: 10

        // ── Summary strip ──
        HySummaryStrip {
            x: 30; y: 20
            width: 510; height: 36
            metrics: [
                {label: "窑尾温度", value: "1085", unit: "℃", state: 0},
                {label: "分解炉", value: "875", unit: "℃", state: 0},
                {label: "窑速", value: "3.8", unit: "r/min", state: 0},
                {label: "NOx", value: "185", unit: "ppm", state: 0},
                {label: "f-CaO", value: "1.2", unit: "%", state: 0}
            ]
        }

        // ══════════ PAGE 0: ROTARY KILN ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Kiln overview
            HyPanel {
                x: 10; y: 5
                width: 360; height: 280
                title: "回转窑 φ4.8×72m"
                statusState: 0

                // Kiln body representation
                Rectangle {
                    x: 15; y: 40
                    width: 330; height: 70; radius: 8
                    color: "#0d0d0d"
                    border.width: 2
                    border.color: "#5a4a3a"

                    // Temperature gradient along kiln
                    Rectangle { x: 5; y: 0; width: 60; height: parent.height; radius: 6; color: "#FF6B4A"; opacity: 0.3 }
                    Rectangle { x: 65; y: 0; width: 60; height: parent.height; color: "#FFA726"; opacity: 0.3 }
                    Rectangle { x: 125; y: 0; width: 80; height: parent.height; color: "#FFD43B"; opacity: 0.2 }
                    Rectangle { x: 205; y: 0; width: 60; height: parent.height; color: "#81C784"; opacity: 0.2 }
                    Rectangle { x: 265; y: 0; width: 60; height: parent.height; radius: 6; color: "#4A9EFF"; opacity: 0.2 }

                    Text { x: 10; y: 8; text: "窑头"; font.pixelSize: 8; color: "#FF6B4A" }
                    Text { x: 290; y: 8; text: "窑尾"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { x: 130; y: 28; text: "1450℃ 烧结带"; font.pixelSize: 8; color: "#FFD43B"; font.bold: true }
                    Text { x: 10; y: 50; text: "火焰  1200℃"; font.pixelSize: 7; color: "#FFA726" }
                    Text { x: 270; y: 50; text: "物料 1085℃"; font.pixelSize: 7; color: "#81C784" }
                }

                // Kiln parameters
                Column {
                    x: 15; y: 120
                    spacing: 5
                    Row { spacing: 24
                        Column { spacing: 2
                            Text { text: "窑尾温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1085℃"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                        }
                        Column { spacing: 2
                            Text { text: "窑头温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1210℃"; font.pixelSize: 14; font.bold: true; color: "#FF6B4A" }
                        }
                        Column { spacing: 2
                            Text { text: "窑速"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "3.8 r/min"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Row { spacing: 12
                        Text { text: "主电机电流: 425A"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "窑尾O₂: 3.2%"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "窑尾CO: 0.08%"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                    Text { text: "三次风温: 985℃ · 二次风温: 1120℃ · 窑尾NOx: 650ppm"; font.pixelSize: 8; color: "#9E9E9E" }
                }

                // Safety interlocks
                Column {
                    x: 15; y: 210
                    spacing: 3
                    Row { spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "CO联锁: 0.08% (安全)"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                    Row { spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "高温风机: 运行 · 985rpm"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
            }

            // Preheater / Calciner
            HyPanel {
                x: 385; y: 5
                width: 175; height: 280
                title: "预热器 C1-C5"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Repeater {
                        model: [
                            {stage: "C1", temp: "325℃", diff: "+8℃", color: "#FFC107"},
                            {stage: "C2", temp: "520℃", diff: "+5℃", color: "#FFA726"},
                            {stage: "C3", temp: "680℃", diff: "+3℃", color: "#FFA726"},
                            {stage: "C4", temp: "780℃", diff: "+2℃", color: "#81C784"},
                            {stage: "C5", temp: "860℃", diff: "+1℃", color: "#81C784"}
                        ]
                        Row {
                            spacing: 8
                            Text { text: modelData.stage; font.pixelSize: 8; font.bold: true; color: "#E0E0E0"; width: 20 }
                            Text { text: modelData.temp; font.pixelSize: 8; color: "#FFA726"; width: 45 }
                            Text { text: modelData.diff; font.pixelSize: 7; color: modelData.color; width: 30 }
                            Rectangle {
                                width: 40; height: 4; radius: 2; color: "#1a1a1a"
                                Rectangle {
                                    width: parent.width * (index < 3 ? 0.7 : 0.3); height: parent.height; radius: 2
                                    color: modelData.color; opacity: 0.6
                                }
                            }
                        }
                    }
                    Rectangle {
                        width: 150; height: 1; color: "#333"; y: -2
                    }
                    Column { spacing: 3
                        Text { text: "分解炉: 875℃"; font.pixelSize: 9; color: "#FFD43B"; font.bold: true }
                        Text { text: "分解率: 92%"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "总压损: 4.8kPa"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                }
            }

            // Cooler
            HyPanel {
                x: 10; y: 295
                width: 270; height: 110
                title: "篦冷机"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 4
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "出料温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "82℃"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "篦速"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "28 str/min"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                        }
                    }
                    Text { text: "篦下压力 1室: 5.2kPa  2室: 4.8kPa  3室: 3.5kPa"; font.pixelSize: 7; color: "#9E9E9E" }
                }
            }

            HyTrend {
                x: 295; y: 295
                width: 265; height: 110
                title: "窑尾温度趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 1080},
                    {timestamp: "08:10", value: 1082},
                    {timestamp: "08:20", value: 1085},
                    {timestamp: "08:30", value: 1088},
                    {timestamp: "08:40", value: 1085},
                    {timestamp: "08:50", value: 1085}
                ]
                currentState: 0
            }

            HyAlarmBar {
                x: 10; y: 415
                width: 550; height: 75
                alarms: [
                    {level: "重要", message: "预热器C1出口温度偏高 325℃", timestamp: "2026-05-30 08:45:00", isAcknowledged: true},
                    {level: "一般", message: "窑尾NOx 650ppm 偏高", timestamp: "2026-05-30 08:30:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 1: MILL MONITORING ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Raw mill
            HyPanel {
                x: 10; y: 5
                width: 310; height: 230
                title: "原料磨 HRM3400 (立磨)"
                statusState: 0
                HyGauge {
                    x: 15; y: 40
                    width: 100; height: 80
                    value: 72.5
                    label: "磨机电流"
                    unit: "%"
                    rangeMin: 0
                    rangeMax: 100
                    alarmHigh: 95
                    warnHigh: 85
                    currentState: 0
                }
                HyGauge {
                    x: 125; y: 40
                    width: 100; height: 80
                    value: 4.8
                    label: "差压"
                    unit: "kPa"
                    rangeMin: 0
                    rangeMax: 10
                    alarmHigh: 8.5
                    warnHigh: 7.0
                    currentState: 0
                }
                Column {
                    x: 15; y: 130
                    spacing: 4
                    Text { text: "加载压力: 12.5 MPa"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "选粉机转速: 950 rpm"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "出口温度: 85℃ · 喂料: 420 t/h"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "80μm筛余: 11.2%"; font.pixelSize: 8; color: "#FFC107" }
                }
            }

            // Cement mill
            HyPanel {
                x: 335; y: 5
                width: 225; height: 230
                title: "水泥磨 φ4.2×13m"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Text { text: "磨机电流: 328A"; font.pixelSize: 9; color: "#81C784" }
                    Text { text: "出磨温度: 105℃"; font.pixelSize: 9; color: "#FFA726" }
                    Text { text: "比表面积: 355 m²/kg"; font.pixelSize: 9; color: "#81C784" }
                    Text { text: "辊压机压力: 9.8 MPa"; font.pixelSize: 9; color: "#4A9EFF" }
                    Text { text: "提升机电流: 185A"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "石膏掺量: 5.2%"; font.pixelSize: 9; color: "#9E9E9E" }
                    // Mill state
                    Row {
                        spacing: 8
                        Rectangle { width: 20; height: 14; radius: 3; color: "#4CAF50"; Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 7; color: "#FFF" } }
                        Text { text: "产能: 185 t/h"; font.pixelSize: 8; color: "#81C784" }
                    }
                }
            }

            // Quality panel
            HyPanel {
                x: 10; y: 245
                width: 550; height: 150
                title: "质量指标"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 30
                        Column { spacing: 2
                            Text { text: "f-CaO"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1.2%"; font.pixelSize: 16; font.bold: true; color: "#4CAF50" }
                            Text { text: "目标 0.5-2.0%"; font.pixelSize: 7; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "Blaine"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "355"; font.pixelSize: 16; font.bold: true; color: "#4CAF50" }
                            Text { text: "m²/kg"; font.pixelSize: 7; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "80μm筛余"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "2.8%"; font.pixelSize: 16; font.bold: true; color: "#81C784" }
                            Text { text: "目标 ≤4%"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Row { spacing: 16
                        Text { text: "熟料3d强度: 18.5 MPa"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "水泥SO₃: 2.8%"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                }
            }

            // Mill alarms
            HyAlarmBar {
                x: 10; y: 405
                width: 550; height: 85
                alarms: [
                    {level: "重要", message: "原料磨出口温度偏高 85℃", timestamp: "2026-05-30 08:40:00", isAcknowledged: true},
                    {level: "一般", message: "水泥磨减速机振动 4.2mm/s", timestamp: "2026-05-30 08:20:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 2: CEMS EMISSION ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // CEMS main display
            HyPanel {
                x: 10; y: 5
                width: 550; height: 200
                title: "CEMS 烟气连续监测"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 10

                    // Emission bars
                    Row {
                        spacing: 20
                        Column { spacing: 3
                            Text { text: "颗粒物"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "6.2"; font.pixelSize: 22; font.bold: true; color: "#4CAF50" }
                            Row {
                                spacing: 6
                                Text { text: "mg/m³"; font.pixelSize: 8; color: "#616161" }
                                Text { text: "限值 10"; font.pixelSize: 8; color: "#9E9E9E" }
                            }
                            Rectangle { width: 90; height: 6; radius: 3; color: "#1a1a1a"
                                Rectangle { width: parent.width * 0.62; height: parent.height; radius: 3; color: "#4CAF50"; opacity: 0.7 } }
                        }
                        Column { spacing: 3
                            Text { text: "NOx"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "185"; font.pixelSize: 22; font.bold: true; color: "#FFC107" }
                            Row {
                                spacing: 6
                                Text { text: "mg/m³"; font.pixelSize: 8; color: "#616161" }
                                Text { text: "限值 200"; font.pixelSize: 8; color: "#FFC107" }
                            }
                            Rectangle { width: 90; height: 6; radius: 3; color: "#1a1a1a"
                                Rectangle { width: parent.width * 0.92; height: parent.height; radius: 3; color: "#FFC107"; opacity: 0.7 } }
                        }
                        Column { spacing: 3
                            Text { text: "SO₂"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "22"; font.pixelSize: 22; font.bold: true; color: "#4CAF50" }
                            Row {
                                spacing: 6
                                Text { text: "mg/m³"; font.pixelSize: 8; color: "#616161" }
                                Text { text: "限值 50"; font.pixelSize: 8; color: "#9E9E9E" }
                            }
                            Rectangle { width: 90; height: 6; radius: 3; color: "#1a1a1a"
                                Rectangle { width: parent.width * 0.44; height: parent.height; radius: 3; color: "#4CAF50"; opacity: 0.7 } }
                        }
                    }

                    Text { text: "标准: GB 4915 超低排放限值"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "排放达标率: 100% · CEMS运行: 正常 · 上次校准: 2026-05-30 02:00"; font.pixelSize: 8; color: "#81C784" }
                }
            }

            // SNCR denitrification
            HyPanel {
                x: 10; y: 215
                width: 270; height: 160
                title: "SNCR 脱硝系统"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 24
                        Column { spacing: 2
                            Text { text: "入口NOx"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "650 ppm"; font.pixelSize: 14; font.bold: true; color: "#FF6B4A" }
                        }
                        Column { spacing: 2
                            Text { text: "出口NOx"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "185 mg/m³"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                        }
                    }
                    Text { text: "脱硝效率: 71.5%"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "氨水流量: 1.8 m³/h · 浓度 20%"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "氨逃逸: 3.2 ppm (限值 8 ppm)"; font.pixelSize: 8; color: "#4CAF50" }
                }
            }

            // Bag filter / ESP
            HyPanel {
                x: 295; y: 215
                width: 265; height: 160
                title: "除尘系统"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 24
                        Column { spacing: 2
                            Text { text: "袋收尘差压"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1.2 kPa"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "排放浓度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "6.2 mg/m³"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                        }
                    }
                    Text { text: "ESP二次电压: 45kV · 电流: 380mA"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "脉冲清灰: 正常运行"; font.pixelSize: 8; color: "#4CAF50" }
                    Text { text: "滤袋寿命: 2.8年 (设计8年)"; font.pixelSize: 8; color: "#FFC107" }
                }
            }

            // Emission trend
            HyTrend {
                x: 10; y: 385
                width: 550; height: 105
                title: "NOx 排放趋势 (mg/m³)"
                dataSeries: [
                    {timestamp: "08:00", value: 192},
                    {timestamp: "08:10", value: 188},
                    {timestamp: "08:20", value: 185},
                    {timestamp: "08:30", value: 190},
                    {timestamp: "08:40", value: 183},
                    {timestamp: "08:50", value: 185}
                ]
                currentState: 0
            }

            // Alarm
            HyAlarmBar {
                x: 10; y: 425
                width: 550; height: 65
                alarms: [
                    {level: "重要", message: "NOx 185mg/m³ 接近限值200", timestamp: "2026-05-30 08:40:00", isAcknowledged: false},
                    {level: "一般", message: "窑尾烟气O₂偏低 3.2%", timestamp: "2026-05-30 08:25:00", isAcknowledged: true}
                ]
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "重要", message: "NOx 185mg/m³ 接近限值", timestamp: "2026-05-30 08:40:00", isAcknowledged: false},
                {level: "一般", message: "预热器C1温度偏高", timestamp: "2026-05-30 08:45:00", isAcknowledged: true}
            ]
        }
    }

    /* ----- Status bar ----- */
    // Status bar
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "水泥窑场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
