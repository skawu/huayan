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

/*!
    \qmltype TunnelDetailPage
    \brief Tunnel monitoring — Detail page (FAS, DTS, traffic, equipment detail).
    Page 2 of TunnelScene. Visibility is controlled by the parent TunnelScene.
*/
Item {
    anchors.fill: parent
    anchors.topMargin: 40

    // ── FAS Fire alarm system ──
    HyPanel {
        x: 30; y: 8
        width: 290; height: 175
        title: "FAS 火灾报警系统"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            // Overall status
            Row {
                spacing: 16
                Rectangle {
                    width: 120; height: 50; radius: 6
                    color: "#1a2e1a"
                    border.width: 1; border.color: "#2a5a3a"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: "系统状态"; font.pixelSize: 9; color: "#9E9E9E" }
                        Row {
                            spacing: 4; anchors.horizontalCenter: parent.horizontalCenter
                            Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                            Text { text: "正常 运行中"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                        }
                    }
                }
                Rectangle {
                    width: 120; height: 50; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: "探测器总数"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "64"; font.pixelSize: 16; color: "#4A9EFF"; font.bold: true }
                        Text { text: "正常 64 / 故障 0"; font.pixelSize: 8; color: "#616161" }
                    }
                }
            }

            // Detector types
            Row {
                spacing: 12
                Column {
                    spacing: 2
                    Text { text: "DTS 光纤"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 6; height: 6; radius: 3; color: "#4CAF50" }
                        Text { text: "正常"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "火焰探测"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 6; height: 6; radius: 3; color: "#4CAF50" }
                        Text { text: "正常"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "感温电缆"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 6; height: 6; radius: 3; color: "#4CAF50" }
                        Text { text: "正常"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "手报"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 6; height: 6; radius: 3; color: "#4CAF50" }
                        Text { text: "正常"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                    }
                }
            }

            // Last check time
            Text { text: "上次联动测试: 2026-05-28 14:30"; font.pixelSize: 8; color: "#616161" }
        }
    }

    // ── DTS temperature profile ──
    HyPanel {
        x: 340; y: 8
        width: 270; height: 175
        title: "DTS 光纤测温分布"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            // Temperature profile visualization
            Rectangle {
                width: 245; height: 60; radius: 4
                color: "#1a1a2e"
                border.width: 1; border.color: "#2a3a55"

                // Temperature bar graph
                Row {
                    x: 5; y: 5; spacing: 6
                    Repeater {
                        model: [
                            {zone: "入口", temp: 24},
                            {zone: "Z1", temp: 22},
                            {zone: "Z2", temp: 23},
                            {zone: "Z3", temp: 22},
                            {zone: "Z4", temp: 22},
                            {zone: "Z5", temp: 21},
                            {zone: "Z6", temp: 22},
                            {zone: "出口", temp: 25}
                        ]
                        delegate: Column {
                            spacing: 2
                            Rectangle {
                                width: 24; height: modelData.temp * 1.5; radius: 2
                                anchors.horizontalCenter: parent.horizontalCenter
                                color: modelData.temp > 24 ? "#FF6B4A" : "#4A9EFF"
                            }
                            Text { text: modelData.temp + "°"; font.pixelSize: 7; color: "#9E9E9E" }
                        }
                    }
                }
            }

            // Temperature stats
            Row {
                spacing: 20
                Column {
                    spacing: 2
                    Text { text: "最高温度"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "25.0 ℃"; font.pixelSize: 11; color: "#FF6B4A"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "平均温度"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "22.5 ℃"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "报警阈值"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "68 ℃"; font.pixelSize: 11; color: "#F44336"; font.bold: true }
                }
            }

            Text { text: "光纤通道: 2 | 测量间距: 3 m | 通道正常"; font.pixelSize: 8; color: "#616161" }
        }
    }

    // ── CO/VI detailed sensors ──
    HyPanel {
        x: 30; y: 193
        width: 290; height: 130
        title: "环境传感器详情"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 4

            // Header
            Row {
                spacing: 20
                Text { text: "点位"; font.pixelSize: 9; color: "#9E9E9E"; width: 40 }
                Text { text: "CO (ppm)"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                Text { text: "VI (×10⁻³)"; font.pixelSize: 9; color: "#9E9E9E"; width: 60 }
                Text { text: "风速"; font.pixelSize: 9; color: "#9E9E9E"; width: 50 }
                Text { text: "状态"; font.pixelSize: 9; color: "#9E9E9E"; width: 40 }
            }
            Rectangle { width: 260; height: 1; color: "#2a3a55" }

            Repeater {
                model: [
                    {pos: "#1 /150m", co: "12", vi: "8.2", wind: "6.5", ok: true},
                    {pos: "#2 /450m", co: "15", vi: "7.5", wind: "5.8", ok: true},
                    {pos: "#3 /750m", co: "18", vi: "6.8", wind: "5.2", ok: true},
                    {pos: "#4 /1050m", co: "14", vi: "7.8", wind: "6.0", ok: true},
                    {pos: "#5 /1350m", co: "22", vi: "6.5", wind: "5.5", ok: false}
                ]
                delegate: Row {
                    spacing: 20
                    Text { text: modelData.pos; font.pixelSize: 9; color: "#E0E0E0"; width: 40 }
                    Text { text: modelData.co; font.pixelSize: 9
                        color: parseInt(modelData.co) > 20 ? "#FF6B4A" : "#4CAF50"
                        width: 60
                    }
                    Text { text: modelData.vi; font.pixelSize: 9
                        color: parseFloat(modelData.vi) < 7.0 ? "#FFA726" : "#81C784"
                        width: 60
                    }
                    Text { text: modelData.wind; font.pixelSize: 9; color: "#4A9EFF"; width: 50 }
                    Rectangle {
                        width: 36; height: 16; radius: 3
                        color: modelData.ok ? "#4CAF50" : "#FFA726"
                        Text {
                            anchors.centerIn: parent
                            text: modelData.ok ? "正常" : "预警"
                            font.pixelSize: 8; color: "#FFFFFF"
                        }
                    }
                }
            }
        }
    }

    // ── VMS and traffic detail ──
    HyPanel {
        x: 340; y: 193
        width: 270; height: 130
        title: "VMS 与交通设备"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            // VMS display preview
            Rectangle {
                width: 245; height: 40; radius: 6
                color: "#1a1a1a"
                border.width: 1; border.color: "#FFD43B"

                Row {
                    anchors.centerIn: parent; spacing: 8
                    Text {
                        text: "前方隧道 保持车距"
                        font.pixelSize: 10; color: "#FFD43B"; font.bold: true
                        style: Text.Raised; styleColor: "#000000"
                    }
                }
            }

            Row {
                spacing: 20
                Column {
                    spacing: 2
                    Text { text: "入口 VMS"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "在线"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
                Column {
                    spacing: 2
                    Text { text: "出口 VMS"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "在线"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
                Column {
                    spacing: 2
                    Text { text: "洞内 VMS"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#FFC107"
                        Text { anchors.centerIn: parent; text: "待检"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
            }

            Row {
                spacing: 12
                Text { text: "车检器: 雷达 x4  线圈 x4  "; font.pixelSize: 8; color: "#616161" }
                Text { text: "通信: 正常"; font.pixelSize: 8; color: "#4CAF50" }
            }
        }
    }

    // ── CCTV camera status ──
    HyPanel {
        x: 30; y: 333
        width: 290; height: 120
        title: "CCTV 视频监控"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 4

            Row {
                spacing: 12
                Rectangle {
                    width: 85; height: 55; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: "洞内枪机"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "32"; font.pixelSize: 16; color: "#4A9EFF"; font.bold: true }
                        Text { text: "在线"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                Rectangle {
                    width: 85; height: 55; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: "洞口球机"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "8"; font.pixelSize: 16; color: "#4A9EFF"; font.bold: true }
                        Text { text: "在线"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                Rectangle {
                    width: 85; height: 55; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 2
                        Text { text: "设备间"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "6"; font.pixelSize: 16; color: "#FFA726"; font.bold: true }
                        Text { text: "5/6 在线"; font.pixelSize: 8; color: "#FFA726" }
                    }
                }
            }

            Row {
                spacing: 12
                Text { text: "NVR 状态:"; font.pixelSize: 9; color: "#9E9E9E" }
                Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                    Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 8; color: "#FFFFFF" } }
                Text { text: "存储: 15天  告警: 0"; font.pixelSize: 9; color: "#81C784" }
            }
        }
    }

    // ── Power supply status ──
    HyPanel {
        x: 340; y: 333
        width: 270; height: 120
        title: "供配电状态"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "进线一"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "10 kV  运行"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "进线二"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#FFC107" }
                        Text { text: "10 kV  备用"; font.pixelSize: 10; color: "#FFC107"; font.bold: true }
                    }
                }
            }

            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "UPS"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "在线  电池 85%"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "EPS"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "待命  电池 92%"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                    }
                }
            }

            Row {
                spacing: 12
                Text { text: "总负荷:"; font.pixelSize: 9; color: "#9E9E9E" }
                Text { text: "185 kW / 500 kVA"; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                Text { text: "功率因数:"; font.pixelSize: 9; color: "#9E9E9E" }
                Text { text: "0.92"; font.pixelSize: 9; color: "#FFD43B"; font.bold: true }
            }
        }
    }

    // ── Bottom trend and alarm ──
    HyTrend {
        x: 30; y: 463
        width: 330; height: 95
        title: "VI 能见度趋势"
        dataSeries: [
            {timestamp: "09:00", value: 7.0},
            {timestamp: "09:10", value: 7.5},
            {timestamp: "09:20", value: 8.2},
            {timestamp: "09:30", value: 7.8},
            {timestamp: "09:40", value: 8.5},
            {timestamp: "09:50", value: 8.2}
        ]
        currentState: 0
    }

    HyAlarmBar {
        x: 380; y: 463
        width: 230; height: 95
        alarms: [
            {level: "重要", message: "CO 偏高 #2 102ppm", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
            {level: "一般", message: "#5 CO 偏高 85ppm", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
            {level: "一般", message: "集水坑水位偏高 1.8m", timestamp: "2026-05-30 09:15:00", isAcknowledged: true}
        ]
    }
}
