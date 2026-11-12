pragma ComponentBehavior: Bound

/*!
    \qmltype FoodBeverageScene
    \brief Food and beverage UHT sterilization and aseptic filling monitoring scene.

    Multi-page prototype scene for beverage production covering UHT sterilization (temperature,
    F₀ value), CIP online cleaning (alkali/acid wash sequence), HACCP critical control points,
    filling line monitoring, and packaging quality across UHT, CIP, and HACCP pages.

    Pages: UHT Sterilizer (P0) → CIP Cleaning (P1) → HACCP (P2)
    Data source: mock/food-beverage-scene.json
*/

import QtQuick
import "../../../../shared/qml/components/base"
import "../../../../shared/qml/components/display"
import "../../../../shared/qml/components/alarm"
import "../../../../shared/qml/components/equipment"
import "../../../../shared/qml/components/process"
import "../../../../shared/qml/components/video"
import "../../../../shared/qml/components/state"
import "../../../../apps/common/qml/scenegraph"

Item {
    id: root
    width: 640
    height: 600

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("food-beverage-scene.json")
    property int currentPage: 0

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

    /* ----- Data loading ----- */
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

    HySceneInstance {
        id: sceneInstance
        onInstanceReady: { console.log("Instance ready") }
    }

    HySceneDataBinder {
        id: dataBinder
    }

    HySceneRenderer {
        id: sceneRenderer
        onRenderComplete: {
            console.log("Render complete")
            statusText.text = "场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */
    // Nav buttons
    Row {
        x: 550; y: 6
        spacing: 4
        Repeater {
            model: ["UHT", "CIP", "HACCP"]
            Rectangle {
                width: 24; height: 18; radius: 3
                color: currentPage === index ? "#4A9EFF" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#6AB0FF" : "#555"
                Text {
                    anchors.centerIn: parent
                    text: modelData
                    font.pixelSize: 7
                    color: "#E0E0E0"
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: currentPage = index
                }
            }
        }
    }

    // Scene container
    Item {
        id: sceneContainer
        anchors.fill: parent
        anchors.margins: 10

        // ── Summary strip ──
        HySummaryStrip {
            x: 30; y: 20
            width: 510; height: 36
            metrics: [
                {label: "杀菌温度", value: "138.2", unit: "℃", state: 0},
                {label: "F₀值", value: "8.5", unit: "", state: 0},
                {label: "灌装产量", value: "28500", unit: "瓶/h", state: 0},
                {label: "CIP进度", value: "65", unit: "%", state: 0},
                {label: "HACCP", value: "正常", unit: "", state: 0}
            ]
        }

        // ══════════ PAGE 0: UHT STERILIZER ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // UHT main display
            HyPanel {
                x: 10; y: 5
                width: 320; height: 260
                title: "UHT 杀菌系统 ST-101"
                statusState: 0

                // UHT schematic
                Rectangle {
                    x: 15; y: 40
                    width: 290; height: 130; radius: 6
                    color: "#1a1a2e"
                    border.width: 1
                    border.color: "#2a3a55"

                    // Plate heat exchanger representation
                    Row {
                        x: 10; y: 10
                        spacing: 4
                        Repeater {
                            model: 12
                            Rectangle {
                                width: 6; height: 100; color: index % 2 === 0 ? "#4a6a8a" : "#3a5a7a"
                                border.width: 0.5; border.color: "#5a7a9a"
                            }
                        }
                    }
                    // Flow arrows
                    Text { x: 95; y: 5; text: "物料 →"; font.pixelSize: 8; color: "#81C784" }
                    Text { x: 95; y: 115; text: "← 蒸汽"; font.pixelSize: 8; color: "#FFA726" }
                }

                // Key parameters
                Column {
                    x: 15; y: 180
                    spacing: 4
                    Row { spacing: 20
                        Column { spacing: 2
                            Text { text: "杀菌温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "138.2℃"; font.pixelSize: 16; font.bold: true; color: "#FF6B4A" }
                        }
                        Column { spacing: 2
                            Text { text: "F₀值"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "8.5"; font.pixelSize: 16; font.bold: true; color: "#4CAF50" }
                            Text { text: "目标 ≥6.0"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Row { spacing: 12
                        Text { text: "物料流量: 18.5 m³/h"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "蒸汽阀开度: 62%"; font.pixelSize: 8; color: "#FFA726" }
                    }
                    Row { spacing: 12
                        Text { text: "物料入口: 25℃"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "出口: 32℃"; font.pixelSize: 8; color: "#9E9E9E" }
                        Text { text: "F₀进度: ████████░░ 85%"; font.pixelSize: 8; color: "#81C784" }
                    }
                }
            }

            // Filling line
            HyPanel {
                x: 345; y: 5
                width: 215; height: 260
                title: "灌装线 F-01"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Text { text: "灌装机型号: Tetra Pak A3"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "灌装速度: 28,500 瓶/h"; font.pixelSize: 9; font.bold: true; color: "#81C784" }
                    Text { text: "灌装液位: 198mm (SP 200mm)"; font.pixelSize: 8; color: "#4CAF50" }
                    Text { text: "封盖扭矩: 2.1 N·m"; font.pixelSize: 8; color: "#4CAF50" }
                    Text { text: "封盖合格率: 99.2%"; font.pixelSize: 8; color: "#81C784" }
                    // Filling head status
                    Row {
                        spacing: 6
                        Repeater {
                            model: ["1", "2", "3", "4", "5", "6", "7", "8"]
                            Rectangle {
                                width: 18; height: 18; radius: 3
                                color: modelData === "5" ? "#F44336" : "#4CAF50"
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData; font.pixelSize: 7; color: "#FFF"
                                }
                            }
                        }
                    }
                    Text { text: "● = 运行   ■ = 故障(#5)"; font.pixelSize: 7; color: "#F44336" }
                }
            }

            // Temperature trend
            HyTrend {
                x: 10; y: 275
                width: 270; height: 140
                title: "杀菌温度趋势"
                dataSeries: [
                    {timestamp: "09:00", value: 137.8},
                    {timestamp: "09:10", value: 138.0},
                    {timestamp: "09:20", value: 138.5},
                    {timestamp: "09:30", value: 138.2},
                    {timestamp: "09:40", value: 138.1},
                    {timestamp: "09:50", value: 138.2}
                ]
                currentState: 0
            }

            // Filling stats
            HyPanel {
                x: 295; y: 275
                width: 265; height: 140
                title: "灌装统计"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 20
                        Column { spacing: 2
                            Text { text: "班产量"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "142,500"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "剔除数"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "156"; font.pixelSize: 14; font.bold: true; color: "#F44336" }
                        }
                    }
                    Row { spacing: 10
                        Text { text: "剔除率: 0.11%"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "扭矩不良: 42"; font.pixelSize: 8; color: "#FFC107" }
                        Text { text: "液位不良: 28"; font.pixelSize: 8; color: "#FFC107" }
                    }
                    Text { text: "封盖 CPK: 1.45"; font.pixelSize: 9; font.bold: true; color: "#4CAF50" }
                }
            }

            // Bottom alarm
            HyAlarmBar {
                x: 10; y: 425
                width: 550; height: 65
                alarms: [
                    {level: "紧急", message: "UHT温度偏离SP >1.0℃", timestamp: "2026-05-30 09:42:00", isAcknowledged: false},
                    {level: "重要", message: "灌装头#5 扭矩检测异常", timestamp: "2026-05-30 09:30:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 1: CIP CLEANING ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // CIP station overview
            HyPanel {
                x: 10; y: 5
                width: 320; height: 250
                title: "CIP 在线清洗 #CIP-02"
                statusState: 0

                Column {
                    x: 10; y: 35
                    spacing: 8

                    // Step progress
                    Rectangle {
                        width: 295; height: 50; radius: 5
                        color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                        Row {
                            x: 8; y: 8; spacing: 4
                            Repeater {
                                model: ["预冲洗", "碱洗", "中间冲洗", "酸洗", "最终冲洗"]
                                Column {
                                    spacing: 2
                                    Rectangle {
                                        width: 50; height: 16; radius: 3
                                        color: index < 2 ? "#4CAF50" : index === 2 ? "#4A9EFF" : "#3a3a3a"
                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData
                                            font.pixelSize: 6; color: "#FFF"
                                        }
                                    }
                                    Rectangle {
                                        width: 50; height: 4; radius: 2
                                        color: index < 2 ? "#4CAF50" : index === 2 ? "#4A9EFF" : "#333"
                                    }
                                }
                            }
                        }
                        Text { x: 8; y: 34; text: "步骤: 中间冲洗 · 温度 65℃ · 电导率 185μS/cm"; font.pixelSize: 7; color: "#9E9E9E" }
                    }

                    // CIP tank status
                    Row {
                        spacing: 10
                        Column { spacing: 3
                            Text { text: "碱罐"; font.pixelSize: 8; color: "#E0E0E0" }
                            Text { text: "2.5% NaOH"; font.pixelSize: 8; color: "#81C784" }
                            Text { text: "液位 62% · 82℃"; font.pixelSize: 7; color: "#9E9E9E" }
                        }
                        Column { spacing: 3
                            Text { text: "酸罐"; font.pixelSize: 8; color: "#E0E0E0" }
                            Text { text: "1.5% HNO₃"; font.pixelSize: 8; color: "#81C784" }
                            Text { text: "液位 48% · 68℃"; font.pixelSize: 7; color: "#9E9E9E" }
                        }
                        Column { spacing: 3
                            Text { text: "热水罐"; font.pixelSize: 8; color: "#E0E0E0" }
                            Text { text: "RO水"; font.pixelSize: 8; color: "#81C784" }
                            Text { text: "液位 75% · 85℃"; font.pixelSize: 7; color: "#9E9E9E" }
                        }
                    }

                    // CIP supply pump
                    HyPump {
                        x: 0; width: 80; height: 40
                        flowRate: 85.0
                        dischargePressure: 0.45
                        rpm: 1450
                        isRunning: true
                        currentState: 0
                    }
                    Text { text: "CIP供给泵 · 85 m³/h · 0.45 MPa"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // CIP parameters
            HyPanel {
                x: 345; y: 5
                width: 215; height: 250
                title: "CIP 参数曲线"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 12
                        Column { spacing: 2
                            Text { text: "温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "65℃"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                            Text { text: "SP 70℃"; font.pixelSize: 7; color: "#616161" }
                        }
                        Column { spacing: 2
                            Text { text: "电导率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "185"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                            Text { text: "μS/cm"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Row { spacing: 12
                        Column { spacing: 2
                            Text { text: "pH"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "8.2"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "流量"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "85"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                            Text { text: "m³/h"; font.pixelSize: 7; color: "#616161" }
                        }
                    }
                    Text { text: "清洗回路: UHT → 灌装机 → 调配罐"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "预计剩余: 18 min"; font.pixelSize: 8; color: "#FFC107" }
                }
            }

            // CIP trend
            HyTrend {
                x: 10; y: 265
                width: 550; height: 100
                title: "CIP 温度 & 电导率趋势"
                dataSeries: [
                    {timestamp: "09:00", value: 82},
                    {timestamp: "09:10", value: 80},
                    {timestamp: "09:20", value: 72},
                    {timestamp: "09:30", value: 65},
                    {timestamp: "09:40", value: 65},
                    {timestamp: "09:50", value: 65}
                ]
                currentState: 0
            }

            // CIP history
            HyPanel {
                x: 10; y: 375
                width: 550; height: 115
                title: "CIP 清洗记录"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 4
                    Repeater {
                        model: [
                            {date: "2026-05-30", route: "UHT", result: "PASS", maxT: "85℃", cond: "45μS/cm", note: ""},
                            {date: "2026-05-29", route: "灌装机", result: "PASS", maxT: "82℃", cond: "52μS/cm", note: ""},
                            {date: "2026-05-29", route: "调配罐", result: "PASS", maxT: "78℃", cond: "48μS/cm", note: ""}
                        ]
                        Row {
                            spacing: 24
                            Text { text: modelData.date; font.pixelSize: 7; color: "#9E9E9E"; width: 75 }
                            Text { text: modelData.route; font.pixelSize: 7; color: "#E0E0E0"; width: 55 }
                            Text { text: modelData.result; font.pixelSize: 7; color: modelData.result === "PASS" ? "#4CAF50" : "#F44336"; width: 35 }
                            Text { text: modelData.maxT; font.pixelSize: 7; color: "#9E9E9E"; width: 35 }
                            Text { text: modelData.cond; font.pixelSize: 7; color: "#9E9E9E" }
                        }
                    }
                }
            }
        }

        // ══════════ PAGE 2: HACCP CCP ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // CCP status board
            HyPanel {
                x: 10; y: 5
                width: 550; height: 180
                title: "HACCP 关键控制点 (CCP)"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Repeater {
                        model: [
                            {id: "CCP-1", name: "原料接收", param: "农残/重金属", value: "合格", status: "正常", color: "#4CAF50"},
                            {id: "CCP-2", name: "UHT 杀菌", param: "温度/F₀", value: "138.2℃/8.5", status: "正常", color: "#4CAF50"},
                            {id: "CCP-3", name: "CIP 清洗验证", param: "最终电导率", value: "42μS/cm", status: "正常", color: "#4CAF50"},
                            {id: "CCP-4", name: "无菌灌装环境", param: "正压室压差", value: "18Pa", status: "正常", color: "#4CAF50"},
                            {id: "CCP-5", name: "金属异物检测", param: "Fe/SUS", value: "正常", status: "正常", color: "#4CAF50"},
                            {id: "CCP-6", name: "封盖密封性", param: "扭矩", value: "2.1 N·m", status: "注意", color: "#FFC107"}
                        ]
                        Row {
                            spacing: 8
                            Rectangle { width: 6; height: 6; radius: 3; color: modelData.color; anchors.verticalCenter: parent.verticalCenter }
                            Text { text: modelData.id; font.pixelSize: 7; color: "#E0E0E0"; width: 35 }
                            Text { text: modelData.name; font.pixelSize: 7; color: "#E0E0E0"; width: 75 }
                            Text { text: modelData.param; font.pixelSize: 7; color: "#9E9E9E"; width: 80 }
                            Text { text: modelData.value; font.pixelSize: 7; color: "#81C784"; width: 70 }
                            Rectangle {
                                width: 30; height: 14; radius: 3
                                color: modelData.color
                                Text { anchors.centerIn: parent; text: modelData.status; font.pixelSize: 6; color: "#FFF" }
                            }
                        }
                    }
                }
            }

            // Metal detector
            HyPanel {
                x: 10; y: 195
                width: 270; height: 150
                title: "金属检测 CCP-5"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "Fe"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "≥1.0mm"; font.pixelSize: 8; color: "#9E9E9E" }
                            Rectangle { width: 50; height: 14; radius: 3; color: "#4CAF50"; Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 7; color: "#FFF" } }
                        }
                        Column { spacing: 2
                            Text { text: "SUS"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "≥1.5mm"; font.pixelSize: 8; color: "#9E9E9E" }
                            Rectangle { width: 50; height: 14; radius: 3; color: "#4CAF50"; Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 7; color: "#FFF" } }
                        }
                    }
                    Text { text: "触发次数: 3 (本班) · 全部有效剔除"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "上次校准: 2026-05-30 06:00"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Sterilization validation
            HyPanel {
                x: 295; y: 195
                width: 265; height: 150
                title: "UHT CCP-2 验证"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "杀菌温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "138.2℃"; font.pixelSize: 16; font.bold: true; color: "#FF6B4A" }
                            Text { text: "CL ≥137℃"; font.pixelSize: 7; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "F₀ 累积"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "8.5"; font.pixelSize: 16; font.bold: true; color: "#4CAF50" }
                            Text { text: "CL ≥6.0"; font.pixelSize: 7; color: "#4CAF50" }
                        }
                    }
                    Text { text: "保温时间: 4.8s (CL ≥4s)"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "回流阀状态: 灌装位"; font.pixelSize: 8; color: "#4CAF50" }
                }
            }

            // Trend
            HyTrend {
                x: 10; y: 355
                width: 550; height: 135
                title: "F₀ 值累积趋势"
                dataSeries: [
                    {timestamp: "09:00", value: 3.2},
                    {timestamp: "09:10", value: 4.8},
                    {timestamp: "09:20", value: 6.1},
                    {timestamp: "09:30", value: 7.2},
                    {timestamp: "09:40", value: 7.8},
                    {timestamp: "09:50", value: 8.5}
                ]
                currentState: 0
            }

            // Alarm
            HyAlarmBar {
                x: 10; y: 425
                width: 550; height: 65
                alarms: [
                    {level: "重要", message: "CCP-6 封盖扭矩趋势下降", timestamp: "2026-05-30 09:35:00", isAcknowledged: true},
                    {level: "一般", message: "CIP电导率偏高 185μS/cm", timestamp: "2026-05-30 09:20:00", isAcknowledged: true}
                ]
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "紧急", message: "UHT温度偏离SP >1.0℃", timestamp: "2026-05-30 09:42:00", isAcknowledged: false},
                {level: "重要", message: "CCP-6 封盖扭矩趋势下降", timestamp: "2026-05-30 09:35:00", isAcknowledged: true}
            ]
        }
    }

    /* ----- Status bar ----- */
    // Status bar
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "食品饮料场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
