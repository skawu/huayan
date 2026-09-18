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
    \qmltype TunnelSubsystemsPage
    \brief Tunnel monitoring — Subsystems page (fan groups, lighting, traffic, drainage).
    Page 1 of TunnelScene. Visibility is controlled by the parent TunnelScene.
*/
Item {
    anchors.fill: parent
    anchors.topMargin: 40

    // ── Fan group control ──
    HyPanel {
        x: 30; y: 8
        width: 580; height: 150
        title: "射流风机分组控制"
        statusState: 0

        // Zone diagram
        Rectangle {
            x: 12; y: 35
            width: 555; height: 100; radius: 4
            color: "#1a1a2e"
            border.width: 1; border.color: "#2a3a55"

            // Zone blocks
            Row {
                x: 5; y: 10; spacing: 8
                Repeater {
                    model: [
                        {zone: "Z1", fans: "1-2", run: 1, total: 2, state: 0},
                        {zone: "Z2", fans: "3-4", run: 0, total: 2, state: 1},
                        {zone: "Z3", fans: "5-6", run: 1, total: 2, state: 0},
                        {zone: "Z4", fans: "7-8", run: 0, total: 2, state: 1},
                        {zone: "Z5", fans: "9-10", run: 1, total: 2, state: 0},
                        {zone: "Z6", fans: "11-12", run: 1, total: 2, state: 0},
                        {zone: "Z7", fans: "13-14", run: 0, total: 2, state: 1},
                        {zone: "Z8", fans: "15-16", run: 0, total: 2, state: 1}
                    ]
                    delegate: Rectangle {
                        width: 62; height: 42; radius: 4
                        color: modelData.state === 0 ? "#1a3a1a" : "#1a1a2e"
                        border.width: 1
                        border.color: modelData.state === 0 ? "#4a9a5a" : "#2a3a55"

                        Column {
                            anchors.centerIn: parent; spacing: 2
                            Text { anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.zone; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.run + "/" + modelData.total; font.pixelSize: 10
                                color: modelData.state === 0 ? "#4CAF50" : "#616161"; font.bold: true }
                        }

                        MouseArea {
                            anchors.fill: parent
                            onClicked: { /* Toggle zone control */ }
                        }
                    }
                }
            }

            // Control buttons
            Row {
                x: 5; y: 58; spacing: 8
                Rectangle { width: 50; height: 22; radius: 4; color: "#2a5a3a"
                    Text { anchors.centerIn: parent; text: "全启"; font.pixelSize: 9; color: "#FFFFFF" } }
                Rectangle { width: 50; height: 22; radius: 4; color: "#3a3a1a"
                    Text { anchors.centerIn: parent; text: "分组"; font.pixelSize: 9; color: "#FFFFFF" } }
                Rectangle { width: 50; height: 22; radius: 4; color: "#5a1a1a"
                    Text { anchors.centerIn: parent; text: "排烟"; font.pixelSize: 9; color: "#FFFFFF" } }
                Text { text: "|"; font.pixelSize: 14; color: "#2a3a55"; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "模式: 正常通风"; font.pixelSize: 9; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter; font.bold: true }
                Text { text: "CO: 12.5ppm"; font.pixelSize: 9; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
            }

            // Speed indicators for active fans
            Row {
                x: 5; y: 82; spacing: 8
                Text { text: "运行风机:"; font.pixelSize: 8; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                Text { text: "#1 48Hz  #2 45Hz  #5 50Hz  #6 47Hz  #9 46Hz  #10 44Hz"; font.pixelSize: 8; color: "#81C784" }
            }
        }
    }

    // ── Lighting zone control ──
    HyPanel {
        x: 30; y: 168
        width: 580; height: 125
        title: "照明分段控制"
        statusState: 0

        Column {
            x: 12; y: 35; spacing: 6

            // Lighting zones
            Row {
                spacing: 8
                Repeater {
                    model: [
                        {zone: "入口段", pct: 100, color: "#4A9EFF"},
                        {zone: "过渡段Ⅰ", pct: 60, color: "#4CAF50"},
                        {zone: "过渡段Ⅱ", pct: 40, color: "#81C784"},
                        {zone: "基本段", pct: 30, color: "#FFA726"},
                        {zone: "出口段", pct: 80, color: "#FF6B4A"}
                    ]
                    delegate: Rectangle {
                        width: 100; height: 50; radius: 4
                        color: "#1a1a2e"
                        border.width: 1; border.color: "#2a3a55"

                        Column {
                            anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.zone; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.pct + "%"; font.pixelSize: 14
                                color: modelData.color; font.bold: true }
                        }
                    }
                }
            }

            Row {
                spacing: 16
                Text { text: "模式:"; font.pixelSize: 9; color: "#9E9E9E" }
                Rectangle { width: 40; height: 18; radius: 3; color: "#4CAF50"
                    Text { anchors.centerIn: parent; text: "白天"; font.pixelSize: 8; color: "#FFFFFF" } }
                Text { text: "洞外亮度 3200 cd/m²"; font.pixelSize: 9; color: "#FFD43B" }
                Text { text: "|"; font.pixelSize: 14; color: "#2a3a55" }
                Text { text: "功率: 42.5 kW"; font.pixelSize: 9; color: "#81C784" }
                Text { text: "节能率: 35%"; font.pixelSize: 9; color: "#4CAF50" }
            }

            // DALI dimming bars
            Row {
                spacing: 8
                Repeater {
                    model: [100, 60, 40, 30, 80]
                    delegate: Rectangle {
                        width: 100; height: 10; radius: 3
                        color: "#1a1a2e"
                        Rectangle {
                            width: parent.width * modelData / 100; height: parent.height; radius: 3
                            color: "#4A9EFF"
                        }
                    }
                }
            }
        }
    }

    // ── Traffic signals ──
    HyPanel {
        x: 30; y: 303
        width: 280; height: 160
        title: "交通信号与车道控制"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 8

            // Lane indicator matrix
            Row {
                spacing: 20
                Repeater {
                    model: [
                        {lane: "车道1", state: "●"},
                        {lane: "车道2", state: "●"},
                        {lane: "车道3", state: "●"}
                    ]
                    delegate: Column {
                        spacing: 3
                        Text { text: modelData.lane; font.pixelSize: 9; color: "#9E9E9E" }
                        Rectangle {
                            width: 50; height: 30; radius: 4
                            color: "#1a3a1a"
                            border.width: 2; border.color: "#4CAF50"
                            Text {
                                anchors.centerIn: parent
                                text: modelData.state; font.pixelSize: 16; color: "#4CAF50"
                            }
                        }
                    }
                }
            }

            Rectangle { width: 250; height: 1; color: "#2a3a55" }

            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "VMS可变情报板"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "请保持车距"; font.pixelSize: 11; color: "#FFD43B"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "限速标志"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "80 km/h"; font.pixelSize: 11; color: "#FF6B4A"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "超高检测"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "正常"; font.pixelSize: 11; color: "#4CAF50"; font.bold: true }
                }
            }
        }
    }

    // ── Drainage pump system ──
    HyPanel {
        x: 330; y: 303
        width: 280; height: 160
        title: "排水与消防泵站"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            Row {
                spacing: 16
                // Drain pump status
                Column {
                    spacing: 4
                    Text { text: "1# 排水泵"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "自动 运行"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                        Text { text: "280 m³/h"; font.pixelSize: 9; color: "#81C784" }
                    }
                }
                Column {
                    spacing: 4
                    Text { text: "2# 排水泵"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#FFC107" }
                        Text { text: "自动 备用"; font.pixelSize: 9; color: "#FFC107"; font.bold: true }
                    }
                }
            }

            Rectangle { width: 250; height: 1; color: "#2a3a55" }

            // Fire pump
            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "消防泵"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "待命"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "出口压力"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "0.85 MPa"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "消防水池"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "3.2 m"; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                }
            }

            // Water level bar for sump
            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "集水坑水位"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "1.2 m"; font.pixelSize: 11; color: "#81C784"; font.bold: true }
                }
                Rectangle {
                    width: 160; height: 14; radius: 4
                    color: "#1a1a2e"
                    Rectangle {
                        width: parent.width * 0.24; height: parent.height; radius: 4
                        color: "#4A9EFF"
                    }
                    // Threshold markers
                    Rectangle { x: parent.width * 0.30; width: 1; height: parent.height; color: "#FFC107" }
                    Rectangle { x: parent.width * 0.50; width: 1; height: parent.height; color: "#F44336" }
                }
            }
        }
    }

    // ── Bottom: combined alarm bar ──
    HyAlarmBar {
        x: 30; y: 470
        width: 580; height: 95
        alarms: [
            {level: "重要", message: "CO 偏高 #2 102ppm", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
            {level: "一般", message: "CO偏高 #5 85ppm", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
            {level: "一般", message: "集水坑水位偏高 1.8m", timestamp: "2026-05-30 09:15:00", isAcknowledged: true},
            {level: "一般", message: "VI能见度偏低 7.2", timestamp: "2026-05-30 08:50:00", isAcknowledged: true}
        ]
    }
}
