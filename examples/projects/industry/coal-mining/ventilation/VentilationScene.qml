pragma ComponentBehavior: Bound

/*!
    \qmltype VentilationScene
    \brief Coal mine ventilation monitoring overview scene (main fans, airflow, pressure).

    Multi-page prototype scene for coal mining ventilation system monitoring
    per MT/T 817-2007. Displays real-time data for main ventilation fans
    (FBCDZ series), auxiliary fans, air door status, air volume, wind speed,
    negative pressure, and fan vibration/temperature across overview,
    process, and detail pages.

    Pages: Overview (P0) → Process (P1) → Detail (P2)
    Data source: mock/data.json
*/

import QtQuick
import QtQuick.Controls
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("ventilation-scene.json")
    property int currentPage: 0

    /* ----- Data model ----- */

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

    /* ----- Appearance ----- */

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
    HySceneInstance { id: sceneInstance; onInstanceReady: { console.log("Instance ready") } }
    HySceneDataBinder { id: dataBinder }
    HySceneRenderer { id: sceneRenderer; onRenderComplete: { console.log("Render complete"); statusText.text = "通风监控场景渲染完成" } }

    /* ----- Page navigation ----- */

    // ── Page navigation ──
    Rectangle {
        id: navBar
        x: 30; y: 12
        width: 580; height: 32
        radius: 6
        color: "#1a1a2e"
        border.width: 1
        border.color: "#2a3a55"

        Row {
            anchors.centerIn: parent
            spacing: 4
            Repeater {
                model: ["总览", "工艺流程", "详情趋势"]
                delegate: Rectangle {
                    required property string modelData
                    required property int index
                    width: 120; height: 24; radius: 4
                    color: root.currentPage === index ? "#2196F3" : "transparent"
                    border.width: 1
                    border.color: root.currentPage === index ? "#2196F3" : "#3a4a65"
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        font.pixelSize: 11
                        color: root.currentPage === index ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: root.currentPage = index
                    }
                }
            }
        }
    }

    // ── Stacked pages ──
    StackLayout {
        id: pageStack
        anchors.top: navBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: statusBar.top
        anchors.topMargin: 8
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.bottomMargin: 4
        currentIndex: root.currentPage

        // ════════════════════════════════════════════
        // Page 0: 总览 (Overview)
        // ════════════════════════════════════════════
        Item {
            // ── Summary metric row ──
            Row {
                x: 0; y: 0; spacing: 8
                Repeater {
                    model: [
                        {label: "风机转速", value: "1480", unit: "rpm", color: "#00FF7F"},
                        {label: "风量", value: "4500", unit: "m³/min", color: "#2196F3"},
                        {label: "风压", value: "3200", unit: "Pa", color: "#4CAF50"},
                        {label: "回风 CH₄", value: "0.28", unit: "%", color: "#4CAF50"},
                        {label: "回风 CO", value: "12", unit: "ppm", color: "#FF9800"}
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        width: 108; height: 56; radius: 6
                        color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.value; font.pixelSize: 18; font.bold: true; color: modelData.color }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.unit; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                }
            }

            // ── Left: Main fan panel with gauge ──
            HyPanel {
                x: 0; y: 70; width: 240; height: 240
                title: "主通风机 FBCDZ"
                statusState: 0
                HyGauge {
                    x: 15; y: 35; width: 210; height: 130
                    value: 1480; label: "风机转速"; unit: "rpm"
                    rangeMin: 0; rangeMax: 2000
                    alarmHigh: 1800; warnHigh: 1650; currentState: 0
                }
                HyGauge {
                    x: 15; y: 175; width: 210; height: 55
                    value: 3200; label: "风压"; unit: "Pa"
                    rangeMin: 0; rangeMax: 5000
                    alarmHigh: 4500; warnHigh: 4000; currentState: 0
                }
            }

            // ── Left bottom: Fan motor ──
            HyMotor {
                x: 0; y: 320; width: 240; height: 80
                current: 185; temperature: 68.5; rpm: 1480; power: 520
                isRunning: true; currentState: 0
            }

            // ── Right: Airflow & gas data ──
            HyPanel {
                x: 255; y: 70; width: 325; height: 190
                title: "风量与瓦斯监测"
                statusState: 0
                Column {
                    x: 10; y: 35; spacing: 8
                    Row { spacing: 12
                        Rectangle { width: 145; height: 55; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 3
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "工作面风量"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "1850"; font.pixelSize: 18; font.bold: true; color: "#00FF7F" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "m³/min"; font.pixelSize: 9; color: "#616161" }
                            }
                        }
                        Rectangle { width: 145; height: 55; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 3
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "掘进面风量"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "650"; font.pixelSize: 18; font.bold: true; color: "#2196F3" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "m³/min"; font.pixelSize: 9; color: "#616161" }
                            }
                        }
                    }
                    Row { spacing: 12
                        Rectangle { width: 98; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "CH₄"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "0.28%"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            }
                        }
                        Rectangle { width: 98; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "风速"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "8.2 m/s"; font.pixelSize: 14; font.bold: true; color: "#00FF7F" }
                            }
                        }
                        Rectangle { width: 98; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "CO"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "12 ppm"; font.pixelSize: 14; font.bold: true; color: "#FF9800" }
                            }
                        }
                    }
                }
            }

            // ── Right middle: Local fan & air door ──
            HyPanel {
                x: 255; y: 275; width: 325; height: 125
                title: "局扇与风门状态"
                statusState: 0

                HyFan {
                    x: 10; y: 30; width: 65; height: 65
                    speed: 2950; isRunning: true; temperature: 52; currentState: 0
                }
                Text { x: 80; y: 35; text: "局扇 运行中"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                Text { x: 80; y: 52; text: "转速 2950 rpm"; font.pixelSize: 9; color: "#9E9E9E" }
                Text { x: 80; y: 68; text: "风量 380 m³/min"; font.pixelSize: 9; color: "#00FF7F" }

                Column {
                    x: 170; y: 30; spacing: 6
                    Row { spacing: 8
                        Text { text: "1# 风门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle { width: 40; height: 18; radius: 4; color: "#4CAF50"
                            Text { anchors.centerIn: parent; text: "开启"; font.pixelSize: 9; color: "#FFFFFF" }
                        }
                    }
                    Row { spacing: 8
                        Text { text: "2# 风门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle { width: 40; height: 18; radius: 4; color: "#4CAF50"
                            Text { anchors.centerIn: parent; text: "开启"; font.pixelSize: 9; color: "#FFFFFF" }
                        }
                    }
                    Row { spacing: 8
                        Text { text: "防爆门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle { width: 40; height: 18; radius: 4; color: "#4CAF50"
                            Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 9; color: "#FFFFFF" }
                        }
                    }
                }
            }

            // ── Bottom: Fan vibration summary ──
            Row {
                x: 0; y: 415; spacing: 8
                Rectangle { width: 290; height: 36; radius: 6; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Row { anchors.centerIn: parent; spacing: 16
                        Column { spacing: 2
                            Text { text: "轴承温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "68.5 °C"; font.pixelSize: 12; font.bold: true; color: "#00FF7F" }
                        }
                        Column { spacing: 2
                            Text { text: "振动"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "3.2 mm/s"; font.pixelSize: 12; font.bold: true; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "电机电流"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "185 A"; font.pixelSize: 12; font.bold: true; color: "#2196F3" }
                        }
                    }
                }
                Rectangle { width: 282; height: 36; radius: 6; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Row { anchors.centerIn: parent; spacing: 12
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "风电瓦斯闭锁: 正常"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                        Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                        Text { text: "累计运行: 12560h"; font.pixelSize: 10; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                    }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 1: 工艺流程 (Process Flow)
        // ════════════════════════════════════════════
        Item {
            // ── Ventilation system diagram ──
            HyPanel {
                x: 0; y: 0; width: 580; height: 220
                title: "通风系统流程"
                statusState: 0

                // Airflow schematic nodes
                Column {
                    x: 20; y: 30; spacing: 6
                    Repeater {
                        model: [
                            {zone: "主通风机 → 进风井", flow: "4200", press: "3200", state: 0},
                            {zone: "进风大巷", flow: "4200", press: "2800", state: 0},
                            {zone: "采煤工作面", flow: "1850", press: "2200", state: 0},
                            {zone: "掘进工作面", flow: "650", press: "2000", state: 0},
                            {zone: "回风大巷 → 回风井", flow: "4500", press: "1800", state: 0},
                            {zone: "主通风机排出", flow: "4500", press: "0", state: 0}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 540; height: 24; radius: 3
                            color: index % 2 === 0 ? "#0d1d2b" : "#1a1a2e"
                            border.width: 1; border.color: "#2a3a55"
                            Row {
                                anchors.fill: parent; anchors.margins: 4; spacing: 8
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: index < 2 ? "#2196F3" : index < 4 ? "#4CAF50" : "#FF9800" }
                                Text { text: modelData.zone; font.pixelSize: 9; color: "#E0E0E0"; width: 200; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "风量 " + modelData.flow + " m³/min"; font.pixelSize: 9; color: "#00FF7F"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "风压 " + modelData.press + " Pa"; font.pixelSize: 9; color: "#2196F3"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Equipment status ──
            Row {
                x: 0; y: 235; spacing: 8
                HyPanel { width: 285; height: 135; title: "1# 主通风机"; statusState: 0
                    Column { x: 10; y: 32; spacing: 4
                        Repeater {
                            model: [
                                {label: "转速", value: "1480 rpm", color: "#00FF7F"},
                                {label: "振动", value: "3.2 mm/s", color: "#4CAF50"},
                                {label: "轴承温度", value: "68.5 °C", color: "#00FF7F"},
                                {label: "电机电流", value: "185 A", color: "#2196F3"},
                                {label: "运行状态", value: "运行中", color: "#4CAF50"}
                            ]
                            delegate: Row {
                                required property var modelData
                                spacing: 8
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
                HyPanel { width: 285; height: 135; title: "2# 主通风机 (备用)"; statusState: 0
                    Column { x: 10; y: 32; spacing: 4
                        Repeater {
                            model: [
                                {label: "转速", value: "0 rpm", color: "#9E9E9E"},
                                {label: "振动", value: "0 mm/s", color: "#9E9E9E"},
                                {label: "轴承温度", value: "25.0 °C", color: "#9E9E9E"},
                                {label: "电机电流", value: "0 A", color: "#9E9E9E"},
                                {label: "运行状态", value: "备用", color: "#FFC107"}
                            ]
                            delegate: Row {
                                required property var modelData
                                spacing: 8
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; width: 70 }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Bottom: Environmental data ──
            Row {
                x: 0; y: 380; spacing: 8
                Rectangle { width: 285; height: 65; radius: 6; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Column { anchors.centerIn: parent; spacing: 4
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "进风口温度"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "18.5 °C / 出风口 22.3 °C"; font.pixelSize: 14; font.bold: true; color: "#2196F3" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "环境湿度 75% RH"; font.pixelSize: 9; color: "#616161" }
                    }
                }
                Rectangle { width: 285; height: 65; radius: 6; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Column { anchors.centerIn: parent; spacing: 4
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "累计运行"; font.pixelSize: 9; color: "#9E9E9E" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "12560 小时"; font.pixelSize: 14; font.bold: true; color: "#00FF7F" }
                        Text { anchors.horizontalCenter: parent.horizontalCenter; text: "启动次数 342 次"; font.pixelSize: 9; color: "#616161" }
                    }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 2: 详情趋势 (Detail & Trend)
        // ════════════════════════════════════════════
        Item {
            // ── Left: Wind volume trend ──
            HyTrend {
                x: 0; y: 0; width: 280; height: 200
                title: "风量趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 4400}, {timestamp: "08:05", value: 4450},
                    {timestamp: "08:10", value: 4500}, {timestamp: "08:15", value: 4480},
                    {timestamp: "08:20", value: 4520}, {timestamp: "08:25", value: 4500}
                ]
                thresholdLines: [
                    {value: 3500, color: "#FFC107", label: "低风量预警"}
                ]
                currentState: 0
            }

            // ── Right: Vibration trend ──
            HyTrend {
                x: 295; y: 0; width: 285; height: 200
                title: "风机振动趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 2.8}, {timestamp: "08:05", value: 3.0},
                    {timestamp: "08:10", value: 3.2}, {timestamp: "08:15", value: 3.1},
                    {timestamp: "08:20", value: 3.3}, {timestamp: "08:25", value: 3.2}
                ]
                thresholdLines: [
                    {value: 7.0, color: "#F44336", label: "报警线 7.0mm/s"}
                ]
                currentState: 0
            }

            // ── Bottom: Alarm list ──
            HyAlarmBar {
                x: 0; y: 210; width: 580; height: 230
                alarms: [
                    {level: "紧急", message: "回风巷瓦斯浓度 0.65% 超限", timestamp: "2026-05-30 08:15:00", isAcknowledged: false},
                    {level: "重要", message: "主通风机轴承温度 92°C 超限", timestamp: "2026-05-30 08:10:00", isAcknowledged: true},
                    {level: "重要", message: "风量下降至 2800 m³/min", timestamp: "2026-05-30 07:55:00", isAcknowledged: true},
                    {level: "一般", message: "振动偏大 8.5 mm/s", timestamp: "2026-05-30 07:30:00", isAcknowledged: true},
                    {level: "一般", message: "风门状态异常", timestamp: "2026-05-30 07:00:00", isAcknowledged: true}
                ]
            }
        }
    }

    /* ----- Status bar ----- */

    // ── Status bar ──
    Rectangle {
        id: statusBar
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "通风监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
