pragma ComponentBehavior: Bound

/*!
    \qmltype ProductionLineScene
    \brief Steel production line monitoring overview scene (BF-BOF-LF-RH-CCM).

    Multi-page prototype scene for steelmaking process flow monitoring
    covering the complete hot end from blast furnace to continuous casting.
    Displays real-time production parameters, energy consumption, and utility
    status across process overview, energy monitoring, and utility status pages.

    Pages: Process Overview (P0) → Energy Monitoring (P1) → Utility Status (P2)
    Data source: mock/data.json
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("production-line-scene.json")
    property int currentPage: 0

    /* ----- Data model ----- */

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#1a1a2e"
    }

    /* ----- Appearance ----- */

    // SceneGraph components
    HySceneTemplate {
        id: sceneLoader
        onSceneLoaded: function(sceneId) {
            console.log("Scene loaded:", sceneId)
            statusText.text = "生产线场景已加载: " + sceneId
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
            statusText.text = "生产线场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */

    // ── Navigation bar ──
    Rectangle {
        id: navBar
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: 32
        color: "#0f1628"
        z: 10

        Row {
            anchors.centerIn: parent
            spacing: 4

            Repeater {
                model: ["流程总览", "能源监控", "公辅状态"]
                Rectangle {
                    width: 120; height: 24
                    radius: 4
                    color: index === currentPage ? "#1a5a8a" : "#1a2a3a"
                    border.width: 1
                    border.color: index === currentPage ? "#4a9aff" : "#2a3a5a"
                    Text {
                        anchors.centerIn: parent
                        text: modelData
                        font.pixelSize: 11
                        color: index === currentPage ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            currentPage = index
                            statusText.text = "生产线监控 - " + modelData
                        }
                    }
                }
            }
        }
    }

    // ── Page area ──
    Item {
        id: pageArea
        anchors.top: navBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 28

        Loader {
            id: pageLoader
            anchors.fill: parent
            anchors.margins: 8
            sourceComponent: currentPage === 0 ? pageOverview
                          : currentPage === 1 ? pageEnergy
                          : pageUtility
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 1: Overview — BF-BOF-LF-RH-CCM flow
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageOverview

        Item {
            id: overviewPage

            // Summary strip
            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "本班产量", value: "4800", unit: "t", state: 0},
                    {label: "日累计", value: "12850", unit: "t", state: 0},
                    {label: "OEE", value: "86.5", unit: "%", state: 0},
                    {label: "废品率", value: "0.8", unit: "%", state: 0},
                    {label: "冶炼周期", value: "32.4", unit: "min", state: 0}
                ]
            }

            // ── Process flow diagram ──
            Rectangle {
                x: 0; y: 42
                width: parent.width; height: 220
                radius: 8
                color: "#0f1628"
                border.width: 1
                border.color: "#1a2a4a"

                // Flow arrows canvas
                Canvas {
                    anchors.fill: parent
                    anchors.margins: 8
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.strokeStyle = "#2a5a8a"
                        ctx.lineWidth = 2
                        var flowX = [85, 195, 305, 415, 525]
                        for (var i = 0; i < flowX.length - 1; i++) {
                            var sx = flowX[i] + 35
                            var sy = 85
                            var ex = flowX[i + 1] - 35
                            ctx.beginPath()
                            ctx.moveTo(sx, sy)
                            ctx.lineTo(ex, sy)
                            ctx.moveTo(ex - 6, sy - 4)
                            ctx.lineTo(ex, sy)
                            ctx.lineTo(ex - 6, sy + 4)
                            ctx.stroke()
                        }
                    }
                }

                // BF
                Rectangle {
                    x: 15; y: 25; width: 70; height: 120
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "高炉\nBF"; font.pixelSize: 11; color: "#FFD43B"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Column { x: 5; y: 55; spacing: 2
                        Text { text: "1500℃"; font.pixelSize: 8; color: "#FF9800" }
                        Text { text: "[Si]0.45%"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "风量5200"; font.pixelSize: 8; color: "#4A9EFF" }
                    }
                    Rectangle { x: 15; y: 95; width: 40; height: 16; radius: 3; color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                // BOF
                Rectangle {
                    x: 110; y: 25; width: 70; height: 120
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "转炉\nBOF"; font.pixelSize: 11; color: "#CE93D8"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Column { x: 5; y: 55; spacing: 2
                        Text { text: "1650℃"; font.pixelSize: 8; color: "#FF9800" }
                        Text { text: "[C]0.05%"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "氧流38000"; font.pixelSize: 8; color: "#4A9EFF" }
                    }
                    Rectangle { x: 15; y: 95; width: 40; height: 16; radius: 3; color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "吹炼"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                // LF
                Rectangle {
                    x: 215; y: 25; width: 70; height: 120
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "LF\n精炼"; font.pixelSize: 11; color: "#29B6F6"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Column { x: 5; y: 55; spacing: 2
                        Text { text: "1580℃"; font.pixelSize: 8; color: "#FF9800" }
                        Text { text: "电流28.5kA"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "升温中"; font.pixelSize: 8; color: "#FFA726" }
                    }
                    Rectangle { x: 15; y: 95; width: 40; height: 16; radius: 3; color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "精炼"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                // RH
                Rectangle {
                    x: 320; y: 25; width: 70; height: 120
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "RH\n真空"; font.pixelSize: 11; color: "#AB47BC"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Column { x: 5; y: 55; spacing: 2
                        Text { text: "0.8mbar"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "循环150"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "目标[H]<2"; font.pixelSize: 8; color: "#FFA726" }
                    }
                    Rectangle { x: 15; y: 95; width: 40; height: 16; radius: 3; color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "处理"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }
                // CCM
                Rectangle {
                    x: 425; y: 25; width: 70; height: 120
                    radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#4a6a8a"
                    Text { anchors.centerIn: parent; text: "连铸\nCCM"; font.pixelSize: 11; color: "#FF7043"; font.bold: true; horizontalAlignment: Text.AlignHCenter }
                    Column { x: 5; y: 55; spacing: 2
                        Text { text: "拉速1.2"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "液位750mm"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "200×1600"; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                    Rectangle { x: 15; y: 95; width: 40; height: 16; radius: 3; color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                        Text { anchors.centerIn: parent; text: "浇注"; font.pixelSize: 8; color: "#4CAF50" }
                    }
                }

                // Legend
                Text {
                    x: 15; y: 158
                    text: "BF → BOF → LF → RH → CCM  |  冶炼周期 32.4 min"
                    font.pixelSize: 8; color: "#616161"
                }
            }

            // ── Bottom: Key KPI ──
            HyPanel {
                x: 0; y: 270
                width: parent.width * 0.48; height: 120
                title: "当班生产报告"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "冶炼周期", value: "32.4 min"},
                            {label: "出钢间隔", value: "38.6 min"},
                            {label: "铸坯收得率", value: "97.8%"},
                            {label: "质量合格率", value: "99.2%"}
                        ]
                        Rectangle {
                            width: 270; height: 18; radius: 3; color: "#0f1628"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 120; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: "#81C784"; font.bold: true }
                            }
                        }
                    }
                }
            }

            HyPanel {
                x: parent.width * 0.5; y: 270
                width: parent.width * 0.48; height: 120
                title: "本班统计"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "本班炉数", value: "12 炉"},
                            {label: "合格坯", value: "3506 t"},
                            {label: "废品", value: "12 t"},
                            {label: "改判", value: "35 t"}
                        ]
                        Rectangle {
                            width: 270; height: 18; radius: 3; color: "#0f1628"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 120; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: "#FFD43B"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Alert strip ──
            HyAlarmBar {
                x: 0; y: 398
                width: parent.width; height: 80
                alarms: [
                    {level: "重要", message: "RH真空度 0.8mbar 正常", timestamp: "2026-05-30 08:30:00", isAcknowledged: true},
                    {level: "一般", message: "中间罐液位 42t 正常", timestamp: "2026-05-30 08:25:00", isAcknowledged: true},
                    {level: "一般", message: "连铸拉速 1.2m/min 稳定", timestamp: "2026-05-30 08:20:00", isAcknowledged: true}
                ]
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 2: Energy Monitoring
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageEnergy

        Item {
            id: energyPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "综合能耗", value: "385", unit: "kWh/t", state: 0},
                    {label: "氧气流量", value: "6500", unit: "Nm³/h", state: 0},
                    {label: "氮气流量", value: "4200", unit: "Nm³/h", state: 0},
                    {label: "氩气流量", value: "850", unit: "Nm³/h", state: 0},
                    {label: "压缩空气", value: "280", unit: "Nm³/min", state: 0}
                ]
            }

            // ── Steam system ──
            HyPanel {
                x: 0; y: 42
                width: parent.width * 0.48; height: 150
                title: "蒸汽系统"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 8
                    Repeater {
                        model: [
                            {label: "高压蒸汽", value: "3.8 MPa", color: "#FF7043"},
                            {label: "中压蒸汽", value: "1.2 MPa", color: "#FFA726"},
                            {label: "低压蒸汽", value: "0.4 MPa", color: "#FFD43B"}
                        ]
                        Rectangle {
                            width: 270; height: 30; radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 8
                                Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.value; font.pixelSize: 11; color: modelData.color; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Gas/Utility ──
            HyPanel {
                x: parent.width * 0.5; y: 42
                width: parent.width * 0.48; height: 150
                title: "工业气体"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 8
                    Repeater {
                        model: [
                            {label: "氧气 (O₂)", value: "6500 Nm³/h", color: "#4A9EFF"},
                            {label: "氮气 (N₂)", value: "4200 Nm³/h", color: "#81C784"},
                            {label: "氩气 (Ar)", value: "850 Nm³/h", color: "#CE93D8"}
                        ]
                        Rectangle {
                            width: 270; height: 30; radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 8
                                Rectangle { width: 8; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.value; font.pixelSize: 11; color: modelData.color; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Energy consumption breakdown ──
            HyPanel {
                x: 0; y: 200
                width: parent.width; height: 140
                title: "能耗构成 (kWh/t)"
                statusState: 0

                Row {
                    x: 10; y: 35; spacing: 12
                    Repeater {
                        model: [
                            {label: "电力", val: 180, max: 400, color: "#4A9EFF"},
                            {label: "煤气", val: 95, max: 400, color: "#FF7043"},
                            {label: "蒸汽", val: 55, max: 400, color: "#FFA726"},
                            {label: "氧气", val: 35, max: 400, color: "#29B6F6"},
                            {label: "氮气", val: 20, max: 400, color: "#81C784"}
                        ]
                        Column {
                            spacing: 6
                            Rectangle {
                                width: 60; height: 85; radius: 4; color: "#1a2a3a"
                                Column {
                                    anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
                                    Rectangle {
                                        width: 44; height: (modelData.val / modelData.max) * 70
                                        radius: 3; color: modelData.color
                                    }
                                }
                            }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                            Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.val + ""; font.pixelSize: 9; color: modelData.color; font.bold: true }
                        }
                    }
                }
            }

            // ── Energy trend ──
            HyTrend {
                x: 0; y: 345
                width: parent.width; height: 80
                title: "能耗趋势 (kWh/t)"
                dataSeries: [
                    {timestamp: "07:00", value: 382},
                    {timestamp: "07:30", value: 388},
                    {timestamp: "08:00", value: 385},
                    {timestamp: "08:30", value: 380},
                    {timestamp: "09:00", value: 386},
                    {timestamp: "09:30", value: 385}
                ]
                currentState: 0
            }

            // ── Alarm ──
            HyAlarmBar {
                x: 0; y: 430
                width: parent.width; height: 45
                alarms: [
                    {level: "一般", message: "能耗水平正常 385 kWh/t", timestamp: "2026-05-30 09:30:00", isAcknowledged: true}
                ]
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 3: Utility Status
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageUtility

        Item {
            id: utilityPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "线状态", value: "运行中", unit: "", state: 0},
                    {label: "CCM状态", value: "浇注中", unit: "", state: 0},
                    {label: "连浇炉数", value: "3", unit: "炉", state: 0},
                    {label: "小时产量", value: "1250", unit: "t/h", state: 0},
                    {label: "OEE", value: "86.5", unit: "%", state: 0}
                ]
            }

            // ── Equipment status grid ──
            HyPanel {
                x: 0; y: 42
                width: parent.width * 0.48; height: 200
                title: "设备状态"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 8

                    Repeater {
                        model: [
                            {name: "高炉 (BF)", status: "运行", state: 0},
                            {name: "转炉 (BOF)", status: "吹炼", state: 0},
                            {name: "LF 精炼炉", status: "精炼", state: 0},
                            {name: "RH 真空脱气", status: "处理", state: 0},
                            {name: "连铸机 (CCM)", status: "浇注", state: 0}
                        ]
                        Rectangle {
                            width: 270; height: 30; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 8
                                HyStatusLight {
                                    anchors.verticalCenter: parent.verticalCenter
                                    state: modelData.state === 2 ? "alarm" : modelData.state === 3 ? "warning" : "normal"
                                    dotSize: 10
                                }
                                Text { width: 110; text: modelData.name; font.pixelSize: 10; color: "#E0E0E0"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.status; font.pixelSize: 10; color: modelData.state === 2 ? "#F44336" : modelData.state === 3 ? "#FFA726" : "#4CAF50"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Utility system indicators ──
            HyPanel {
                x: parent.width * 0.5; y: 42
                width: parent.width * 0.48; height: 200
                title: "公辅系统"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 8

                    Repeater {
                        model: [
                            {name: "除尘系统", status: "运行", st: 0},
                            {name: "水处理", status: "循环", st: 0},
                            {name: "制氧站", status: "运行", st: 0},
                            {name: "煤气回收", status: "运行", st: 2},
                            {name: "变电站", status: "供电", st: 0}
                        ]
                        Rectangle {
                            width: 270; height: 30; radius: 6
                            color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 8
                                HyStatusLight {
                                    anchors.verticalCenter: parent.verticalCenter
                                    state: modelData.st === 2 ? "alarm" : modelData.st === 3 ? "warning" : "normal"
                                    dotSize: 10
                                }
                                Text { width: 110; text: modelData.name; font.pixelSize: 10; color: "#E0E0E0"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.status; font.pixelSize: 10; color: modelData.st === 2 ? "#F44336" : modelData.st === 3 ? "#FFA726" : "#4CAF50"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Process parameters ──
            HyPanel {
                x: 0; y: 250
                width: parent.width; height: 120
                title: "工艺参数"
                statusState: 0

                Grid {
                    x: 10; y: 35; columns: 3; spacing: 8

                    Repeater {
                        model: [
                            {label: "铁水温度", value: "1500℃", st: 0},
                            {label: "铁水 [Si]", value: "0.45%", st: 0},
                            {label: "终点 [C]", value: "0.05%", st: 0},
                            {label: "出钢温度", value: "1650℃", st: 0},
                            {label: "LF 温度", value: "1580℃", st: 0},
                            {label: "RH 真空", value: "0.8 mbar", st: 0}
                        ]
                        Rectangle {
                            width: 180; height: 32; radius: 4; color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Row {
                                anchors.fill: parent; anchors.margins: 6; spacing: 4
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.value; font.pixelSize: 10; color: modelData.st === 2 ? "#F44336" : "#81C784"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Production metrics ──
            HyPanel {
                x: 0; y: 378
                width: parent.width; height: 100
                title: "生产指标"
                statusState: 0

                Row {
                    x: 10; y: 35; spacing: 12
                    Repeater {
                        model: [
                            {label: "小时产量", value: "1250 t/h"},
                            {label: "当班产量", value: "4800 t"},
                            {label: "日累计", value: "12850 t"},
                            {label: "废品率", value: "0.8%"}
                        ]
                        Rectangle {
                            width: 135; height: 48; radius: 6; color: "#1a2a3a"; border.width: 1; border.color: "#2a3a5a"
                            Column {
                                anchors.centerIn: parent; spacing: 3
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.value; font.pixelSize: 13; color: "#4CAF50"; font.bold: true }
                            }
                        }
                    }
                }
            }
        }
    }

    /* ----- Status bar ----- */

    // ── Status bar ──
    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        width: 300; height: 24
        radius: 4
        color: "#1a1a1a"
        Text {
            id: statusText
            anchors.centerIn: parent
            text: "生产线监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
