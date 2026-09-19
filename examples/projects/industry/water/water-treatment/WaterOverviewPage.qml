pragma ComponentBehavior: Bound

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
