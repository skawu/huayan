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
