pragma ComponentBehavior: Bound

/*!
    \qmltype PharmaScene
    \brief Pharmaceutical reactor CPP monitoring and cleanroom environmental control scene.

    Multi-page prototype scene for API manufacturing reactor monitoring covering critical process
    parameters (temperature, pressure, pH, agitation), SIS interlocks, HVAC cleanroom control,
    WFI/purified water systems, and airborne particle monitoring across CPP, batch, and
    cleanroom pages.

    Pages: CPP Monitoring (P0) → Batch Process (P1) → Cleanroom (P2)
    Data source: mock/pharma-scene.json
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

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("pharma-scene.json")
    property int currentPage: 0

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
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
            model: ["CPP", "批次", "环境"]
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
                {label: "反应温度", value: "78.5", unit: "℃", state: 0},
                {label: "釜内压力", value: "0.32", unit: "MPa", state: 0},
                {label: "搅拌转速", value: "150", unit: "rpm", state: 0},
                {label: "pH", value: "6.85", unit: "", state: 0},
                {label: "洁净区压差", value: "15", unit: "Pa", state: 0}
            ]
        }

        // ══════════ PAGE 0: CPP MONITORING ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Reactor visualization
            HyPanel {
                x: 10; y: 5
                width: 320; height: 280
                title: "反应釜 R-201 CPP 监控"
                statusState: 0

                // Reactor body
                Rectangle {
                    x: 15; y: 40
                    width: 120; height: 190
                    radius: 60
                    color: "#3a3a3a"
                    border.width: 2
                    border.color: "#5a7a9a"

                    Text { x: 0; y: 20; width: parent.width; text: "T 78.5℃"; font.pixelSize: 10; font.bold: true; color: "#FF6B4A"; horizontalAlignment: Text.AlignHCenter }
                    Text { x: 0; y: 38; width: parent.width; text: "P 0.32MPa"; font.pixelSize: 9; color: "#4A9EFF"; horizontalAlignment: Text.AlignHCenter }
                    Text { x: 0; y: 56; width: parent.width; text: "L 58.2%"; font.pixelSize: 9; color: "#4CAF50"; horizontalAlignment: Text.AlignHCenter }
                    Text { x: 0; y: 74; width: parent.width; text: "pH 6.85"; font.pixelSize: 9; color: "#FFD43B"; horizontalAlignment: Text.AlignHCenter }
                    Text { x: 0; y: 95; width: parent.width; text: "150 rpm"; font.pixelSize: 9; color: "#CE93D8"; horizontalAlignment: Text.AlignHCenter }
                }

                // CPP parameters
                Column {
                    x: 145; y: 40
                    spacing: 6
                    Repeater {
                        model: [
                            {label: "夹套进口", value: "185℃", color: "#FFA726"},
                            {label: "夹套出口", value: "192℃", color: "#FFA726"},
                            {label: "搅拌电流", value: "28.5A", color: "#CE93D8"},
                            {label: "批次", value: "B2026-0515", color: "#81C784"},
                            {label: "阶段", value: "升温(72%)", color: "#81C784"}
                        ]
                        Column { spacing: 2
                            Text { text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                        }
                    }
                }

                // SIS status
                Column {
                    x: 15; y: 240
                    spacing: 4
                    Row { spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "SIF-01 超温保护 正常"; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                    Row { spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "SIF-02 超压保护 正常"; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                }
            }

            // Feed / dosing
            HyPanel {
                x: 345; y: 5
                width: 215; height: 280
                title: "进料系统"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 12
                    Column { spacing: 4
                        Text { text: "进料 A (API)"; font.pixelSize: 9; color: "#E0E0E0" }
                        HyValve { width: 50; height: 60; opening: 70; isManual: false; isSealed: true; currentState: 0 }
                        Text { text: "2800 L/h"; font.pixelSize: 8; color: "#81C784" }
                    }
                    Column { spacing: 4
                        Text { text: "进料 B (溶剂)"; font.pixelSize: 9; color: "#E0E0E0" }
                        HyValve { width: 50; height: 60; opening: 35; isManual: false; isSealed: true; currentState: 0 }
                        Text { text: "1200 L/h"; font.pixelSize: 8; color: "#81C784" }
                    }
                    Column { spacing: 4
                        Text { text: "催化剂泵"; font.pixelSize: 9; color: "#E0E0E0" }
                        HyPump { width: 80; height: 40; flowRate: 15.0; dischargePressure: 0.8; rpm: 1200; isRunning: true; currentState: 0 }
                    }
                }
            }

            // CPP gauges
            HyPanel {
                x: 10; y: 295
                width: 250; height: 130
                title: "CPP 实时参数"
                statusState: 0
                HyGauge {
                    x: 10; y: 35
                    width: 70; height: 60
                    value: 78.5
                    label: "温度"
                    unit: "℃"
                    alarmHigh: 95
                    warnHigh: 85
                    currentState: 0
                }
                HyGauge {
                    x: 90; y: 35
                    width: 70; height: 60
                    value: 0.32
                    label: "压力"
                    unit: "MPa"
                    alarmHigh: 0.8
                    warnHigh: 0.6
                    currentState: 0
                }
                HyGauge {
                    x: 170; y: 35
                    width: 70; height: 60
                    value: 150
                    label: "转速"
                    unit: "rpm"
                    alarmHigh: 250
                    warnHigh: 220
                    currentState: 0
                }
            }

            HyTrend {
                x: 275; y: 295
                width: 285; height: 130
                title: "反应温度趋势 (CPP)"
                dataSeries: [
                    {timestamp: "09:00", value: 62.3},
                    {timestamp: "09:10", value: 68.5},
                    {timestamp: "09:20", value: 72.8},
                    {timestamp: "09:30", value: 76.2},
                    {timestamp: "09:40", value: 78.0},
                    {timestamp: "09:50", value: 78.5}
                ]
                currentState: 0
            }

            HyAlarmBar {
                x: 10; y: 435
                width: 550; height: 55
                alarms: [
                    {level: "紧急", message: "反应温度接近行动限 82℃", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
                    {level: "重要", message: "进料A累计偏差+1.8%", timestamp: "2026-05-30 09:30:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 1: BATCH PROCESS ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Batch recipe progress
            HyPanel {
                x: 10; y: 5
                width: 550; height: 130
                title: "批次执行 B2026-0515"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Text { text: "配方: 对硝基苯甲酸 (PNBA) v2.1"; font.pixelSize: 9; color: "#E0E0E0" }
                    Row {
                        spacing: 6
                        Rectangle { width: 14; height: 14; radius: 3; color: "#4CAF50"; Text { anchors.centerIn: parent; text: "✓"; font.pixelSize: 8; color: "#FFF" } }
                        Text { text: "装料"; font.pixelSize: 9; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                        Rectangle { width: 14; height: 14; radius: 3; color: "#4A9EFF"; Text { anchors.centerIn: parent; text: "▶"; font.pixelSize: 8; color: "#FFF" } }
                        Text { text: "升温 (72%)"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                        Rectangle { width: 14; height: 14; radius: 3; color: "#3a3a3a"; border.width: 1; border.color: "#555" }
                        Text { text: "恒温反应"; font.pixelSize: 9; color: "#616161"; anchors.verticalCenter: parent.verticalCenter }
                        Rectangle { width: 14; height: 14; radius: 3; color: "#3a3a3a"; border.width: 1; border.color: "#555" }
                        Text { text: "降温"; font.pixelSize: 9; color: "#616161"; anchors.verticalCenter: parent.verticalCenter }
                        Rectangle { width: 14; height: 14; radius: 3; color: "#3a3a3a"; border.width: 1; border.color: "#555" }
                        Text { text: "出料"; font.pixelSize: 9; color: "#616161"; anchors.verticalCenter: parent.verticalCenter }
                    }
                    Rectangle {
                        width: 520; height: 12; radius: 3; color: "#1a1a1a"
                        Rectangle { width: parent.width * 0.72; height: parent.height; radius: 3; color: "#4A9EFF"; opacity: 0.6 }
                        Text { anchors.centerIn: parent; text: "72% · 升温阶段 78.5℃→120℃"; font.pixelSize: 7; color: "#FFF" }
                    }
                    Text { text: "当前: 78.5℃ · 升温速率: 2.1℃/min · 预计剩余: 00:18:32"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // HVAC status
            HyPanel {
                x: 10; y: 145
                width: 270; height: 200
                title: "HVAC 洁净空调"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "送风温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "21.5℃"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "回风温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "23.2℃"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Row { spacing: 8
                        Text { text: "湿度: 52%"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "| 换气次数: 18次/h"; font.pixelSize: 8; color: "#4A9EFF" }
                    }
                    Row { spacing: 8
                        Text { text: "送风机: 运行"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "排风机: 运行"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                    Row { spacing: 8
                        Text { text: "初效差压: 85Pa"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "中效差压: 125Pa"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "高效差压: 380Pa"; font.pixelSize: 8; color: "#FFC107" }
                    }
                }
            }

            // Condenser
            HyPanel {
                x: 295; y: 145
                width: 265; height: 200
                title: "冷凝器 E-201"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "出口温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "68℃"; font.pixelSize: 16; font.bold: true; color: "#4A9EFF" }
                        }
                        Column { spacing: 2
                            Text { text: "冷却水"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "72 m³/h"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Text { text: "冷却水进/出: 32℃ → 42℃"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "回流比: 3.5 : 1"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Batch alarm
            HyAlarmBar {
                x: 10; y: 355
                width: 550; height: 135
                alarms: [
                    {level: "紧急", message: "升温速率超设定值 2.1℃/min", timestamp: "2026-05-30 09:40:00", isAcknowledged: false},
                    {level: "重要", message: "高效过滤器差压偏高 380Pa", timestamp: "2026-05-30 09:25:00", isAcknowledged: true},
                    {level: "一般", message: "进料A累计量偏差检查", timestamp: "2026-05-30 09:10:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 2: CLEANROOM ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Cleanroom pressure overview
            HyPanel {
                x: 10; y: 5
                width: 320; height: 220
                title: "洁净区压差梯度 D级"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    // Cleanroom layout diagram
                    Rectangle {
                        width: 295; height: 120; radius: 5
                        color: "#1a1a2e"
                        border.width: 1
                        border.color: "#2a3a55"
                        Text { x: 10; y: 5; text: "压差梯度图"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { x: 10; y: 25; text: "一般区"; font.pixelSize: 8; color: "#616161" }
                        Text { x: 10; y: 42; text: "│ ＋15Pa"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { x: 10; y: 59; text: "▼ 气锁间"; font.pixelSize: 8; color: "#FFC107" }
                        Text { x: 10; y: 76; text: "│ ＋12Pa"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { x: 10; y: 93; text: "▼ D级走廊"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { x: 150; y: 42; text: "操作间A: +18Pa ✓"; font.pixelSize: 8; color: "#81C784" }
                        Text { x: 150; y: 59; text: "操作间B: +16Pa ✓"; font.pixelSize: 8; color: "#81C784" }
                        Text { x: 150; y: 76; text: "称量间: +20Pa ✓"; font.pixelSize: 8; color: "#81C784" }
                    }

                    // Pressure values
                    Row {
                        spacing: 12
                        Column { spacing: 2
                            Text { text: "D级→一般区"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "15 Pa"; font.pixelSize: 12; font.bold: true; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "气锁→D级"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "12 Pa"; font.pixelSize: 12; font.bold: true; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "操作间→走廊"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "5 Pa"; font.pixelSize: 12; font.bold: true; color: "#FFC107" }
                        }
                    }
                }
            }

            // WFI water system
            HyPanel {
                x: 345; y: 5
                width: 215; height: 220
                title: "注射用水 WFI"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 12
                        Column { spacing: 2
                            Text { text: "电导率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "0.85"; font.pixelSize: 16; font.bold: true; color: "#81C784" }
                            Text { text: "μS/cm"; font.pixelSize: 8; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "TOC"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "32"; font.pixelSize: 16; font.bold: true; color: "#81C784" }
                            Text { text: "ppb"; font.pixelSize: 8; color: "#616161" }
                        }
                    }
                    Text { text: "循环温度: 82℃"; font.pixelSize: 8; color: "#FFA726" }
                    Text { text: "循环流量: 1.8 m/s"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "储罐液位: 65%"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "UV消毒: 运行中"; font.pixelSize: 8; color: "#4CAF50" }
                }
            }

            // Particle monitoring
            HyPanel {
                x: 10; y: 235
                width: 270; height: 170
                title: "悬浮粒子在线监测"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row {
                        spacing: 16
                        Column { spacing: 2
                            Text { text: "≥0.5μm"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                            Text { text: "125,000"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { text: "限值 3,520,000"; font.pixelSize: 7; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "≥5.0μm"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                            Text { text: "2,800"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { text: "限值 29,000"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Row {
                        spacing: 8
                        Text { text: "警戒限: 80%"; font.pixelSize: 8; color: "#FFC107" }
                        Text { text: "运行状态: 正常"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                    Text { text: "上次消毒: 2026-05-29 22:00"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Purified water
            HyPanel {
                x: 295; y: 235
                width: 265; height: 170
                title: "纯化水系统"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "电导率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1.2"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                            Text { text: "μS/cm"; font.pixelSize: 7; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "TOC"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "85"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                            Text { text: "ppb"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Text { text: "RO产水流量: 12.5 m³/h"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "RO回收率: 72%"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "EDI电压: 48V · 电流: 3.2A"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Particle trend
            HyTrend {
                x: 10; y: 415
                width: 550; height: 75
                title: "粒子趋势 (≥0.5μm /cm³)"
                dataSeries: [
                    {timestamp: "09:00", value: 115},
                    {timestamp: "09:10", value: 122},
                    {timestamp: "09:20", value: 118},
                    {timestamp: "09:30", value: 125},
                    {timestamp: "09:40", value: 120},
                    {timestamp: "09:50", value: 118}
                ]
                currentState: 0
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "紧急", message: "升温速率异常 2.1℃/min", timestamp: "2026-05-30 09:40:00", isAcknowledged: false},
                {level: "重要", message: "高效过滤器差压偏高 380Pa", timestamp: "2026-05-30 09:25:00", isAcknowledged: true}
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
            text: "制药反应釜场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
