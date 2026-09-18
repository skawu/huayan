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
