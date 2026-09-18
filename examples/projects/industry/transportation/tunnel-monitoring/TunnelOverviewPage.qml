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
    \qmltype TunnelOverviewPage
    \brief Tunnel monitoring — Overview page (cross-section + environment).
    Page 0 of TunnelScene. Visibility is controlled by the parent TunnelScene.
*/
Item {
    anchors.fill: parent
    anchors.topMargin: 40

    // Summary strip
    HySummaryStrip {
        x: 30; y: 8
        width: 580; height: 40
        metrics: [
            {label: "CO浓度", value: "12.5", unit: "ppm", state: 0},
            {label: "VI能见度", value: "8.2", unit: "×10⁻³/m", state: 0},
            {label: "风速", value: "6.5", unit: "m/s", state: 0},
            {label: "车流量", value: "520", unit: "veh/h", state: 0},
            {label: "洞外亮度", value: "3200", unit: "cd/m²", state: 0}
        ]
    }

    // ── Tunnel cross-section diagram ──
    HyPanel {
        x: 30; y: 58
        width: 580; height: 150
        title: "隧道纵向剖面 — XX隧道 (3,200 m)"
        statusState: 0

        // Tunnel cross-section visualization
        Rectangle {
            x: 12; y: 35
            width: 555; height: 100; radius: 4
            color: "#1a1a2e"
            border.width: 1; border.color: "#2a3a55"

            // Tunnel arch
            Rectangle {
                x: 0; y: 0
                width: parent.width; height: 60
                radius: 30
                color: "#2a2a3a"
                border.width: 1; border.color: "#3a4a5a"
            }

            // Road surface
            Rectangle {
                x: 0; y: 60
                width: parent.width; height: 40
                color: "#3a3a2a"
            }
            Rectangle {
                x: 0; y: 78
                width: parent.width; height: 2
                color: "#FFD43B"
                opacity: 0.5
            }

            // Lane indicators
            Row {
                x: 60; y: 35; spacing: 40
                Repeater {
                    model: ["←", "←", "←"]
                    delegate: Text {
                        text: modelData; font.pixelSize: 14; color: "#4CAF50"
                        font.bold: true
                    }
                }
            }

            // Fan icons along tunnel
            Row {
                x: 20; y: 5; spacing: 50
                Repeater {
                    model: 10
                    delegate: Item {
                        width: 20; height: 20
                        Rectangle {
                            anchors.centerIn: parent
                            width: 16; height: 16; radius: 8
                            color: index % 3 === 0 ? "#4CAF50" : "#616161"
                            Text {
                                anchors.centerIn: parent
                                text: "◈"; font.pixelSize: 10; color: "#FFFFFF"
                            }
                        }
                    }
                }
            }

            // CO/VI monitoring points
            Row {
                x: 30; y: 62; spacing: 80
                Repeater {
                    model: [
                        {co: "12", vi: "8.2"},
                        {co: "15", vi: "7.5"},
                        {co: "18", vi: "6.8"},
                        {co: "14", vi: "7.8"},
                        {co: "10", vi: "8.5"}
                    ]
                    delegate: Column {
                        spacing: 1
                        Text { text: "CO " + modelData.co; font.pixelSize: 7; color: "#4CAF50" }
                        Text { text: "VI " + modelData.vi; font.pixelSize: 7; color: "#FFA726" }
                    }
                }
            }

            // Entry and exit labels
            Text {
                x: 5; y: 42; text: "入口"; font.pixelSize: 8; color: "#9E9E9E"
            }
            Text {
                x: parent.width - 25; y: 42; text: "出口"; font.pixelSize: 8; color: "#9E9E9E"
            }
        }
    }

    // ── Environment panel ──
    HyPanel {
        x: 30; y: 218
        width: 280; height: 115
        title: "环境监测"
        statusState: 0

        Column {
            x: 15; y: 35; spacing: 6

            Row {
                spacing: 12
                // CO
                Rectangle {
                    width: 120; height: 60; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 3
                        Text { text: "CO"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "12.5"; font.pixelSize: 18; font.bold: true; color: "#4CAF50" }
                        Text { text: "ppm"; font.pixelSize: 9; color: "#616161" }
                    }
                }
                // VI
                Rectangle {
                    width: 120; height: 60; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 3
                        Text { text: "VI能见度"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "8.2"; font.pixelSize: 18; font.bold: true; color: "#FFA726" }
                        Text { text: "×10⁻³/m"; font.pixelSize: 9; color: "#616161" }
                    }
                }
            }

            Row {
                spacing: 12
                Column {
                    spacing: 2
                    Text { text: "NO₂"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "0.35 ppm"; font.pixelSize: 11; color: "#CE93D8"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "风速"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "6.5 m/s"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "温度"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "22.5 ℃"; font.pixelSize: 11; color: "#FF6B4A"; font.bold: true }
                }
            }
        }
    }

    // ── Traffic overview ──
    HyPanel {
        x: 330; y: 218
        width: 280; height: 115
        title: "交通状态"
        statusState: 0

        Column {
            x: 15; y: 35; spacing: 6

            Row {
                spacing: 12
                Rectangle {
                    width: 120; height: 60; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 3
                        Text { text: "车流量"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "520"; font.pixelSize: 18; font.bold: true; color: "#4A9EFF" }
                        Text { text: "veh/h"; font.pixelSize: 9; color: "#616161" }
                    }
                }
                Rectangle {
                    width: 120; height: 60; radius: 6
                    color: "#1a1a2e"
                    border.width: 1; border.color: "#2a3a55"
                    Column {
                        anchors.centerIn: parent; spacing: 3
                        Text { text: "平均车速"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { text: "78"; font.pixelSize: 18; font.bold: true; color: "#4CAF50" }
                        Text { text: "km/h"; font.pixelSize: 9; color: "#616161" }
                    }
                }
            }

            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "车道占有率"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "18%"; font.pixelSize: 11; color: "#81C784"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "限速标志"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "80 km/h"; font.pixelSize: 11; color: "#FFD43B"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "VMS状态"; font.pixelSize: 9; color: "#9E9E9E" }
                    Rectangle { width: 30; height: 16; radius: 3; color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 8; color: "#FFFFFF" } }
                }
            }
        }
    }

    // ── Fan group summary ──
    HyPanel {
        x: 30; y: 343
        width: 280; height: 115
        title: "通风系统"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            Row {
                spacing: 12
                Text { text: "模式:"; font.pixelSize: 9; color: "#9E9E9E" }
                Rectangle { width: 40; height: 18; radius: 3; color: "#4CAF50"
                    Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 8; color: "#FFFFFF" } }
                Text { text: "运行 1/8台"; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                Text { text: "故障 0台"; font.pixelSize: 9; color: "#4CAF50" }
            }

            Row {
                spacing: 6
                Text { text: "风机组:"; font.pixelSize: 9; color: "#9E9E9E" }
                Repeater {
                    model: [
                        {label: "G1", state: 0},
                        {label: "G2", state: 0},
                        {label: "G3", state: 1},
                        {label: "G4", state: 1},
                        {label: "G5", state: 0},
                        {label: "G6", state: 0},
                        {label: "G7", state: 1},
                        {label: "G8", state: 1}
                    ]
                    delegate: Rectangle {
                        width: 18; height: 18; radius: 3
                        color: modelData.state === 0 ? "#4CAF50" : "#616161"
                        border.width: modelData.state === 0 ? 0 : 1
                        border.color: "#555555"
                        Text {
                            anchors.centerIn: parent
                            text: modelData.label; font.pixelSize: 7; color: "#FFFFFF"
                            font.bold: modelData.state === 0
                        }
                    }
                }
            }

            Row {
                spacing: 16
                Column {
                    spacing: 2
                    Text { text: "CO阈值"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "70 / 150 ppm"; font.pixelSize: 9; color: "#FFA726" }
                }
                Column {
                    spacing: 2
                    Text { text: "VI阈值"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "6.0 / 9.0"; font.pixelSize: 9; color: "#FFA726" }
                }
            }
        }
    }

    // ── FAS and drainage overview ──
    HyPanel {
        x: 330; y: 343
        width: 280; height: 115
        title: "消防与排水"
        statusState: 0

        Column {
            x: 10; y: 35; spacing: 6

            // FAS status
            Row {
                spacing: 12
                Column {
                    spacing: 2
                    Text { text: "火灾报警"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row {
                        spacing: 6
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "正常"; font.pixelSize: 11; color: "#4CAF50"; font.bold: true }
                    }
                }
                Column {
                    spacing: 2
                    Text { text: "DTS 光纤测温"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "22.5℃ max"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "手动报警"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row {
                        spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "0"; font.pixelSize: 11; color: "#4CAF50"; font.bold: true }
                    }
                }
            }

            Rectangle { width: 250; height: 1; color: "#2a3a55" }

            // Drainage
            Row {
                spacing: 20
                Column {
                    spacing: 2
                    Text { text: "消防水池"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "3.2 m"; font.pixelSize: 11; color: "#4A9EFF"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "集水坑"; font.pixelSize: 9; color: "#9E9E9E" }
                    Text { text: "1.2 m"; font.pixelSize: 11; color: "#81C784"; font.bold: true }
                }
                Column {
                    spacing: 2
                    Text { text: "排水泵"; font.pixelSize: 9; color: "#9E9E9E" }
                    Row { spacing: 4
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "自动"; font.pixelSize: 11; color: "#4CAF50"; font.bold: true }
                    }
                }
            }
        }
    }

    // ── Bottom: CO trend ──
    HyTrend {
        x: 30; y: 468
        width: 330; height: 95
        title: "CO 浓度趋势"
        dataSeries: [
            {timestamp: "09:00", value: 8.5},
            {timestamp: "09:10", value: 10.2},
            {timestamp: "09:20", value: 12.5},
            {timestamp: "09:30", value: 11.8},
            {timestamp: "09:40", value: 14.2},
            {timestamp: "09:50", value: 12.5}
        ]
        currentState: 0
    }

    HyAlarmBar {
        x: 380; y: 468
        width: 230; height: 95
        alarms: [
            {level: "重要", message: "CO 偏高 #2 102ppm", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
            {level: "一般", message: "CO偏高 #5 85ppm", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
            {level: "一般", message: "集水坑水位偏高 1.8m", timestamp: "2026-05-30 09:15:00", isAcknowledged: true}
        ]
    }
}
