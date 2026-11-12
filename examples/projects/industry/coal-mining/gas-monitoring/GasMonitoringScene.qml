pragma ComponentBehavior: Bound

/*!
    \qmltype GasMonitoringScene
    \brief Coal mine gas safety monitoring overview scene (CH4, CO, wind speed).

    Multi-page prototype scene for coal mining gas safety monitoring per
    AQ 1029-2019. Displays real-time sensor data for CH4 concentration
    (4 sensors), CO, wind speed, temperature, negative pressure, and
    feed/interlock status across overview, process, and detail pages.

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

    readonly property string sceneJsonPath: Qt.resolvedUrl("gas-monitoring-scene.json")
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
    HySceneRenderer { id: sceneRenderer; onRenderComplete: { console.log("Render complete"); statusText.text = "瓦斯监控场景渲染完成" } }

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
                        {label: "采面瓦斯", value: "0.35", unit: "%", color: "#4CAF50"},
                        {label: "掘进瓦斯", value: "0.28", unit: "%", color: "#4CAF50"},
                        {label: "回风瓦斯", value: "0.52", unit: "%", color: "#FFC107"},
                        {label: "CO浓度", value: "8.0", unit: "ppm", color: "#00FF7F"},
                        {label: "矿井负压", value: "180", unit: "Pa", color: "#2196F3"}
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

            // ── Left: Gas sensor panels ──
            Column {
                x: 0; y: 70; spacing: 8
                Repeater {
                    model: [
                        {title: "采煤工作面", tag: "gas_concentration_1", value: "0.35", unit: "%", status: "正常"},
                        {title: "掘进工作面", tag: "gas_concentration_2", value: "0.28", unit: "%", status: "正常"},
                        {title: "回风巷", tag: "gas_concentration_3", value: "0.52", unit: "%", status: "预警"},
                        {title: "采空区", tag: "gas_concentration_4", value: "0.18", unit: "%", status: "正常"}
                    ]
                    delegate: Rectangle {
                        required property var modelData
                        required property int index
                        width: 280; height: 42; radius: 6
                        color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                        Row {
                            anchors.fill: parent; anchors.margins: 8; spacing: 8
                            Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: modelData.status === "预警" ? "#FFC107" : "#4CAF50" }
                            Text { text: modelData.title; font.pixelSize: 10; color: "#E0E0E0"; width: 80; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: modelData.value; font.pixelSize: 16; font.bold: true; color: modelData.status === "预警" ? "#FFC107" : "#00FF7F"; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: modelData.unit; font.pixelSize: 9; color: "#616161"; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: modelData.status; font.pixelSize: 9; color: modelData.status === "预警" ? "#FFC107" : "#4CAF50"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                        }
                    }
                }
            }

            // ── Right top: Wind & temp panel ──
            HyPanel {
                x: 300; y: 70; width: 280; height: 150
                title: "环境参数"
                statusState: 0
                Column {
                    x: 10; y: 35; spacing: 8
                    Row { spacing: 12
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "进风风速"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "2.5 m/s"; font.pixelSize: 14; font.bold: true; color: "#00FF7F" }
                            }
                        }
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "回风风速"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "4.2 m/s"; font.pixelSize: 14; font.bold: true; color: "#2196F3" }
                            }
                        }
                    }
                    Row { spacing: 12
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "工作面温度"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "26.3 °C"; font.pixelSize: 14; font.bold: true; color: "#FF9800" }
                            }
                        }
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "回风温度"; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "24.1 °C"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                            }
                        }
                    }
                }
            }

            // ── Right bottom: System status ──
            HyPanel {
                x: 300; y: 230; width: 280; height: 140
                title: "系统状态"
                statusState: 0
                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "瓦斯电闭锁", value: "就绪", color: "#4CAF50"},
                            {label: "风电瓦斯闭锁", value: "就绪", color: "#4CAF50"},
                            {label: "断电器状态", value: "正常", color: "#4CAF50"},
                            {label: "监控分站", value: "在线", color: "#4CAF50"},
                            {label: "备用电源", value: "正常", color: "#4CAF50"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 260; height: 18; radius: 3; color: "transparent"
                            Row { spacing: 8
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; width: 90 }
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Bottom: Sensor online summary ──
            HyPanel {
                x: 0; y: 380; width: 580; height: 56
                title: "传感器状态"
                statusState: 0
                Row {
                    x: 10; y: 32; spacing: 20
                    Repeater {
                        model: [
                            {sensor: "T1 采面", online: true}, {sensor: "T2 掘进", online: true},
                            {sensor: "T3 回风", online: true}, {sensor: "T4 采空", online: true},
                            {sensor: "CO传感器", online: true}, {sensor: "风速传感器", online: true}
                        ]
                        delegate: Row {
                            required property var modelData
                            spacing: 4
                            Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.online ? "#4CAF50" : "#F44336" }
                            Text { text: modelData.sensor; font.pixelSize: 9; color: "#E0E0E0"; anchors.verticalCenter: parent.verticalCenter }
                        }
                    }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 1: 工艺流程 (Process Flow)
        // ════════════════════════════════════════════
        Item {
            // ── Process flow diagram ──
            HyPanel {
                x: 0; y: 0; width: 580; height: 280
                title: "瓦斯监控系统流程"
                statusState: 0

                // Flow nodes
                Column {
                    x: 20; y: 35; spacing: 8
                    Repeater {
                        model: [
                            {zone: "进风巷", ch4: "0.15%", wind: "2.5 m/s", co: "3 ppm", state: 0},
                            {zone: "采煤工作面", ch4: "0.35%", wind: "1.8 m/s", co: "8 ppm", state: 0},
                            {zone: "掘进工作面", ch4: "0.28%", wind: "1.5 m/s", co: "5 ppm", state: 0},
                            {zone: "回风巷", ch4: "0.52%", wind: "4.2 m/s", co: "15 ppm", state: 2},
                            {zone: "总回风", ch4: "0.18%", wind: "6.0 m/s", co: "10 ppm", state: 0}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 540; height: 36; radius: 4
                            color: modelData.state === 2 ? "#1a1a1a" : "#0d1d2b"
                            border.width: 1; border.color: modelData.state === 2 ? "#FFC107" : "#2a3a55"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 12
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.state === 2 ? "#FFC107" : "#4CAF50" }
                                Text { text: modelData.zone; font.pixelSize: 10; color: "#E0E0E0"; width: 80; anchors.verticalCenter: parent.verticalCenter; font.bold: true }
                                Text { text: "CH₄: " + modelData.ch4; font.pixelSize: 9; color: modelData.state === 2 ? "#FFC107" : "#00FF7F"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "风速: " + modelData.wind; font.pixelSize: 9; color: "#2196F3"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "CO: " + modelData.co; font.pixelSize: 9; color: "#FF9800"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── AQ 1029 thresholds ──
            HyPanel {
                x: 0; y: 295; width: 580; height: 145
                title: "AQ 1029-2019 安全阈值"
                statusState: 0
                Column {
                    x: 10; y: 32; spacing: 6
                    Repeater {
                        model: [
                            {param: "瓦斯报警", threshold: "≥0.75%", unit: "CH₄", desc: "自动断电闭锁"},
                            {param: "瓦斯预警", threshold: "≥0.50%", unit: "CH₄", desc: "声光预警"},
                            {param: "CO告警", threshold: "≥24 ppm", unit: "CO", desc: "人员撤离"},
                            {param: "温度告警", threshold: "≥30°C", unit: "工作面", desc: "加强通风"},
                            {param: "风速下限", threshold: "<0.25 m/s", unit: "采掘面", desc: "停止作业"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 560; height: 20; radius: 3; color: "transparent"
                            Row { spacing: 12
                                Text { text: modelData.param; font.pixelSize: 9; color: "#E0E0E0"; width: 80; font.bold: true }
                                Text { text: modelData.threshold; font.pixelSize: 9; color: index === 0 ? "#F44336" : "#FFC107"; width: 100 }
                                Text { text: modelData.unit; font.pixelSize: 9; color: "#9E9E9E"; width: 80 }
                                Text { text: modelData.desc; font.pixelSize: 9; color: "#616161" }
                            }
                        }
                    }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 2: 详情趋势 (Detail & Trend)
        // ════════════════════════════════════════════
        Item {
            // ── Left: CH4 trend ──
            HyTrend {
                x: 0; y: 0; width: 280; height: 220
                title: "CH₄ 浓度趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 0.32}, {timestamp: "08:05", value: 0.35},
                    {timestamp: "08:10", value: 0.33}, {timestamp: "08:15", value: 0.38},
                    {timestamp: "08:20", value: 0.36}, {timestamp: "08:25", value: 0.35}
                ]
                thresholdLines: [
                    {value: 0.50, color: "#FFC107", label: "预警线 0.50%"},
                    {value: 0.75, color: "#F44336", label: "报警线 0.75%"}
                ]
                currentState: 0
            }

            // ── Right: CO trend ──
            HyTrend {
                x: 295; y: 0; width: 285; height: 220
                title: "CO 浓度趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 6}, {timestamp: "08:05", value: 7},
                    {timestamp: "08:10", value: 8}, {timestamp: "08:15", value: 10},
                    {timestamp: "08:20", value: 9}, {timestamp: "08:25", value: 8}
                ]
                thresholdLines: [
                    {value: 24, color: "#F44336", label: "报警线 24ppm"}
                ]
                currentState: 0
            }

            // ── Bottom: Alarm list ──
            HyAlarmBar {
                x: 0; y: 230; width: 580; height: 210
                alarms: [
                    {level: "紧急", message: "回风巷瓦斯浓度 0.82% 超限", timestamp: "2026-05-30 08:15:00", isAcknowledged: false},
                    {level: "重要", message: "采煤工作面 CO 浓度升高 15ppm", timestamp: "2026-05-30 08:10:00", isAcknowledged: true},
                    {level: "一般", message: "回风巷风速偏低 3.8m/s", timestamp: "2026-05-30 07:55:00", isAcknowledged: true},
                    {level: "一般", message: "传感器 T3 通讯中断 30s", timestamp: "2026-05-30 07:30:00", isAcknowledged: true},
                    {level: "重要", message: "断电器自检异常", timestamp: "2026-05-30 07:00:00", isAcknowledged: true}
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
            text: "瓦斯安全监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
