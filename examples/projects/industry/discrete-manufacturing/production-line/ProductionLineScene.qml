pragma ComponentBehavior: Bound

/*!
    \qmltype ProductionLineScene
    \brief Discrete manufacturing production line monitoring scene.

    Multi-page prototype scene for production line monitoring covering assembly stations, robot
    cells, tightening stations, AOI vision inspection, OEE dashboards, AGV logistics, ANDON
    alert system, and quality SPC across overview, station detail, and quality pages.

    Pages: Overview (P0) → Station Detail (P1) → Quality (P2)
    Data source: mock/production-line-scene.json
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
    readonly property string sceneJsonPath: Qt.resolvedUrl("production-line-scene.json")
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
            model: ["总览", "工位", "质量"]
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
                {label: "产出", value: "1250", unit: "件", state: 0},
                {label: "良率", value: "97.1", unit: "%", state: 0},
                {label: "OEE", value: "79.3", unit: "%", state: 1},
                {label: "节拍", value: "14", unit: "s", state: 0},
                {label: "AGV", value: "2", unit: "台", state: 0}
            ]
        }

        // ══════════ PAGE 0: OVERVIEW ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Station layout row
            Row {
                x: 10; y: 5
                spacing: 6
                Repeater {
                    model: [
                        {name: "上料", ct: "8s", state: "运行", color: "#4CAF50"},
                        {name: "装配1", ct: "14s", state: "运行", color: "#4CAF50"},
                        {name: "拧紧", ct: "12s", state: "待料", color: "#FFC107"},
                        {name: "视觉", ct: "6s", state: "运行", color: "#4CAF50"},
                        {name: "装配2", ct: "10s", state: "停机", color: "#F44336"},
                        {name: "测试", ct: "9s", state: "运行", color: "#4CAF50"},
                        {name: "下线", ct: "5s", state: "就绪", color: "#9E9E9E"}
                    ]
                    Rectangle {
                        width: 72; height: 90; radius: 5
                        color: "#1a1a2e"
                        border.width: 1
                        border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent
                            spacing: 3
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: modelData.name
                                font.pixelSize: 9; font.bold: true; color: "#E0E0E0"
                            }
                            Rectangle {
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: 50; height: 14; radius: 3
                                color: modelData.color
                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.state
                                    font.pixelSize: 7; color: "#FFFFFF"
                                }
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "CT " + modelData.ct
                                font.pixelSize: 8; color: "#9E9E9E"
                            }
                        }
                    }
                }
            }

            // Arrow indicators between stations
            Text {
                x: 10; y: 100
                text: "ST01 ──→ ST02 ──→ ST03 ──→ ST04 ──→ ST05 ──→ ST06 ──→ ST07"
                font.pixelSize: 8; color: "#616161"
            }

            // ANDON status row
            Rectangle {
                x: 10; y: 120
                width: 550; height: 35; radius: 5
                color: "#1a1a2e"
                border.width: 1
                border.color: "#2a3a55"
                Row {
                    x: 10; y: 8
                    spacing: 12
                    Text { text: "ANDON:"; font.pixelSize: 9; color: "#E0E0E0"; anchors.verticalCenter: parent.verticalCenter }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#4CAF50";
                        Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 8; color: "#FFF" } }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#FFC107";
                        Text { anchors.centerIn: parent; text: "待料"; font.pixelSize: 8; color: "#FFF" } }
                    Rectangle { width: 40; height: 16; radius: 3; color: "#F44336";
                        Text { anchors.centerIn: parent; text: "故障"; font.pixelSize: 8; color: "#FFF" } }
                    Text { text: "| 呼叫: 装配2 → 物料"; font.pixelSize: 9; color: "#FFA726"; anchors.verticalCenter: parent.verticalCenter }
                }
            }

            // AGV overview
            Rectangle {
                x: 10; y: 165
                width: 550; height: 65; radius: 5
                color: "#1a1a2e"
                border.width: 1
                border.color: "#2a3a55"
                Text { x: 10; y: 8; text: "AGV 路径"; font.pixelSize: 9; color: "#E0E0E0"; font.bold: true }
                Text {
                    x: 10; y: 28
                    text: "AGV-01 ▸ 料仓A → ST01   (运行中 · 负载 800kg · 电量 72%)"
                    font.pixelSize: 9; color: "#81C784"
                }
                Text {
                    x: 10; y: 44
                    text: "AGV-02 ▸ 成品区 ← ST07   (待命 · 电量 95%)"
                    font.pixelSize: 9; color: "#9E9E9E"
                }
            }

            // CNC status panel
            HyPanel {
                x: 10; y: 240
                width: 270; height: 140
                title: "CNC 设备状态"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Row {
                        spacing: 16
                        Column { spacing: 3
                            Text { text: "CNC-01 主轴"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "3680 rpm · 42A"; font.pixelSize: 8; color: "#81C784" }
                        }
                        Column { spacing: 3
                            Row {
                                Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                                Text { text: " 运行"; font.pixelSize: 8; color: "#4CAF50" }
                            }
                        }
                    }
                    Row {
                        spacing: 16
                        Column { spacing: 3
                            Text { text: "CNC-02 进给"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "1200 mm/min"; font.pixelSize: 8; color: "#81C784" }
                        }
                        Column { spacing: 3
                            Row {
                                Rectangle { width: 8; height: 8; radius: 4; color: "#FFC107" }
                                Text { text: " 预警"; font.pixelSize: 8; color: "#FFC107" }
                            }
                        }
                    }
                    Row {
                        spacing: 16
                        Column { spacing: 3
                            Text { text: "CNC-03 刀具"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "寿命 82% · 振动 4.2mm/s"; font.pixelSize: 8; color: "#81C784" }
                        }
                        Column { spacing: 3
                            Row {
                                Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                                Text { text: " 运行"; font.pixelSize: 8; color: "#4CAF50" }
                            }
                        }
                    }
                }
            }

            // OEE mini dashboard
            HyPanel {
                x: 295; y: 240
                width: 265; height: 140
                title: "OEE 综合效率"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row {
                        spacing: 12
                        Column {
                            spacing: 3
                            Text { text: "可用率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "92.5%"; font.pixelSize: 14; font.bold: true; color: "#4CAF50" }
                        }
                        Column {
                            spacing: 3
                            Text { text: "性能率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "88.3%"; font.pixelSize: 14; font.bold: true; color: "#FFC107" }
                        }
                        Column {
                            spacing: 3
                            Text { text: "质量率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "97.1%"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                        }
                    }
                    Rectangle {
                        width: 240; height: 18; radius: 3
                        color: "#1a1a1a"
                        Rectangle {
                            width: parent.width * 0.793; height: parent.height; radius: 3
                            color: "#4A9EFF"; opacity: 0.7
                        }
                        Text {
                            anchors.centerIn: parent
                            text: "OEE = 92.5% × 88.3% × 97.1% = 79.3%"
                            font.pixelSize: 7; color: "#FFFFFF"
                        }
                    }
                    Row {
                        spacing: 10
                        Text { text: "产出: 1,250"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "良品: 1,214"; font.pixelSize: 8; color: "#4CAF50" }
                        Text { text: "不良: 36"; font.pixelSize: 8; color: "#F44336" }
                    }
                }
            }

            // Trend
            HyTrend {
                x: 10; y: 390
                width: 550; height: 100
                title: "节拍趋势 (s)"
                dataSeries: [
                    {timestamp: "08:00", value: 14.2},
                    {timestamp: "08:10", value: 14.0},
                    {timestamp: "08:20", value: 14.5},
                    {timestamp: "08:30", value: 14.1},
                    {timestamp: "08:40", value: 13.8},
                    {timestamp: "08:50", value: 14.0}
                ]
                currentState: 0
            }
        }

        // ══════════ PAGE 1: STATION DETAIL ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Station detail
            HyPanel {
                x: 10; y: 5
                width: 270; height: 300
                title: "ST03 拧紧工位"
                statusState: 0

                HyGauge {
                    x: 15; y: 40
                    width: 110; height: 100
                    value: 48.2
                    label: "扭矩"
                    unit: "Nm"
                    rangeMin: 0
                    rangeMax: 60
                    alarmHigh: 55
                    warnHigh: 52
                    currentState: 0
                }
                HyGauge {
                    x: 140; y: 40
                    width: 110; height: 100
                    value: 180
                    label: "角度"
                    unit: "°"
                    rangeMin: 0
                    rangeMax: 360
                    alarmHigh: 200
                    warnHigh: 190
                    currentState: 0
                }

                Column {
                    x: 15; y: 155
                    spacing: 5
                    Text { text: "控制器: Atlas Copco PF4000"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "螺栓 M12 · 8 颗/件"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "OK 率: 98.5%"; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                    Row {
                        spacing: 8
                        Rectangle { width: 12; height: 12; radius: 6; color: "#4CAF50" }
                        Text { text: "上次拧紧 OK"; font.pixelSize: 9; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                    }
                }
            }

            // ANDON detail
            HyPanel {
                x: 295; y: 5
                width: 265; height: 300
                title: "ANDON 安灯系统"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 10
                    Repeater {
                        model: [
                            {time: "08:45", station: "ST05", reason: "物料用尽", status: "已响应", dur: "12min", color: "#FFC107"},
                            {time: "08:30", station: "ST03", reason: "扭矩超差", status: "已解决", dur: "5min", color: "#4CAF50"},
                            {time: "08:10", station: "ST02", reason: "机器人报警", status: "已解决", dur: "8min", color: "#4CAF50"}
                        ]
                        Rectangle {
                            width: 240; height: 50; radius: 5
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                x: 8; y: 5; spacing: 2
                                Row {
                                    spacing: 8
                                    Rectangle { width: 6; height: 6; radius: 3; color: modelData.color; anchors.verticalCenter: parent.verticalCenter }
                                    Text { text: modelData.station + " " + modelData.reason; font.pixelSize: 8; color: "#E0E0E0" }
                                }
                                Row {
                                    spacing: 16
                                    Text { text: modelData.time; font.pixelSize: 7; color: "#9E9E9E" }
                                    Text { text: modelData.status + " " + modelData.dur; font.pixelSize: 7; color: "#81C784" }
                                }
                            }
                        }
                    }
                }
            }

            // Torque trend
            HyTrend {
                x: 10; y: 315
                width: 270; height: 175
                title: "扭矩趋势 (Nm)"
                dataSeries: [
                    {timestamp: "08:30", value: 48.5},
                    {timestamp: "08:35", value: 47.8},
                    {timestamp: "08:40", value: 48.2},
                    {timestamp: "08:45", value: 49.1},
                    {timestamp: "08:50", value: 48.0},
                    {timestamp: "08:55", value: 48.2}
                ]
                currentState: 0
            }

            // Alarm
            HyAlarmBar {
                x: 295; y: 315
                width: 265; height: 175
                alarms: [
                    {level: "紧急", message: "扭矩超差 >55Nm 连续3件", timestamp: "2026-05-30 08:40:00", isAcknowledged: false},
                    {level: "重要", message: "ST05 机器人通讯中断", timestamp: "2026-05-30 08:30:00", isAcknowledged: true},
                    {level: "一般", message: "气源压力偏低 0.48MPa", timestamp: "2026-05-30 08:15:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 2: QUALITY ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            HyPanel {
                x: 10; y: 5
                width: 270; height: 180
                title: "质量看板"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row {
                        spacing: 16
                        Column { spacing: 2
                            Text { text: "当班良率 FPY"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "97.1%"; font.pixelSize: 20; font.bold: true; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "累计不良"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "36"; font.pixelSize: 20; font.bold: true; color: "#F44336" }
                        }
                    }
                    Rectangle {
                        width: 240; height: 12; radius: 3; color: "#1a1a1a"
                        Rectangle { width: parent.width * 0.971; height: parent.height; radius: 3; color: "#4CAF50"; opacity: 0.7 }
                    }
                    Row {
                        spacing: 8
                        Column {
                            spacing: 2
                            Text { text: "扭矩偏差"; font.pixelSize: 8; color: "#FFC107" }
                            Text { text: "12 件"; font.pixelSize: 10; font.bold: true; color: "#FFC107" }
                        }
                        Column {
                            spacing: 2
                            Text { text: "视觉NG"; font.pixelSize: 8; color: "#F44336" }
                            Text { text: "8 件"; font.pixelSize: 10; font.bold: true; color: "#F44336" }
                        }
                        Column {
                            spacing: 2
                            Text { text: "测试NG"; font.pixelSize: 8; color: "#FF9800" }
                            Text { text: "16 件"; font.pixelSize: 10; font.bold: true; color: "#FF9800" }
                        }
                    }
                }
            }

            HyPanel {
                x: 295; y: 5
                width: 265; height: 180
                title: "拧紧质量统计"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Text { text: "最近 100 件扭矩分布"; font.pixelSize: 9; color: "#E0E0E0" }
                    Row {
                        spacing: 4
                        Repeater {
                            model: [3, 5, 8, 12, 18, 20, 16, 10, 5, 3]
                            Rectangle {
                                width: 22; height: modelData * 3; y: 50 - modelData * 3
                                color: {
                                    if (index < 2) return "#F44336"
                                    if (index > 7) return "#F44336"
                                    return "#4A9EFF"
                                }
                                opacity: 0.7
                                radius: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    y: -12
                                    text: modelData
                                    font.pixelSize: 7; color: "#9E9E9E"
                                }
                            }
                        }
                    }
                    Text { text: "USL: 55 Nm  LSL: 42 Nm"; font.pixelSize: 7; color: "#616161" }
                    Text { text: "CPK: 1.28"; font.pixelSize: 10; font.bold: true; color: "#4CAF50" }
                }
            }

            // OEE detail
            HyPanel {
                x: 10; y: 195
                width: 550; height: 120
                title: "停机分析"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 20
                        Column { spacing: 2
                            Text { text: "故障停机"; font.pixelSize: 9; color: "#F44336" }
                            Text { text: "18 min"; font.pixelSize: 14; font.bold: true; color: "#F44336" }
                        }
                        Column { spacing: 2
                            Text { text: "换型时间"; font.pixelSize: 9; color: "#FF9800" }
                            Text { text: "25 min"; font.pixelSize: 14; font.bold: true; color: "#FF9800" }
                        }
                        Column { spacing: 2
                            Text { text: "计划停机"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "30 min"; font.pixelSize: 14; font.bold: true; color: "#9E9E9E" }
                        }
                        Column { spacing: 2
                            Text { text: "MTBF"; font.pixelSize: 9; color: "#81C784" }
                            Text { text: "4.2 h"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Row { spacing: 12
                        Text { text: "瓶颈工位: ST02 装配1"; font.pixelSize: 9; color: "#FFC107"; font.bold: true }
                        Text { text: "设定节拍: 15s"; font.pixelSize: 9; color: "#9E9E9E" }
                    }
                }
            }

            HyTrend {
                x: 10; y: 325
                width: 550; height: 165
                title: "OEE 趋势"
                dataSeries: [
                    {timestamp: "07:00", value: 72.5},
                    {timestamp: "07:30", value: 75.8},
                    {timestamp: "08:00", value: 77.2},
                    {timestamp: "08:30", value: 78.5},
                    {timestamp: "09:00", value: 79.3},
                    {timestamp: "09:30", value: 79.0}
                ]
                currentState: 0
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "紧急", message: "扭矩超差连续3件", timestamp: "2026-05-30 08:40:00", isAcknowledged: false},
                {level: "重要", message: "ST05机器人通讯中断", timestamp: "2026-05-30 08:30:00", isAcknowledged: true}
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
            text: "生产线场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
