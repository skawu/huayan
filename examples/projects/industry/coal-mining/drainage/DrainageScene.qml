pragma ComponentBehavior: Bound

/*!
    \qmltype DrainageScene
    \brief Coal mine drainage monitoring overview scene (pumps, water level, flow).

    Multi-page prototype scene for coal mining main drainage pump station
    monitoring. Displays real-time data for MD/D/DF multistage centrifugal pumps,
    sump water level, drainage flow rate, outlet pressure, electric gate valves,
    and motor status across overview, process, and detail pages.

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

    readonly property string sceneJsonPath: Qt.resolvedUrl("drainage-scene.json")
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
    HySceneRenderer { id: sceneRenderer; onRenderComplete: { console.log("Render complete"); statusText.text = "排水监控场景渲染完成" } }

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
                        {label: "水位", value: "5.2", unit: "m", color: "#2196F3"},
                        {label: "排水流量", value: "280", unit: "m³/h", color: "#00FF7F"},
                        {label: "出水压力", value: "4.8", unit: "MPa", color: "#4CAF50"},
                        {label: "泵效", value: "82.3", unit: "%", color: "#FFC107"},
                        {label: "累计排水", value: "12500", unit: "m³", color: "#FF9800"}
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

            // ── Left: Pump panel with gauge ──
            HyPanel {
                x: 0; y: 70; width: 220; height: 240
                title: "1# 水泵 MD280-65×8"
                statusState: 0
                HyGauge {
                    x: 15; y: 35; width: 190; height: 110
                    value: 4.8; label: "出水压力"; unit: "MPa"
                    rangeMin: 0; rangeMax: 10.0
                    alarmHigh: 8.5; warnHigh: 7.0; currentState: 0
                }
                HyGauge {
                    x: 15; y: 155; width: 190; height: 70
                    value: 280; label: "排水流量"; unit: "m³/h"
                    rangeMin: 0; rangeMax: 500
                    alarmHigh: 450; warnHigh: 400; currentState: 0
                }
            }

            // ── Left bottom: Motor detail ──
            HyPanel {
                x: 0; y: 320; width: 220; height: 90
                title: "1# 驱动电机"
                statusState: 0
                HyMotor {
                    x: 10; y: 25; width: 200; height: 55
                    current: 185; temperature: 68.5; rpm: 1480; power: 450
                    isRunning: true; currentState: 0
                }
            }

            // ── Right: Sump level ──
            HyPanel {
                x: 235; y: 70; width: 345; height: 200
                title: "水仓液位"
                statusState: 0

                HyTank {
                    x: 15; y: 35; width: 70; height: 140
                    level: 26; capacity: 2000; temperature: 22; pressure: 0.12
                    inletFlow: 320; outletFlow: 280; tankType: 0; currentState: 0
                }

                Column {
                    x: 100; y: 35; spacing: 8
                    Rectangle { width: 220; height: 55; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                        Column { anchors.centerIn: parent; spacing: 3
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "当前水位"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "5.2 m"; font.pixelSize: 20; font.bold: true; color: "#00FF7F" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: "量程 20m"; font.pixelSize: 9; color: "#616161" }
                        }
                    }
                    Row { spacing: 10
                        Rectangle { width: 105; height: 42; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "进水流量"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "320 m³/h"; font.pixelSize: 10; font.bold: true; color: "#2196F3" }
                            }
                        }
                        Rectangle { width: 105; height: 42; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "出水流量"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "280 m³/h"; font.pixelSize: 10; font.bold: true; color: "#00FF7F" }
                            }
                        }
                    }
                    // Level bar
                    Rectangle { width: 220; height: 20; radius: 4; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                        Rectangle { width: parent.width * 0.26; height: parent.height; radius: 4; color: "#2196F3"; opacity: 0.7 }
                        Rectangle { x: parent.width * 0.50; width: 2; height: parent.height; color: "#FFC107" }
                        Rectangle { x: parent.width * 0.75; width: 2; height: parent.height; color: "#FF9800" }
                        Rectangle { x: parent.width * 0.90; width: 2; height: parent.height; color: "#F44336" }
                    }
                }
            }

            // ── Right bottom: Valve & pump status ──
            HyPanel {
                x: 235; y: 280; width: 345; height: 130
                title: "泵阀状态"
                statusState: 0

                Column {
                    x: 10; y: 30; spacing: 6
                    Row { spacing: 16
                        HyValve { width: 30; height: 45; opening: 100; isManual: false; currentState: 0 }
                        Column { spacing: 3; anchors.verticalCenter: parent.verticalCenter
                            Text { text: "1# 出水阀 开度 100%"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                            Text { text: "自动控制"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                        HyValve { width: 30; height: 45; opening: 0; isManual: false; currentState: 0 }
                        Column { spacing: 3; anchors.verticalCenter: parent.verticalCenter
                            Text { text: "2# 出水阀 开度 0%"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "备用"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                    }
                    Row { spacing: 20
                        Row { spacing: 6
                            Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: "#4CAF50" }
                            Text { text: "1# 泵 运行中"; font.pixelSize: 10; color: "#4CAF50"; font.bold: true }
                        }
                        Row { spacing: 6
                            Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: "#FFC107" }
                            Text { text: "2# 泵 备用"; font.pixelSize: 10; color: "#FFC107"; font.bold: true }
                        }
                        Text { text: "调度: 自动轮值"; font.pixelSize: 9; color: "#9E9E9E" }
                    }
                }
            }

            // ── Bottom: Pump detail metrics ──
            Row {
                x: 0; y: 420; spacing: 6
                Rectangle { width: 185; height: 30; radius: 4; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Row { anchors.centerIn: parent; spacing: 12
                        Column { Text { text: "振动 1#"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "2.5 mm/s"; font.pixelSize: 10; font.bold: true; color: "#00FF7F" } }
                        Column { Text { text: "轴承温度"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "62.3°C"; font.pixelSize: 10; font.bold: true; color: "#4CAF50" } }
                        Column { Text { text: "累计运行"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "8750h"; font.pixelSize: 10; font.bold: true; color: "#2196F3" } }
                    }
                }
                Rectangle { width: 185; height: 30; radius: 4; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Row { anchors.centerIn: parent; spacing: 12
                        Column { Text { text: "振动 2#"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "0 mm/s"; font.pixelSize: 10; font.bold: true; color: "#9E9E9E" } }
                        Column { Text { text: "轴承温度"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "28.5°C"; font.pixelSize: 10; font.bold: true; color: "#9E9E9E" } }
                        Column { Text { text: "累计运行"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "6230h"; font.pixelSize: 10; font.bold: true; color: "#FFC107" } }
                    }
                }
                Rectangle { width: 195; height: 30; radius: 4; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                    Row { anchors.centerIn: parent; spacing: 12
                        Column { Text { text: "泵效"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "82.3%"; font.pixelSize: 10; font.bold: true; color: "#FFC107" } }
                        Column { Text { text: "总排水量"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "12500 m³"; font.pixelSize: 10; font.bold: true; color: "#FF9800" } }
                        Column { Text { text: "启动1#/2#"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "1256/892次"; font.pixelSize: 10; font.bold: true; color: "#9E9E9E" } }
                    }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 1: 工艺流程 (Process Flow)
        // ════════════════════════════════════════════
        Item {
            // ── Drainage system schematic ──
            HyPanel {
                x: 0; y: 0; width: 580; height: 250
                title: "排水系统流程"
                statusState: 0

                Column {
                    x: 20; y: 30; spacing: 6
                    Repeater {
                        model: [
                            {zone: "水仓 (有效容积 2000m³)", level: "5.2m", flow: "320", detail: "进水量", state: 0},
                            {zone: "→ 1# 水泵 MD280-65×8", level: "运行", flow: "280", detail: "4.8MPa", state: 0},
                            {zone: "→ 2# 水泵 MD280-65×8", level: "备用", flow: "0", detail: "待投", state: 1},
                            {zone: "→ 出水总管 DN300", level: "正常", flow: "280", detail: "4.5MPa", state: 0},
                            {zone: "→ 排水井", level: "正常", flow: "280", detail: "累计 12500m³", state: 0}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 540; height: 32; radius: 4
                            color: modelData.state === 1 ? "#0d1d2b" : "#1a1a2e"
                            border.width: 1; border.color: modelData.state === 1 ? "#3a4a65" : "#2a3a55"
                            Row {
                                anchors.fill: parent; anchors.margins: 4; spacing: 8
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter;
                                    color: modelData.state === 1 ? "#FFC107" : index === 0 ? "#2196F3" : index === 4 ? "#FF9800" : "#4CAF50" }
                                Text { text: modelData.zone; font.pixelSize: 9; color: "#E0E0E0"; width: 200; anchors.verticalCenter: parent.verticalCenter }
                                Rectangle { width: 1; height: 16; color: "#2a3a55"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.level; font.pixelSize: 9; color: modelData.state === 1 ? "#FFC107" : "#00FF7F"; width: 80; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.flow + " m³/h"; font.pixelSize: 9; color: "#2196F3"; width: 80; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.detail; font.pixelSize: 9; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Pump station layout ──
            HyPanel {
                x: 0; y: 262; width: 580; height: 180
                title: "阀门与管路"
                statusState: 0

                Row {
                    x: 15; y: 30; spacing: 30
                    // Pump 1 branch
                    Column { spacing: 6
                        Text { text: "1# 泵组"; font.pixelSize: 10; color: "#E0E0E0"; font.bold: true }
                        Rectangle { width: 160; height: 120; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 4
                                Row { spacing: 6; Text { text: "进口闸阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "100%"; font.pixelSize: 8; color: "#4CAF50" } }
                                Row { spacing: 6; Text { text: "出口电动阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "100%"; font.pixelSize: 8; color: "#4CAF50" } }
                                Row { spacing: 6; Text { text: "逆止阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "正常"; font.pixelSize: 8; color: "#4CAF50" } }
                                Row { spacing: 6; Text { text: "出水压力"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "4.8MPa"; font.pixelSize: 8; color: "#00FF7F" } }
                                Row { spacing: 6; Text { text: "电机电流"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "185A"; font.pixelSize: 8; color: "#2196F3" } }
                            }
                        }
                    }
                    // Pump 2 branch
                    Column { spacing: 6
                        Text { text: "2# 泵组"; font.pixelSize: 10; color: "#FFC107"; font.bold: true }
                        Rectangle { width: 160; height: 120; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#3a4a65"
                            Column { anchors.centerIn: parent; spacing: 4
                                Row { spacing: 6; Text { text: "进口闸阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "0%"; font.pixelSize: 8; color: "#9E9E9E" } }
                                Row { spacing: 6; Text { text: "出口电动阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "0%"; font.pixelSize: 8; color: "#9E9E9E" } }
                                Row { spacing: 6; Text { text: "逆止阀"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "正常"; font.pixelSize: 8; color: "#4CAF50" } }
                                Row { spacing: 6; Text { text: "出水压力"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "0 MPa"; font.pixelSize: 8; color: "#9E9E9E" } }
                                Row { spacing: 6; Text { text: "电机电流"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "0A"; font.pixelSize: 8; color: "#9E9E9E" } }
                            }
                        }
                    }
                    // Outlet main
                    Column { spacing: 6
                        Text { text: "出水总管 DN300"; font.pixelSize: 10; color: "#E0E0E0"; font.bold: true }
                        Rectangle { width: 160; height: 120; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 4
                                Row { spacing: 6; Text { text: "总排水流量"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "280 m³/h"; font.pixelSize: 8; color: "#00FF7F" } }
                                Row { spacing: 6; Text { text: "出水压力"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "4.5 MPa"; font.pixelSize: 8; color: "#2196F3" } }
                                Row { spacing: 6; Text { text: "累计排水"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "12500 m³"; font.pixelSize: 8; color: "#FF9800" } }
                                Row { spacing: 6; Text { text: "运行效率"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "82.3%"; font.pixelSize: 8; color: "#FFC107" } }
                                Row { spacing: 6; Text { text: "调度模式"; font.pixelSize: 8; color: "#9E9E9E" }; Text { text: "自动轮值"; font.pixelSize: 8; color: "#4CAF50" } }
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
            // ── Left: Water level trend ──
            HyTrend {
                x: 0; y: 0; width: 280; height: 200
                title: "水位趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 4.8}, {timestamp: "08:05", value: 5.0},
                    {timestamp: "08:10", value: 5.1}, {timestamp: "08:15", value: 5.3},
                    {timestamp: "08:20", value: 5.2}, {timestamp: "08:25", value: 5.2}
                ]
                thresholdLines: [
                    {value: 10.0, color: "#FFC107", label: "预警线 10m"},
                    {value: 15.0, color: "#FF9800", label: "告警线 15m"},
                    {value: 18.0, color: "#F44336", label: "极限线 18m"}
                ]
                currentState: 0
            }

            // ── Right: Pump flow trend ──
            HyTrend {
                x: 295; y: 0; width: 285; height: 200
                title: "1# 泵流量趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 275}, {timestamp: "08:05", value: 280},
                    {timestamp: "08:10", value: 278}, {timestamp: "08:15", value: 282},
                    {timestamp: "08:20", value: 280}, {timestamp: "08:25", value: 280}
                ]
                currentState: 0
            }

            // ── Bottom: Alarm list ──
            HyAlarmBar {
                x: 0; y: 210; width: 580; height: 230
                alarms: [
                    {level: "紧急", message: "水仓水位超限 9.5m 危险", timestamp: "2026-05-30 08:15:00", isAcknowledged: false},
                    {level: "重要", message: "1# 泵电机温度 145°C 超限", timestamp: "2026-05-30 08:10:00", isAcknowledged: true},
                    {level: "重要", message: "1# 泵振动异常 8.2 mm/s", timestamp: "2026-05-30 07:55:00", isAcknowledged: true},
                    {level: "一般", message: "2# 泵过流 275A", timestamp: "2026-05-30 07:30:00", isAcknowledged: true},
                    {level: "一般", message: "1# 出水阀开度偏小 45%", timestamp: "2026-05-30 07:00:00", isAcknowledged: true}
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
            text: "排水监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
