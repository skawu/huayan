pragma ComponentBehavior: Bound

/*!
    \qmltype PipelineScene
    \brief Oil and gas pipeline transportation monitoring scene.

    Multi-page prototype scene for pipeline monitoring covering compressor stations, mainline
    block valves, pig tracking, leak detection (RTTM/NPW), cathodic protection, and safety
    instrumented systems across overview, station detail, and leak detection pages.

    Pages: Overview (P0) → Station Detail (P1) → Leak & Safety (P2)
    Data source: mock/pipeline-scene.json
*/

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
    id: root
    width: 640
    height: 600

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("pipeline-scene.json")
    property int currentPage: 0

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#1a2530"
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
            model: ["总览", "站场", "检测"]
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
                {label: "压力", value: "8.2", unit: "MPa", state: 0},
                {label: "流量", value: "2450", unit: "m³/h", state: 0},
                {label: "日累计", value: "58.8", unit: "万m³", state: 0},
                {label: "压降速率", value: "0.02", unit: "%/min", state: 0},
                {label: "阴保电位", value: "-1.12", unit: "V", state: 0}
            ]
        }

        // ══════════ PAGE 0: OVERVIEW ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Pipeline strip map
            Rectangle {
                x: 10; y: 5
                width: 550; height: 110; radius: 6
                color: "#0d1a26"
                border.width: 1
                border.color: "#2a4a6a"

                // Pipeline line
                Rectangle {
                    x: 10; y: 50
                    width: 530; height: 4; radius: 2
                    color: "#3a6a8a"
                }

                // Stations along pipeline
                Row {
                    x: 20; y: 20
                    spacing: 55
                    Repeater {
                        model: [
                            {name: "阀室#08", press: "8.2", status: "正常"},
                            {name: "压缩机站", press: "8.2", status: "运行"},
                            {name: "阀室#09", press: "8.0", status: "正常"},
                            {name: "计量站", press: "7.8", status: "正常"},
                            {name: "阀室#10", press: "7.5", status: "注意"},
                            {name: "清管站", press: "7.3", status: "正常"}
                        ]
                        Column {
                            spacing: 3
                            Rectangle {
                                width: 50; height: 16; radius: 3
                                color: modelData.status === "运行" ? "#4CAF50" : modelData.status === "注意" ? "#FFC107" : "#2a4a6a"
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.name
                                    font.pixelSize: 7; color: "#E0E0E0"
                                }
                            }
                            Text { text: modelData.press + "MPa"; font.pixelSize: 7; color: "#81C784" }
                        }
                    }
                }

                // Pig location
                Text {
                    x: 120; y: 62
                    text: "◈ 清管器位置"
                    font.pixelSize: 8; color: "#FFD43B"
                }
            }

            // Compressor station detail
            HyPanel {
                x: 10; y: 125
                width: 270; height: 230
                title: "压缩机站 CS-02"
                statusState: 0

                HyGauge {
                    x: 15; y: 40
                    width: 110; height: 85
                    value: 8.2
                    label: "出口压力"
                    unit: "MPa"
                    rangeMin: 0
                    rangeMax: 12
                    alarmHigh: 11
                    warnHigh: 10
                    currentState: 0
                }
                HyGauge {
                    x: 140; y: 40
                    width: 110; height: 85
                    value: 2450
                    label: "流量"
                    unit: "m³/h"
                    rangeMin: 0
                    rangeMax: 5000
                    alarmHigh: 4500
                    warnHigh: 4000
                    currentState: 0
                }

                Column {
                    x: 15; y: 135
                    spacing: 4
                    Text { text: "燃机转速: 5280 rpm"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "轴承温度: 72/68/71°C"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "振动: 3.2 mm/s"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "防喘振阀: 12%"; font.pixelSize: 8; color: "#4A9EFF" }
                }
            }

            // Key indicators
            HyPanel {
                x: 295; y: 125
                width: 265; height: 230
                title: "运行指标"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Row {
                        spacing: 20
                        Column { spacing: 3
                            Text { text: "管道压力"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "8.2 MPa"; font.pixelSize: 16; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 3
                            Text { text: "瞬时流量"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "2450 m³/h"; font.pixelSize: 16; font.bold: true; color: "#81C784" }
                        }
                    }
                    Row {
                        spacing: 20
                        Column { spacing: 3
                            Text { text: "日累计输量"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "58.8万m³"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                        }
                        Column { spacing: 3
                            Text { text: "压降速率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "0.02%/min"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                        }
                    }
                    Row {
                        spacing: 20
                        Column { spacing: 3
                            Text { text: "阴保电位"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "-1.12V"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                        }
                        Column { spacing: 3
                            Text { text: "漏磁检测"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "正常"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                        }
                    }
                }
            }

            // Leak detection overview
            HyPanel {
                x: 10; y: 365
                width: 550; height: 125
                title: "泄漏检测系统"
                statusState: 0
                Row {
                    x: 10; y: 35
                    spacing: 20
                    Column { spacing: 5
                        Text { text: "RTTM 实时水力模型"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                        Text { text: "状态: 运行"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "偏差: +0.3%"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                    Column { spacing: 5
                        Text { text: "负压波 NPW"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                        Text { text: "状态: 运行"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "最近事件: 无"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                    Column { spacing: 5
                        Text { text: "流量平衡"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                        Text { text: "状态: 运行"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "ΔQ: +12 m³/h"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                }
            }
        }

        // ══════════ PAGE 1: STATION DETAIL ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Valve status panel
            HyPanel {
                x: 10; y: 5
                width: 270; height: 230
                title: "干线截断阀状态"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Repeater {
                        model: [
                            {name: "XV-08", station: "阀室#08", opening: "100", status: "开启", color: "#4CAF50"},
                            {name: "XV-09", station: "阀室#09", opening: "100", status: "开启", color: "#4CAF50"},
                            {name: "XV-10", station: "阀室#10", opening: "65", status: "节流", color: "#FFC107"},
                            {name: "XV-11", station: "阀室#11", opening: "0", status: "关闭", color: "#F44336"},
                            {name: "XV-12", station: "阀室#12", opening: "100", status: "开启", color: "#4CAF50"}
                        ]
                        Row {
                            spacing: 10
                            Text { text: modelData.name; font.pixelSize: 8; color: "#E0E0E0"; width: 45 }
                            Text { text: modelData.station; font.pixelSize: 8; color: "#9E9E9E"; width: 55 }
                            Rectangle {
                                width: 30; height: 16; radius: 3
                                color: modelData.color
                                Text { anchors.centerIn: parent; text: modelData.status; font.pixelSize: 7; color: "#FFF" }
                            }
                            Text { text: modelData.opening + "%"; font.pixelSize: 8; color: "#81C784" }
                        }
                    }
                }
            }

            // Compressor detail
            HyPanel {
                x: 295; y: 5
                width: 265; height: 230
                title: "压缩机 CS-02 详情"
                statusState: 0
                HyMotor {
                    x: 10; y: 35
                    width: 240; height: 75
                    current: 185.6
                    temperature: 72
                    rpm: 5280
                    power: 12500
                    isRunning: true
                    currentState: 0
                }
                Column {
                    x: 10; y: 115
                    spacing: 4
                    Text { text: "入口压力: 5.8 MPa"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "出口压力: 8.2 MPa"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "压缩比: 1.41"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "燃机排气温度: 485°C"; font.pixelSize: 8; color: "#FFA726" }
                }
            }

            // Pig tracking
            HyPanel {
                x: 10; y: 245
                width: 270; height: 130
                title: "清管器跟踪"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 4
                    Text { text: "PIG-2026-03"; font.pixelSize: 9; font.bold: true; color: "#E0E0E0" }
                    Text { text: "类型: 智能测径 + 漏磁检测"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "位置: 阀室#08 → 阀室#09 之间"; font.pixelSize: 8; color: "#FFD43B" }
                    Text { text: "速度: 2.5 m/s"; font.pixelSize: 8; color: "#81C784" }
                    Rectangle {
                        width: 240; height: 16; radius: 3; color: "#1a1a1a"
                        Rectangle { width: parent.width * 0.62; height: parent.height; radius: 3; color: "#4A9EFF"; opacity: 0.6 }
                        Text { anchors.centerIn: parent; text: "62% 已完成"; font.pixelSize: 7; color: "#FFF" }
                    }
                }
            }

            HyTrend {
                x: 295; y: 245
                width: 265; height: 130
                title: "出口压力趋势"
                dataSeries: [
                    {timestamp: "14:00", value: 8.15},
                    {timestamp: "14:10", value: 8.18},
                    {timestamp: "14:20", value: 8.22},
                    {timestamp: "14:30", value: 8.20},
                    {timestamp: "14:40", value: 8.25},
                    {timestamp: "14:50", value: 8.20}
                ]
                currentState: 0
            }

            // Alarms
            HyAlarmBar {
                x: 10; y: 385
                width: 550; height: 105
                alarms: [
                    {level: "紧急", message: "XV-11 异常关闭 压力骤降", timestamp: "2026-05-30 14:30:00", isAcknowledged: false},
                    {level: "重要", message: "阀室#10 阴保电位正于-0.85V", timestamp: "2026-05-30 14:15:00", isAcknowledged: true},
                    {level: "一般", message: "计量站流量偏差+2.3%", timestamp: "2026-05-30 13:50:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 2: LEAK & SAFETY ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Leak detection detail
            HyPanel {
                x: 10; y: 5
                width: 550; height: 160
                title: "泄漏检测详情"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row {
                        spacing: 30
                        Column { spacing: 3
                            Text { text: "RTTM 水力模型"; font.pixelSize: 9; font.bold: true; color: "#E0E0E0" }
                            Text { text: "状态: 运行中"; font.pixelSize: 8; color: "#4CAF50" }
                            Text { text: "入口流量: 2480 m³/h"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "出口流量: 2450 m³/h"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "偏差: +1.2%  (正常)"; font.pixelSize: 8; color: "#81C784" }
                        }
                        Column { spacing: 3
                            Text { text: "负压波 NPW"; font.pixelSize: 9; font.bold: true; color: "#E0E0E0" }
                            Text { text: "状态: 运行中"; font.pixelSize: 8; color: "#4CAF50" }
                            Text { text: "采样率: 100 Hz"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "最近事件: 14:28"; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { text: "判定: 正常波动"; font.pixelSize: 8; color: "#4CAF50" }
                        }
                    }
                }
            }

            // Safety indicators
            HyPanel {
                x: 10; y: 175
                width: 270; height: 150
                title: "安全系统 SIS"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Row {
                        spacing: 8
                        Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "ESD-01 紧急截断阀"; font.pixelSize: 9; color: "#E0E0E0" }
                    }
                    Row {
                        spacing: 8
                        Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "PSV-01 安全阀"; font.pixelSize: 9; color: "#E0E0E0" }
                    }
                    Row {
                        spacing: 8
                        Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "火焰/气体检测"; font.pixelSize: 9; color: "#E0E0E0" }
                    }
                    Row {
                        spacing: 8
                        Rectangle { width: 10; height: 10; radius: 5; color: "#FFC107"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "阴保系统: 注意"; font.pixelSize: 9; color: "#FFC107" }
                    }
                }
            }

            // Valve detail
            HyPanel {
                x: 295; y: 175
                width: 265; height: 150
                title: "阀室#10 详情"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 10
                        HyValve {
                            width: 40; height: 60
                            opening: 65
                            isManual: false
                            currentState: 1
                        }
                        Column {
                            spacing: 3
                            anchors.verticalCenter: parent.verticalCenter
                            Text { text: "XV-10 节流"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "开度 65%"; font.pixelSize: 8; color: "#81C784" }
                            Text { text: "差压 0.42MPa"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                    }
                }
            }

            HyTrend {
                x: 10; y: 335
                width: 550; height: 155
                title: "泄漏检测趋势"
                dataSeries: [
                    {timestamp: "14:00", value: 0.8},
                    {timestamp: "14:10", value: 1.1},
                    {timestamp: "14:20", value: 0.9},
                    {timestamp: "14:30", value: 1.2},
                    {timestamp: "14:40", value: 1.0},
                    {timestamp: "14:50", value: 0.8}
                ]
                currentState: 0
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "紧急", message: "XV-11 异常关闭 压力骤降", timestamp: "2026-05-30 14:30:00", isAcknowledged: false},
                {level: "重要", message: "阀室#10 阴保电位升高", timestamp: "2026-05-30 14:15:00", isAcknowledged: true}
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
            text: "管线监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
