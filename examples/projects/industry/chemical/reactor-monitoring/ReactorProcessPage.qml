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
