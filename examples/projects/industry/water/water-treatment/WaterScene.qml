pragma ComponentBehavior: Bound

/*!
    \qmltype WaterScene
    \brief Water treatment plant monitoring overview scene (inlet, biological, effluent).

    Multi-page prototype scene for municipal wastewater treatment process monitoring
    per GB 18918-2002 discharge standards. Displays real-time water quality parameters
    including COD, NH₃-N, TP, pH, DO, and flow rates across overview, process flow,
    and equipment detail pages.

    Pages: Overview (P0) → Process Flow (P1) → Equipment Detail (P2)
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("water-treatment-scene.json")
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
                    {label: "工艺流程", page: 1},
                    {label: "设备详情", page: 2}
                ]
                delegate: Rectangle {
                    width: 80; height: 24; radius: 4
                    color: currentPage === modelData.page ? "#3a6a4a" : "#1a1a2e"
                    border.width: 1
                    border.color: currentPage === modelData.page ? "#5a9a6a" : "#2a3a55"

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
    // PAGE 0 — Overview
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
                {label: "进水流量", value: "3500", unit: "m³/h", state: 0},
                {label: "出水COD", value: "18.5", unit: "mg/L", state: 0},
                {label: "出水NH₃-N", value: "1.2", unit: "mg/L", state: 0},
                {label: "出水总磷", value: "0.32", unit: "mg/L", state: 0},
                {label: "出水pH", value: "7.35", unit: "", state: 0}
            ]
        }

        // ── Left: Inlet water quality ──
        HyPanel {
            x: 30; y: 58
            width: 280; height: 190
            title: "进水水质"
            statusState: 0

            Column {
                x: 15; y: 38; spacing: 6

                Row {
                    spacing: 16
                    Rectangle {
                        width: 120; height: 65; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "浊度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "25.8"; font.pixelSize: 18; font.bold: true; color: "#FFA726" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "NTU"; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                    Rectangle {
                        width: 120; height: 65; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "pH"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "7.35"; font.pixelSize: 18; font.bold: true; color: "#4CAF50" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: ""; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                }

                Row {
                    spacing: 16
                    Rectangle {
                        width: 120; height: 55; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "COD"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "85"; font.pixelSize: 16; font.bold: true; color: "#4A9EFF" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "mg/L"; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                    Rectangle {
                        width: 120; height: 55; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "NH₃-N"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "18.5"; font.pixelSize: 16; font.bold: true; color: "#4A9EFF" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "mg/L"; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                }
            }
        }

        // ── Right: Effluent water quality ──
        HyPanel {
            x: 330; y: 58
            width: 280; height: 190
            title: "出水水质"
            statusState: 0

            Column {
                x: 15; y: 38; spacing: 6

                // Quality compliance indicators
                Row {
                    spacing: 12
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a2e1a"
                        border.width: 1; border.color: "#2a5a3a"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "COD"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "18.5"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "≤50"; font.pixelSize: 8; color: "#81C784" }
                        }
                    }
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a2e1a"
                        border.width: 1; border.color: "#2a5a3a"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "NH₃-N"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "1.2"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "≤8"; font.pixelSize: 8; color: "#81C784" }
                        }
                    }
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a2e1a"
                        border.width: 1; border.color: "#2a5a3a"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "TP"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "0.32"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "≤0.5"; font.pixelSize: 8; color: "#81C784" }
                        }
                    }
                }

                Row {
                    spacing: 12
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "TN"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "8.5"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "≤15"; font.pixelSize: 8; color: "#616161" }
                        }
                    }
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "pH"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "7.35"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "6-9"; font.pixelSize: 8; color: "#81C784" }
                        }
                    }
                    Rectangle {
                        width: 78; height: 55; radius: 6
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "余氯"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "0.85"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "mg/L"; font.pixelSize: 8; color: "#616161" }
                        }
                    }
                }

                // Compliance badge
                Rectangle {
                    width: 250; height: 20; radius: 4
                    color: "#1a3a1a"
                    border.width: 1; border.color: "#2a5a3a"
                    Text {
                        anchors.centerIn: parent
                        text: "✓  出水达标 GB 18918-2002 一级A标准"
                        font.pixelSize: 9; color: "#4CAF50"
                    }
                }
            }
        }

        // ── Process overview flow ──
        HyPanel {
            x: 30; y: 258
            width: 580; height: 70
            title: "工艺流程概览"
            statusState: 0

            Row {
                x: 10; y: 35; spacing: 6

                // Process stage blocks with flow arrows
                Rectangle { width: 72; height: 24; radius: 4; color: "#2a5a3a"
                    Text { anchors.centerIn: parent; text: "进水"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "→"; font.pixelSize: 14; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }

                Rectangle { width: 72; height: 24; radius: 4; color: "#3a5a6a"
                    Text { anchors.centerIn: parent; text: "粗格栅"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "→"; font.pixelSize: 14; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }

                Rectangle { width: 72; height: 24; radius: 4; color: "#3a5a6a"
                    Text { anchors.centerIn: parent; text: "细格栅"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "→"; font.pixelSize: 14; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }

                Rectangle { width: 72; height: 24; radius: 4; color: "#5a4a3a"
                    Text { anchors.centerIn: parent; text: "生化池"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "→"; font.pixelSize: 14; color: "#FFA726"; anchors.verticalCenter: parent.verticalCenter }

                Rectangle { width: 72; height: 24; radius: 4; color: "#4a3a5a"
                    Text { anchors.centerIn: parent; text: "二沉池"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "→"; font.pixelSize: 14; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }

                Rectangle { width: 72; height: 24; radius: 4; color: "#2a5a3a"
                    Text { anchors.centerIn: parent; text: "出水"; font.pixelSize: 9; color: "#FFFFFF" } }
            }
        }

        // ── Pump and blower overview ──
        HyPanel {
            x: 30; y: 338
            width: 280; height: 120
            title: "水泵概览"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                // Pump 1
                Row {
                    spacing: 10
                    HyPump {
                        width: 70; height: 45
                        flowRate: 3500; dischargePressure: 0.45
                        isRunning: true; currentState: 0
                    }
                    Column {
                        spacing: 2; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "1# 提升泵"; font.pixelSize: 9; color: "#E0E0E0" }
                        Row { spacing: 6
                            Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                            Text { text: "运行"; font.pixelSize: 9; color: "#4CAF50" }
                            Text { text: "42.5 Hz"; font.pixelSize: 9; color: "#81C784" }
                        }
                    }
                }

                // Pump 2
                Row {
                    spacing: 10
                    HyPump {
                        width: 70; height: 45
                        flowRate: 0; dischargePressure: 0
                        isRunning: false; currentState: 1
                    }
                    Column {
                        spacing: 2; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "2# 提升泵"; font.pixelSize: 9; color: "#E0E0E0" }
                        Row { spacing: 6
                            Rectangle { width: 8; height: 8; radius: 4; color: "#FFC107" }
                            Text { text: "备用"; font.pixelSize: 9; color: "#FFC107" }
                        }
                    }
                }
            }
        }

        // ── Blower and aeration ──
        HyPanel {
            x: 330; y: 338
            width: 280; height: 120
            title: "曝气系统"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 8

                // DO reading
                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "溶解氧 DO"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "2.8"; font.pixelSize: 20; font.bold: true; color: "#4A9EFF" }
                        Text { text: "mg/L  (SP: 2.5)"; font.pixelSize: 9; color: "#616161" }
                    }
                    Column {
                        spacing: 2
                        Text { text: "鼓风机频率"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "48.5"; font.pixelSize: 20; font.bold: true; color: "#81C784" }
                        Text { text: "Hz  (运行中)"; font.pixelSize: 9; color: "#4CAF50" }
                    }
                }

                // Aeration status
                Row {
                    spacing: 16
                    Text { text: "风量:"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "185 m³/min"; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                    Text { text: "气水比:"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "6.2 : 1"; font.pixelSize: 9; color: "#FFA726"; font.bold: true }
                }
            }
        }

        // ── Bottom: trend ──
        HyTrend {
            x: 30; y: 468
            width: 330; height: 95
            title: "出水 COD 趋势"
            dataSeries: [
                {timestamp: "09:00", value: 16.2},
                {timestamp: "09:10", value: 17.5},
                {timestamp: "09:20", value: 18.0},
                {timestamp: "09:30", value: 17.2},
                {timestamp: "09:40", value: 18.5},
                {timestamp: "09:50", value: 17.8}
            ]
            currentState: 0
        }

        HyAlarmBar {
            x: 380; y: 468
            width: 230; height: 95
            alarms: [
                {level: "紧急", message: "进水 COD 突升 185mg/L", timestamp: "2026-05-30 09:30:00", isAcknowledged: false},
                {level: "重要", message: "好氧段 DO 偏低 1.2mg/L", timestamp: "2026-05-30 09:15:00", isAcknowledged: true},
                {level: "一般", message: "PAC加药泵流量偏差", timestamp: "2026-05-30 08:55:00", isAcknowledged: true}
            ]
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 1 — Process (Water treatment process flow)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 1
        anchors.fill: parent
        anchors.topMargin: 40

        // ── Process flow diagram ──
        HyPanel {
            x: 30; y: 8
            width: 580; height: 230
            title: "水处理工艺流程"
            statusState: 0

            // Flow diagram canvas
            Canvas {
                x: 15; y: 35
                width: 550; height: 180

                onPaint: {
                    var ctx = getContext("2d")
                    ctx.reset()

                    // Draw water flow path
                    ctx.strokeStyle = "#4A9EFF"
                    ctx.lineWidth = 3
                    ctx.beginPath()
                    ctx.moveTo(10, 90)
                    ctx.lineTo(530, 90)
                    ctx.stroke()

                    // Animated flow arrows (drawn as small triangles)
                    var arrowPositions = [60, 140, 220, 300, 380, 460]
                    ctx.fillStyle = "#4A9EFF"
                    for (var i = 0; i < arrowPositions.length; i++) {
                        ctx.beginPath()
                        ctx.moveTo(arrowPositions[i], 85)
                        ctx.lineTo(arrowPositions[i] + 8, 90)
                        ctx.lineTo(arrowPositions[i], 95)
                        ctx.closePath()
                        ctx.fill()
                    }
                }

                Timer {
                    interval: 2000; running: true; repeat: true
                    onTriggered: parent.requestPaint()
                }
            }

            // Process stage blocks
            // Inlet
            Rectangle {
                x: 18; y: 48; width: 70; height: 36; radius: 6
                color: "#2a5a3a"
                border.width: 1; border.color: "#4a9a5a"
                Text { anchors.centerIn: parent; text: "进水"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 28; y: 88; text: "3500 m³/h"; font.pixelSize: 8; color: "#4A9EFF" }
            Text { x: 28; y: 100; text: "浊度 25.8 NTU"; font.pixelSize: 8; color: "#FFA726" }

            // Coarse screen
            Rectangle {
                x: 108; y: 48; width: 70; height: 36; radius: 6
                color: "#3a5a6a"
                border.width: 1; border.color: "#5a8a9a"
                Text { anchors.centerIn: parent; text: "粗格栅"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 118; y: 88; text: "栅距 20mm"; font.pixelSize: 8; color: "#9E9E9E" }

            // Fine screen
            Rectangle {
                x: 198; y: 48; width: 70; height: 36; radius: 6
                color: "#3a5a6a"
                border.width: 1; border.color: "#5a8a9a"
                Text { anchors.centerIn: parent; text: "细格栅"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 208; y: 88; text: "栅距 5mm"; font.pixelSize: 8; color: "#9E9E9E" }

            // Biochemical tank (AAO)
            Rectangle {
                x: 288; y: 48; width: 90; height: 36; radius: 6
                color: "#5a4a3a"
                border.width: 1; border.color: "#8a7a5a"
                Text { anchors.centerIn: parent; text: "生化池 AAO"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 298; y: 88; text: "DO 2.8"; font.pixelSize: 8; color: "#4A9EFF" }
            Text { x: 298; y: 100; text: "MLSS 3500"; font.pixelSize: 8; color: "#FFA726" }

            // Sedimentation tank
            Rectangle {
                x: 398; y: 48; width: 70; height: 36; radius: 6
                color: "#4a3a5a"
                border.width: 1; border.color: "#7a5a8a"
                Text { anchors.centerIn: parent; text: "二沉池"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 408; y: 88; text: "出水浊度 3.5"; font.pixelSize: 8; color: "#81C784" }

            // Disinfection
            Rectangle {
                x: 488; y: 48; width: 60; height: 36; radius: 6
                color: "#2a5a3a"
                border.width: 1; border.color: "#4a9a5a"
                Text { anchors.centerIn: parent; text: "消毒"; font.pixelSize: 10; color: "#FFFFFF"; font.bold: true }
            }
            Text { x: 493; y: 88; text: "余氯 0.85"; font.pixelSize: 8; color: "#4CAF50" }

            // Sludge return line
            Rectangle {
                x: 330; y: 130; width: 130; height: 18; radius: 3
                color: "#3a2a1a"
                border.width: 1; border.color: "#6a4a3a"
                Text { anchors.centerIn: parent; text: "污泥回流  R=80%"; font.pixelSize: 8; color: "#CE93D8" }
            }

            // PAC dosing
            Rectangle {
                x: 330; y: 152; width: 130; height: 18; radius: 3
                color: "#2a3a1a"
                border.width: 1; border.color: "#5a6a3a"
                Text { anchors.centerIn: parent; text: "PAC 投加 800 L/h"; font.pixelSize: 8; color: "#81C784" }
            }
        }

        // ── Water quality parameters at key stages ──
        HyPanel {
            x: 30; y: 248
            width: 580; height: 110
            title: "关键水质参数"
            statusState: 0

            Column {
                x: 15; y: 35; spacing: 4

                // Header
                Row {
                    spacing: 30
                    Text { text: "参数"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "进水"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "生化池"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "出水"; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                    Text { text: "去除率"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                    Text { text: "标准"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                }
                Rectangle { width: 550; height: 1; color: "#2a3a55" }

                Row {
                    spacing: 30
                    Text { text: "COD"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "85 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "42 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "18.5 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "78%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤50"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
                Row {
                    spacing: 30
                    Text { text: "NH₃-N"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "18.5 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "3.2 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "1.2 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "93%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤8"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
                Row {
                    spacing: 30
                    Text { text: "TP"; font.pixelSize: 9; color: "#E0E0E0"; width: 60 }
                    Text { text: "4.2 mg/L"; font.pixelSize: 9; color: "#FF6B4A"; width: 70 }
                    Text { text: "0.8 mg/L"; font.pixelSize: 9; color: "#FFA726"; width: 70 }
                    Text { text: "0.32 mg/L"; font.pixelSize: 9; color: "#4CAF50"; width: 70 }
                    Text { text: "92%"; font.pixelSize: 9; color: "#81C784"; width: 60 }
                    Text { text: "≤0.5"; font.pixelSize: 9; color: "#616161"; width: 50 }
                }
            }
        }

        // ── Filtration status ──
        HyPanel {
            x: 30; y: 368
            width: 280; height: 100
            title: "滤池状态"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 4

                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "1"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #1 运行中"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "流量 420 m³/h"; font.pixelSize: 9; color: "#81C784" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#FFA726"
                        Text { anchors.centerIn: parent; text: "2"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #2 反冲洗"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "压差 0.18 MPa"; font.pixelSize: 9; color: "#FFA726" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#4A9EFF"
                        Text { anchors.centerIn: parent; text: "3"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #3 运行中"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "流量 380 m³/h"; font.pixelSize: 9; color: "#81C784" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 16; height: 16; radius: 3; color: "#616161"
                        Text { anchors.centerIn: parent; text: "4"; font.pixelSize: 8; color: "#FFFFFF"; font.bold: true } }
                    Text { text: "滤池 #4 备用"; font.pixelSize: 9; color: "#E0E0E0" }
                }
            }
        }

        // ── Dosing system status ──
        HyPanel {
            x: 330; y: 368
            width: 280; height: 100
            title: "加药系统"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 12
                    Column {
                        spacing: 2
                        Text { text: "PAC 聚合氯化铝"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "800 L/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                                Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                    Column {
                        spacing: 2
                        Text { text: "PAM 聚丙烯酰胺"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "350 L/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                                Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                }

                Row {
                    spacing: 12
                    Column {
                        spacing: 2
                        Text { text: "次氯酸钠"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "280 L/h"; font.pixelSize: 10; color: "#FFA726"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#FF9800"
                                Text { anchors.centerIn: parent; text: "PID"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                    Column {
                        spacing: 2
                        Text { text: "消泡剂"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 6
                            Text { text: "0 L/h"; font.pixelSize: 10; color: "#9E9E9E"; font.bold: true }
                            Rectangle { width: 30; height: 16; radius: 3; color: "#616161"
                                Text { anchors.centerIn: parent; text: "停止"; font.pixelSize: 8; color: "#FFFFFF" } }
                        }
                    }
                }
            }
        }

        // ── Bottom: DO trend ──
        HyTrend {
            x: 30; y: 475
            width: 580; height: 90
            title: "溶解氧 DO 趋势 (生化池好氧段)"
            dataSeries: [
                {timestamp: "09:00", value: 2.5},
                {timestamp: "09:10", value: 2.7},
                {timestamp: "09:20", value: 2.8},
                {timestamp: "09:30", value: 2.6},
                {timestamp: "09:40", value: 2.9},
                {timestamp: "09:50", value: 2.8}
            ]
            currentState: 0
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 2 — Detail (Equipment detail view)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 2
        anchors.fill: parent
        anchors.topMargin: 40

        // ── Clear well level ──
        HyPanel {
            x: 30; y: 8
            width: 290; height: 170
            title: "清水池液位"
            statusState: 0

            // Tank visualization
            HyTank {
                x: 15; y: 35
                width: 80; height: 120
                level: 28
                capacity: 8000
                temperature: 22
                pressure: 0.35
                inletFlow: 3500
                outletFlow: 3480
                tankType: 0
                currentState: 0
            }

            // Level data
            Column {
                x: 110; y: 40; spacing: 6

                Rectangle {
                    width: 155; height: 50; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "当前液位"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "4.2"; font.pixelSize: 20; font.bold: true; color: "#4A9EFF" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "m  (量程 15m)"; font.pixelSize: 9; color: "#616161" }
                    }
                }

                Row {
                    spacing: 8
                    Column {
                        spacing: 2
                        Text { text: "进水"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "3500 m³/h"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "出水"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "3480 m³/h"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                    }
                }
            }
        }

        // ── Blower detail ──
        HyPanel {
            x: 340; y: 8
            width: 270; height: 170
            title: "鼓风机参数"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 12
                    HyCompressor {
                        width: 80; height: 60
                        currentState: 0
                    }
                    Column {
                        spacing: 4; anchors.verticalCenter: parent.verticalCenter
                        Text { text: "1# 鼓风机 运行"; font.pixelSize: 9; color: "#E0E0E0" }
                        Text { text: "频率 48.5 Hz"; font.pixelSize: 10; color: "#81C784"; font.bold: true }
                        Text { text: "风量 185 m³/min"; font.pixelSize: 9; color: "#4A9EFF" }
                    }
                }

                Rectangle { width: 240; height: 1; color: "#2a3a55" }

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "电机电流"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "185 A"; font.pixelSize: 11; color: "#FFA726"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "出口压力"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "68.5 kPa"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                    }
                }

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "轴承温度"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "62 ℃"; font.pixelSize: 11; color: "#FFA726"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "累计运行"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "1,250 h"; font.pixelSize: 11; color: "#CE93D8"; font.bold: true }
                    }
                }

                // Standby blower
                Row {
                    spacing: 8
                    Text { text: "2# 鼓风机:"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 30; height: 16; radius: 3; color: "#FFC107"
                        Text { anchors.centerIn: parent; text: "备用"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
            }
        }

        // ── Biochemical tank detail ──
        HyPanel {
            x: 30; y: 188
            width: 290; height: 130
            title: "生化池参数"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "溶解氧 DO"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "2.8 mg/L"; font.pixelSize: 12; color: "#4A9EFF"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "MLSS"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "3500 mg/L"; font.pixelSize: 12; color: "#FFD43B"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "温度"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "22.5 ℃"; font.pixelSize: 12; color: "#FF6B4A"; font.bold: true }
                    }
                }

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "ORP 缺氧段"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "-85 mV"; font.pixelSize: 12; color: "#CE93D8"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "ORP 好氧段"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "+185 mV"; font.pixelSize: 12; color: "#81C784"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "污泥龄"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "12 d"; font.pixelSize: 12; color: "#4CAF50"; font.bold: true }
                    }
                }

                // Aeration grid
                Row {
                    spacing: 8
                    Text { text: "曝气状态:"; font.pixelSize: 9; color: "#9E9E9E" }
                    Repeater {
                        model: ["A区", "B区", "C区"]
                        delegate: Rectangle {
                            width: 36; height: 18; radius: 3
                            color: "#4CAF50"
                            Text { anchors.centerIn: parent; text: modelData; font.pixelSize: 8; color: "#FFFFFF" }
                        }
                    }
                    Rectangle { width: 36; height: 18; radius: 3; color: "#616161"
                        Text { anchors.centerIn: parent; text: "D区"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
            }
        }

        // ── Sedimentation and sludge ──
        HyPanel {
            x: 340; y: 188
            width: 270; height: 130
            title: "二沉池与污泥系统"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 6

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "出水浊度"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4
                            Text { text: "3.5"; font.pixelSize: 14; color: "#4CAF50"; font.bold: true }
                            Text { text: "NTU"; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                    Column {
                        spacing: 2
                        Text { text: "污泥回流比"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "80%"; font.pixelSize: 14; color: "#CE93D8"; font.bold: true }
                    }
                }

                Row {
                    spacing: 20
                    Column {
                        spacing: 2
                        Text { text: "回流污泥量"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "2800 m³/h"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                    }
                    Column {
                        spacing: 2
                        Text { text: "剩余污泥量"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "85 m³/h"; font.pixelSize: 11; color: "#FFA726"; font.bold: true }
                    }
                }

                // Scraper status
                Row {
                    spacing: 8
                    Text { text: "刮泥机:"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#FFFFFF" } }
                    Text { text: "转速 0.5 rpm"; font.pixelSize: 9; color: "#81C784" }
                }
            }
        }

        // ── Flow and pressure gauges ──
        HyPanel {
            x: 30; y: 328
            width: 290; height: 125
            title: "工艺仪表"
            statusState: 0

            Row {
                x: 10; y: 35; spacing: 10
                HyGauge {
                    width: 85; height: 75
                    value: 3500; label: "进水流量"; unit: "m³/h"
                    rangeMin: 0; rangeMax: 5000
                    alarmHigh: 4500; warnHigh: 4000; currentState: 0
                }
                HyGauge {
                    width: 85; height: 75
                    value: 7.35; label: "进水pH"; unit: ""
                    rangeMin: 0; rangeMax: 14
                    alarmHigh: 9; warnHigh: 8.5; currentState: 0
                }
                HyGauge {
                    width: 85; height: 75
                    value: 25.8; label: "进水浊度"; unit: "NTU"
                    rangeMin: 0; rangeMax: 100
                    alarmHigh: 60; warnHigh: 40; currentState: 0
                }
            }

            // Flow metrics
            Row {
                x: 10; y: 115; spacing: 20
                Text { text: "日累计: 82,500 m³"; font.pixelSize: 8; color: "#4A9EFF" }
                Text { text: "月累计: 1.85×10⁶ m³"; font.pixelSize: 8; color: "#81C784" }
            }
        }

        // ── Summary alarms ──
        HyPanel {
            x: 340; y: 328
            width: 270; height: 125
            title: "设备异常"
            statusState: 0

            Column {
                x: 10; y: 35; spacing: 5

                Row {
                    spacing: 8
                    Rectangle { width: 8; height: 8; radius: 4; color: "#F44336" }
                    Text { text: "进水 COD 突升 185mg/L"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "09:30"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 8; height: 8; radius: 4; color: "#FFA726" }
                    Text { text: "好氧段 DO 偏低 1.2mg/L"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "09:15"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 8; height: 8; radius: 4; color: "#FFA726" }
                    Text { text: "滤池 #2 压差偏高"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "08:45"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Row {
                    spacing: 8
                    Rectangle { width: 8; height: 8; radius: 4; color: "#4A9EFF" }
                    Text { text: "PAC 储罐液位 35%"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "08:20"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }
        }

        // ── Bottom alarm bar ──
        HyAlarmBar {
            x: 30; y: 460
            width: 580; height: 100
            alarms: [
                {level: "紧急", message: "进水 COD 突升 185mg/L", timestamp: "2026-05-30 09:30:00", isAcknowledged: false},
                {level: "重要", message: "好氧段 DO 偏低 1.2mg/L", timestamp: "2026-05-30 09:15:00", isAcknowledged: true},
                {level: "重要", message: "滤池 #2 压差偏高", timestamp: "2026-05-30 08:45:00", isAcknowledged: true},
                {level: "一般", message: "PAC 储罐液位偏低", timestamp: "2026-05-30 08:20:00", isAcknowledged: true}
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
                color: currentPage === index ? "#5a9a6a" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#7ab68a" : "#555555"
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
            text: "水处理场景就绪 | 总览"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    // Update status text on page change
    onCurrentPageChanged: {
        var pages = ["总览", "工艺流程", "设备详情"]
        statusText.text = "水处理场景就绪 | " + pages[currentPage]
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
