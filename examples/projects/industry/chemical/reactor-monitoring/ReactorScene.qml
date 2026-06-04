pragma ComponentBehavior: Bound

/*!
    \qmltype ReactorScene
    \brief Chemical reactor monitoring overview scene (temperature, pressure, SIS).

    Multi-page prototype scene for chemical stirred tank reactor (STR) monitoring
    per GB/T 50770-2013 and ISA-88 batch control standards. Displays real-time
    data for reaction temperature, pressure, liquid level, agitator motor
    parameters, jacket temperature, feed flow, pH, and SIS safety interlock
    status across overview, batch process, and equipment detail pages.

    Pages: Overview (P0) → Batch Process (P1) → Equipment Detail (P2)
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
import "../../../../../src/SceneGraph"

Item {
    id: root
    width: 640
    height: 600

    readonly property string sceneJsonPath: Qt.resolvedUrl("reactor-scene.json")
    property int currentPage: 0  // 0=Overview, 1=Process, 2=Detail

    /* ----- Data model ----- */

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

    /* ----- Appearance ----- */

    // SceneGraph components
    SceneTemplate {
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

    SceneInstance {
        id: sceneInstance
        onInstanceReady: { console.log("Instance ready") }
    }

    SceneDataBinder {
        id: dataBinder
    }

    SceneRenderer {
        id: sceneRenderer
        onRenderComplete: {
            console.log("Render complete")
            statusText.text = "场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */

    // ── Page Navigation ──
    Item {
        x: 30; y: 8
        width: 580; height: 28

        Row {
            spacing: 4
            Repeater {
                model: [
                    {label: "总览", page: 0},
                    {label: "批次工艺", page: 1},
                    {label: "设备详情", page: 2}
                ]
                delegate: Rectangle {
                    width: 80; height: 24; radius: 4
                    color: currentPage === modelData.page ? "#3a5a7a" : "#1a1a2e"
                    border.width: 1
                    border.color: currentPage === modelData.page ? "#5a8ab6" : "#2a3a55"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        font.pixelSize: 11
                        color: currentPage === modelData.page ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: currentPage = modelData.page
                    }
                }
            }
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 0 — Overview (Original P&ID layout)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 0
        anchors.fill: parent
        anchors.topMargin: 40

        // Summary strip
        HySummaryStrip {
            x: 30; y: 8
            width: 580; height: 40
            metrics: [
                {label: "反应温度", value: "85.3", unit: "℃", state: 0},
                {label: "釜内压力", value: "0.45", unit: "MPa", state: 0},
                {label: "液位", value: "62.5", unit: "%", state: 0},
                {label: "pH值", value: "6.82", unit: "", state: 0},
                {label: "搅拌转速", value: "180", unit: "rpm", state: 0}
            ]
        }

        // Reactor tank visualization area
        HyPanel {
            x: 30; y: 58
            width: 280; height: 260
            title: "反应釜 R-101"
            statusState: 0

            // Internal reactor body representation
            Rectangle {
                x: 15; y: 40
                width: 110; height: 180
                radius: 55
                color: "#3a3a3a"
                border.width: 2
                border.color: "#5a7a9a"

                // Jacket representation
                Rectangle {
                    anchors.fill: parent
                    radius: 55
                    color: "transparent"
                    border.width: 1
                    border.color: "#4a6a8a"
                    anchors.margins: 8
                }

                // Internal parameters
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 20
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "T 85.3℃"
                    font.pixelSize: 11
                    font.bold: true
                    color: "#FF6B4A"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 38
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "P 0.45MPa"
                    font.pixelSize: 10
                    color: "#4A9EFF"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 56
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "L 62.5%"
                    font.pixelSize: 10
                    color: "#4CAF50"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 74
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "pH 6.82"
                    font.pixelSize: 10
                    color: "#FFD43B"
                }

                // Stirrer icon (simple representation)
                Rectangle {
                    anchors.centerIn: parent
                    width: 6; height: 60; radius: 3
                    color: "#9E9E9E"
                    transform: Rotation { origin.x: 3; origin.y: 30; angle: 0 }
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 40; height: 4; radius: 2
                    color: "#9E9E9E"
                    anchors.verticalCenterOffset: 20
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 40; height: 4; radius: 2
                    color: "#9E9E9E"
                    anchors.verticalCenterOffset: -20
                }
            }

            // Jacket inlet/outlet labels
            Text {
                x: 130; y: 55
                text: "夹套进 210℃"
                font.pixelSize: 9; color: "#FFA726"
            }
            Text {
                x: 130; y: 75
                text: "夹套出 218℃"
                font.pixelSize: 9; color: "#FFA726"
            }
            Text {
                x: 130; y: 100
                text: "搅拌 180rpm"
                font.pixelSize: 9; color: "#CE93D8"
            }
            Text {
                x: 130; y: 120
                text: "电流 35.2A"
                font.pixelSize: 9; color: "#CE93D8"
            }
            Text {
                x: 130; y: 145
                text: "批次 B2026-0501"
                font.pixelSize: 9; color: "#81C784"
            }
            Text {
                x: 130; y: 163
                text: "升温阶段 60%"
                font.pixelSize: 9; color: "#81C784"
            }
        }

        // Right panel: Feed system
        HyPanel {
            x: 325; y: 58
            width: 190; height: 260
            title: "进料系统"
            statusState: 0

            // Feed A valve
            Text {
                x: 15; y: 40
                text: "进料 A"; font.pixelSize: 10; color: "#E0E0E0"
            }
            HyValve {
                x: 70; y: 35
                width: 50; height: 80
                opening: 75; isManual: false; isSealed: true; currentState: 0
            }
            Text {
                x: 15; y: 70
                text: "3200 L/h"; font.pixelSize: 9; color: "#81C784"
            }

            // Feed B valve
            Text {
                x: 15; y: 120
                text: "进料 B"; font.pixelSize: 10; color: "#E0E0E0"
            }
            HyValve {
                x: 70; y: 115
                width: 50; height: 80
                opening: 45; isManual: false; isSealed: true; currentState: 0
            }
            Text {
                x: 15; y: 150
                text: "1500 L/h"; font.pixelSize: 9; color: "#81C784"
            }

            // Catalyst pump
            Text {
                x: 15; y: 205
                text: "催化剂泵"; font.pixelSize: 10; color: "#E0E0E0"
            }
            HyPump {
                x: 80; y: 200
                width: 80; height: 50
                flowRate: 25.0; dischargePressure: 1.2; rpm: 1450
                isRunning: true; currentState: 0
            }
        }

        // Condenser panel
        HyPanel {
            x: 30; y: 330
            width: 220; height: 120
            title: "冷凝器 E-101"
            statusState: 0

            Text {
                x: 15; y: 40
                text: "出口温度"; font.pixelSize: 10; color: "#E0E0E0"
            }
            Text {
                x: 15; y: 58
                text: "75℃"; font.pixelSize: 16; font.bold: true; color: "#4A9EFF"
            }
            Text {
                x: 15; y: 80
                text: "冷却水 85 m³/h"; font.pixelSize: 10; color: "#81C784"
            }

            Rectangle {
                x: 130; y: 40
                width: 70; height: 60; radius: 8
                color: "#3a4a5a"
                border.width: 1; border.color: "#5a7a9a"

                Text {
                    anchors.centerIn: parent
                    text: "CW\n38℃"
                    font.pixelSize: 10
                    color: "#90CAF9"
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        // SIS safety indicators
        HyPanel {
            x: 265; y: 330
            width: 120; height: 120
            title: "SIS 安全"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 10
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-01 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-02 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-03 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#FFA500" }
                    Text { text: "ESD 待命"; font.pixelSize: 9; color: "#E0E0E0" }
                }
            }
        }

        // Gauges
        HyPanel {
            x: 400; y: 330
            width: 210; height: 120
            title: "工艺参数"
            statusState: 0

            HyGauge {
                x: 10; y: 35; width: 90; height: 75
                value: 85.3; label: "温度"; unit: "℃"
                alarmHigh: 120; warnHigh: 95; currentState: 0
            }

            HyGauge {
                x: 110; y: 35; width: 90; height: 75
                value: 0.45; label: "压力"; unit: "MPa"
                alarmHigh: 1.5; warnHigh: 0.8; currentState: 0
            }
        }

        // Trend for reaction temperature
        HyTrend {
            x: 30; y: 460
            width: 330; height: 95
            title: "反应温度趋势"
            dataSeries: [
                {timestamp: "09:00", value: 65.2},
                {timestamp: "09:10", value: 72.8},
                {timestamp: "09:20", value: 78.5},
                {timestamp: "09:30", value: 82.1},
                {timestamp: "09:40", value: 84.6},
                {timestamp: "09:50", value: 85.3}
            ]
            currentState: 0
        }

        // Alarm bar
        HyAlarmBar {
            x: 380; y: 460
            width: 230; height: 95
            alarms: [
                {level: "紧急", message: "反应温度高高报警", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
                {level: "重要", message: "夹套出口温升异常", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
                {level: "一般", message: "进料A偏差超限", timestamp: "2026-05-30 09:15:00", isAcknowledged: true}
            ]
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 1 — Process (Batch recipe execution and control)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 1
        anchors.fill: parent
        anchors.topMargin: 40

        // ── Batch header ──
        HyPanel {
            x: 30; y: 8
            width: 580; height: 60
            title: "批次配方执行"
            statusState: 0

            Row {
                x: 15; y: 35; spacing: 30

                Column {
                    spacing: 2
                    Text { text: "配方"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "对硝基苯甲酸 v2.1"; font.pixelSize: 11; color: "#81C784"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "批次号"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "B2026-0501-003"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "当前阶段"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "升温阶段"; font.pixelSize: 11; color: "#FFA726"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "预计剩余"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "00:16:32"; font.pixelSize: 11; color: "#CE93D8"; font.bold: true }
                }
            }
        }

        // ── Batch step progress ──
        HyPanel {
            x: 30; y: 78
            width: 580; height: 90
            title: "步骤序列"
            statusState: 0

            // Step progress bar
            Rectangle {
                x: 15; y: 40
                width: 550; height: 20; radius: 4
                color: "#1a1a2e"
                border.width: 1; border.color: "#2a3a55"

                // Progress fill (60% = 3 of 5 steps)
                Rectangle {
                    width: parent.width * 0.6; height: parent.height; radius: 4
                    color: "#2a6a4a"
                }

                // Step markers with labels
                Item {
                    x: 0; y: 0
                    width: parent.width; height: parent.height

                    // Step 1 - completed
                    Rectangle { x: 0; width: parent.width * 0.2; height: parent.height; color: "transparent"
                        Rectangle { x: parent.width * 0.5 - 6; y: -10; width: 12; height: 12; radius: 6; color: "#4CAF50" }
                        Text { x: parent.width * 0.5 - 10; y: 22; text: "装料"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                    // Step 2 - active
                    Rectangle { x: parent.width * 0.2; width: parent.width * 0.2; height: parent.height; color: "transparent"
                        Rectangle { x: parent.width * 0.5 - 6; y: -10; width: 12; height: 12; radius: 6; color: "#FFA726" }
                        Text { x: parent.width * 0.5 - 10; y: 22; text: "升温"; font.pixelSize: 8; color: "#FFA726" }
                    }
                    // Step 3 - pending
                    Rectangle { x: parent.width * 0.4; width: parent.width * 0.2; height: parent.height; color: "transparent"
                        Rectangle { x: parent.width * 0.5 - 6; y: -10; width: 12; height: 12; radius: 6; color: "#616161" }
                        Text { x: parent.width * 0.5 - 10; y: 22; text: "恒温"; font.pixelSize: 8; color: "#616161" }
                    }
                    // Step 4 - pending
                    Rectangle { x: parent.width * 0.6; width: parent.width * 0.2; height: parent.height; color: "transparent"
                        Rectangle { x: parent.width * 0.5 - 6; y: -10; width: 12; height: 12; radius: 6; color: "#616161" }
                        Text { x: parent.width * 0.5 - 10; y: 22; text: "降温"; font.pixelSize: 8; color: "#616161" }
                    }
                    // Step 5 - pending
                    Rectangle { x: parent.width * 0.8; width: parent.width * 0.2; height: parent.height; color: "transparent"
                        Rectangle { x: parent.width * 0.5 - 6; y: -10; width: 12; height: 12; radius: 6; color: "#616161" }
                        Text { x: parent.width * 0.5 - 10; y: 22; text: "出料"; font.pixelSize: 8; color: "#616161" }
                    }
                }
            }

            // Batch parameters
            Row {
                x: 15; y: 65; spacing: 20
                Column {
                    spacing: 2
                    Text { text: "当前温度"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "85.3℃ / 目标 120℃"; font.pixelSize: 10; color: "#FF6B4A"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "升温速率"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "2.1 ℃/min"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "进料A累计"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "4850 / 5000 kg"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                }
            }
        }

        // ── SIS safety function status ──
        HyPanel {
            x: 30; y: 178
            width: 580; height: 120
            title: "SIS 安全仪表功能"
            statusState: 0

            Column {
                x: 15; y: 35; spacing: 8

                // SIF-01
                Row {
                    spacing: 12
                    Rectangle {
                        width: 80; height: 18; radius: 4
                        color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "SIF-01 正常"; font.pixelSize: 9; color: "#FFFFFF" }
                    }
                    Text { text: "超温保护  (SIL 2)  "; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "TT-101 x3  2oo3"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "SP: 150℃"; font.pixelSize: 9; color: "#90CAF9" }
                }

                // SIF-02
                Row {
                    spacing: 12
                    Rectangle {
                        width: 80; height: 18; radius: 4
                        color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "SIF-02 正常"; font.pixelSize: 9; color: "#FFFFFF" }
                    }
                    Text { text: "超压保护  (SIL 3)  "; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "PT-101 x3  2oo3"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "SP: 1.5 MPa"; font.pixelSize: 9; color: "#90CAF9" }
                }

                // SIF-03
                Row {
                    spacing: 12
                    Rectangle {
                        width: 80; height: 18; radius: 4
                        color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "SIF-03 正常"; font.pixelSize: 9; color: "#FFFFFF" }
                    }
                    Text { text: "搅拌故障联锁 (SIL 2)"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "CT x3 + 转速  1oo2 OR"; font.pixelSize: 9; color: "#9E9E9E" }
                }

                // ESD
                Row {
                    spacing: 12
                    Rectangle {
                        width: 80; height: 18; radius: 4
                        color: "#FFA500"
                        Text { anchors.centerIn: parent; text: "ESD 待命"; font.pixelSize: 9; color: "#FFFFFF" }
                    }
                    Text { text: "紧急停车系统  失电触发 XV 关+BDV 开"; font.pixelSize: 9; color: "#E0E0E0" }
                    Rectangle {
                        width: 50; height: 20; radius: 4
                        color: "#6a1a1a"
                        border.width: 1; border.color: "#F44336"
                        Text { anchors.centerIn: parent; text: "测试中"; font.pixelSize: 8; color: "#FFCDD2" }
                    }
                }
            }
        }

        // ── Batch parameters and setpoint comparison ──
        HyPanel {
            x: 30; y: 308
            width: 280; height: 155
            title: "配方参数对比"
            statusState: 0

            Column {
                x: 15; y: 35; spacing: 4
                width: 250

                // Header
                Row {
                    spacing: 20
                    Text { text: "参数"; font.pixelSize: 9; color: "#9E9E9E"; width: 80 }
                    Text { text: "设定值"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "当前值"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "偏差"; font.pixelSize: 9; color: "#9E9E9E"; width: 40 }
                }

                Rectangle { width: 250; height: 1; color: "#2a3a55" }

                Row {
                    spacing: 20
                    Text { text: "温度"; font.pixelSize: 9; color: "#E0E0E0"; width: 80 }
                    Text { text: "120.0℃"; font.pixelSize: 9; color: "#FFD43B"; width: 60 }
                    Text { text: "85.3℃"; font.pixelSize: 9; color: "#FF6B4A"; width: 60 }
                    Text { text: "+34.7"; font.pixelSize: 9; color: "#FFA726"; width: 40 }
                }
                Row {
                    spacing: 20
                    Text { text: "压力"; font.pixelSize: 9; color: "#E0E0E0"; width: 80 }
                    Text { text: "0.80MPa"; font.pixelSize: 9; color: "#FFD43B"; width: 60 }
                    Text { text: "0.45MPa"; font.pixelSize: 9; color: "#4A9EFF"; width: 60 }
                    Text { text: "0.35"; font.pixelSize: 9; color: "#81C784"; width: 40 }
                }
                Row {
                    spacing: 20
                    Text { text: "pH"; font.pixelSize: 9; color: "#E0E0E0"; width: 80 }
                    Text { text: "6.5-7.5"; font.pixelSize: 9; color: "#FFD43B"; width: 60 }
                    Text { text: "6.82"; font.pixelSize: 9; color: "#4CAF50"; width: 60 }
                    Text { text: "✓"; font.pixelSize: 9; color: "#4CAF50"; width: 40 }
                }
                Row {
                    spacing: 20
                    Text { text: "液位"; font.pixelSize: 9; color: "#E0E0E0"; width: 80 }
                    Text { text: "65.0%"; font.pixelSize: 9; color: "#FFD43B"; width: 60 }
                    Text { text: "62.5%"; font.pixelSize: 9; color: "#4A9EFF"; width: 60 }
                    Text { text: "2.5"; font.pixelSize: 9; color: "#81C784"; width: 40 }
                }
                Row {
                    spacing: 20
                    Text { text: "搅拌"; font.pixelSize: 9; color: "#E0E0E0"; width: 80 }
                    Text { text: "180rpm"; font.pixelSize: 9; color: "#FFD43B"; width: 60 }
                    Text { text: "180rpm"; font.pixelSize: 9; color: "#4CAF50"; width: 60 }
                    Text { text: "✓"; font.pixelSize: 9; color: "#4CAF50"; width: 40 }
                }
            }
        }

        // ── Temperature profile trend ──
        HyTrend {
            x: 325; y: 308
            width: 285; height: 155
            title: "批次温度曲线 (升温阶段)"
            dataSeries: [
                {timestamp: "09:00", value: 65.2},
                {timestamp: "09:10", value: 72.8},
                {timestamp: "09:20", value: 78.5},
                {timestamp: "09:30", value: 82.1},
                {timestamp: "09:40", value: 84.6},
                {timestamp: "09:50", value: 85.3}
            ]
            currentState: 0
        }

        // Alarm bar
        HyAlarmBar {
            x: 30; y: 470
            width: 580; height: 95
            alarms: [
                {level: "紧急", message: "反应温度高高报警", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
                {level: "重要", message: "夹套出口温升异常", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
                {level: "一般", message: "进料A偏差超限", timestamp: "2026-05-30 09:15:00", isAcknowledged: true}
            ]
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 2 — Detail (Equipment detail view)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 2
        anchors.fill: parent
        anchors.topMargin: 40

        // ── Motor and drive detail ──
        HyPanel {
            x: 30; y: 8
            width: 290; height: 180
            title: "搅拌驱动系统"
            statusState: 0

            HyMotor {
                x: 10; y: 35
                width: 130; height: 130
                current: 35.2
                temperature: 62
                rpm: 180
                power: 75
                isRunning: true
                currentState: 0
            }

            // Drive details
            Column {
                x: 150; y: 40; spacing: 6
                Row {
                    spacing: 6
                    Text { text: "转速:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Text { text: "180 rpm"; font.pixelSize: 9; color: "#CE93D8"; font.bold: true }
                }
                Row {
                    spacing: 6
                    Text { text: "电流:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Text { text: "35.2 A"; font.pixelSize: 9; color: "#CE93D8"; font.bold: true }
                }
                Row {
                    spacing: 6
                    Text { text: "功率:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Text { text: "75 kW"; font.pixelSize: 9; color: "#CE93D8"; font.bold: true }
                }
                Row {
                    spacing: 6
                    Text { text: "温度:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Text { text: "62 ℃"; font.pixelSize: 9; color: "#FFA726"; font.bold: true }
                }
                Rectangle { width: 120; height: 1; color: "#2a3a55" }
                Row {
                    spacing: 6
                    Text { text: "密封:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 8; color: "#FFFFFF" }
                    }
                }
                Row {
                    spacing: 6
                    Text { text: "变频器:"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                    Text { text: "48.2 Hz"; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                }
            }
        }

        // ── Valve position detail ──
        HyPanel {
            x: 340; y: 8
            width: 270; height: 180
            title: "阀门状态"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 8

                Row {
                    spacing: 12
                    HyValve { width: 42; height: 65; opening: 75; isManual: false; currentState: 0 }
                    Column {
                        spacing: 3; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "FV-101A 进料A"; font.pixelSize: 9; color: "#E0E0E0" }
                        Text { text: "开度 75%"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        Text { text: "3200 L/h"; font.pixelSize: 9; color: "#81C784" }
                        Text { text: "自动 PID"; font.pixelSize: 8; color: "#616161" }
                    }
                }

                Row {
                    spacing: 12
                    HyValve { width: 42; height: 65; opening: 45; isManual: false; currentState: 0 }
                    Column {
                        spacing: 3; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "FV-101B 进料B"; font.pixelSize: 9; color: "#E0E0E0" }
                        Text { text: "开度 45%"; font.pixelSize: 9; color: "#FFA726"; font.bold: true }
                        Text { text: "1500 L/h"; font.pixelSize: 9; color: "#81C784" }
                        Text { text: "自动 PID"; font.pixelSize: 8; color: "#616161" }
                    }
                }

                Row {
                    spacing: 12
                    HyValve { width: 42; height: 65; opening: 100; isManual: false; isSealed: true; currentState: 0 }
                    Column {
                        spacing: 3; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "XV-101 SIS切断阀"; font.pixelSize: 9; color: "#E0E0E0" }
                        Text { text: "全开"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        Text { text: "SIL 2 认证 得电关"; font.pixelSize: 8; color: "#F44336" }
                    }
                }
            }
        }

        // ── Pump details ──
        HyPanel {
            x: 30; y: 198
            width: 290; height: 130
            title: "进料泵参数"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 10

                Row {
                    spacing: 16
                    HyPump {
                        width: 90; height: 55
                        flowRate: 25.0; dischargePressure: 1.2; rpm: 1450
                        isRunning: true; currentState: 0
                    }
                    Column {
                        spacing: 4; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "P-102 催化剂计量泵"; font.pixelSize: 9; color: "#E0E0E0" }
                        Text { text: "流量 25 L/h"; font.pixelSize: 9; color: "#81C784" }
                        Text { text: "出口压力 1.2 MPa"; font.pixelSize: 9; color: "#90CAF9" }
                        Text { text: "冲程 65%"; font.pixelSize: 9; color: "#CE93D8" }
                    }
                }
            }
        }

        // ── Condenser heat exchanger detail ──
        HyPanel {
            x: 340; y: 198
            width: 270; height: 130
            title: "冷凝器 E-101 参数"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6
                Row {
                    spacing: 10
                    Text { text: "热侧出口:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "75℃"; font.pixelSize: 10; color: "#FF6B4A"; font.bold: true }
                }
                Row {
                    spacing: 10
                    Text { text: "冷却水进:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "32℃"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                }
                Row {
                    spacing: 10
                    Text { text: "冷却水出:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "38℃"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                }
                Row {
                    spacing: 10
                    Text { text: "冷却水流量:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "85 m³/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                }
                Row {
                    spacing: 10
                    Text { text: "换热量:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "325 kW"; font.pixelSize: 10; color: "#FFD43B"; font.bold: true }
                }
                Row {
                    spacing: 10
                    Text { text: "效率:"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "87%"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                }
            }
        }

        // ── GDS gas detection ──
        HyPanel {
            x: 30; y: 338
            width: 290; height: 115
            title: "GDS 气体检测"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 16
                    Column {
                        spacing: 3
                        Text { text: "可燃气体"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4
                            Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                            Text { text: "0% LEL"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        }
                    }
                    Column {
                        spacing: 3
                        Text { text: "CO"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4
                            Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                            Text { text: "0 ppm"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        }
                    }
                    Column {
                        spacing: 3
                        Text { text: "H₂S"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4
                            Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                            Text { text: "0 ppm"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        }
                    }
                    Column {
                        spacing: 3
                        Text { text: "VOCs"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4
                            Rectangle { width: 8; height: 8; radius: 4; color: "#FFA500" }
                            Text { text: "5 ppm"; font.pixelSize: 9; color: "#FFA500"; font.bold: true }
                        }
                    }
                }
            }
        }

        // ── Trend and alarm at bottom ──
        HyTrend {
            x: 340; y: 338
            width: 270; height: 115
            title: "压力趋势"
            dataSeries: [
                {timestamp: "09:00", value: 0.42},
                {timestamp: "09:10", value: 0.44},
                {timestamp: "09:20", value: 0.43},
                {timestamp: "09:30", value: 0.45},
                {timestamp: "09:40", value: 0.44},
                {timestamp: "09:50", value: 0.45}
            ]
            currentState: 0
        }

        // ── Bottom alarm bar ──
        HyAlarmBar {
            x: 30; y: 460
            width: 580; height: 100
            alarms: [
                {level: "紧急", message: "反应温度高高报警", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
                {level: "重要", message: "夹套出口温升异常", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
                {level: "一般", message: "进料A偏差超限", timestamp: "2026-05-30 09:15:00", isAcknowledged: true},
                {level: "一般", message: "VOCs检测偏高 5ppm", timestamp: "2026-05-30 09:10:00", isAcknowledged: true}
            ]
        }
    }

    // ── Page indicator dots ──
    Row {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 28
        spacing: 6

        Repeater {
            model: 3
            delegate: Rectangle {
                width: 8; height: 8; radius: 4
                color: currentPage === index ? "#5a8ab6" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#7aaad6" : "#555555"
            }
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
            text: "反应釜场景就绪 | 总览"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    // Update status text on page change
    onCurrentPageChanged: {
        var pages = ["总览", "批次工艺", "设备详情"]
        statusText.text = "反应釜场景就绪 | " + pages[currentPage]
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
