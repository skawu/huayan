pragma ComponentBehavior: Bound

/*!
    \qmltype TunnelScene
    \brief Transportation tunnel environmental monitoring scene.

    Multi-page prototype scene for tunnel monitoring covering environmental sensors
    (CO/VI, visibility, wind speed), fire detection, traffic signals, and CCTV status
    across overview, process, and detail pages.

    Pages: Overview (P0) → Process (P1) → Detail (P2)
    Data source: mock/tunnel-scene.json
*/

import QtQuick
import "../../../../../shared/qml/components/base"
import "../../../../../shared/qml/components/display"
import "../../../../../shared/qml/components/alarm"
import "../../../../../shared/qml/components/equipment"
import "../../../../../shared/qml/components/process"
import "../../../../../shared/qml/components/video"
import "../../../../../shared/qml/components/state"
import "../../../../../src/SceneGraph"

Item {
    id: root
    width: 640
    height: 600

    /* ----- Data model ----- */
    readonly property string sceneJsonPath: Qt.resolvedUrl("tunnel-scene.json")
    property int currentPage: 0  // 0=Overview, 1=Process, 2=Detail

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

    /* ----- Data loading ----- */
    // SceneGraph components
    SceneTemplate {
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

    SceneInstance {
        id: sceneInstance
        onInstanceReady: { console.log("Instance ready") }
    }

    SceneDataBinder {
        id: dataBinder
    }

    SceneRenderer {
        id: sceneRenderer
        onRenderComplete: {
            console.log("Render complete")
            statusText.text = "场景渲染完成"
        }
    }

    /* ----- Page navigation ----- */
    // ── Page Navigation ──
    Item {
        x: 30; y: 8
        width: 580; height: 28

        Row {
            spacing: 4
            Repeater {
                model: [
                    {label: "总览", page: 0},
                    {label: "子系统", page: 1},
                    {label: "设备详情", page: 2}
                ]
                delegate: Rectangle {
                    width: 80; height: 24; radius: 4
                    color: currentPage === modelData.page ? "#5a4a3a" : "#1a1a2e"
                    border.width: 1
                    border.color: currentPage === modelData.page ? "#8a7a5a" : "#2a3a55"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        font.pixelSize: 11
                        color: currentPage === modelData.page ? "#FFFFFF" : "#9E9E9E"
                    }
                    MouseArea {
                        anchors.fill: parent
                        onClicked: currentPage = modelData.page
                    }
                }
            }
        }
    }

    // ══════════════════════════════════════════════════════════════
    // PAGE 0 — Overview (Tunnel cross-section + environment)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 0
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

    // ══════════════════════════════════════════════════════════════
    // PAGE 1 — Subsystems (Fan groups, lighting, traffic signals)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 1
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

    // ══════════════════════════════════════════════════════════════
    // PAGE 2 — Detail (FAS, DTS, traffic, equipment detail)
    // ══════════════════════════════════════════════════════════════
    Item {
        visible: currentPage === 2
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

    // ── Page indicator dots ──
    Row {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 28
        spacing: 6

        Repeater {
            model: 3
            delegate: Rectangle {
                width: 8; height: 8; radius: 4
                color: currentPage === index ? "#8a7a5a" : "#3a3a3a"
                border.width: 1
                border.color: currentPage === index ? "#b09a7a" : "#555555"
            }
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
            text: "隧道监控场景就绪 | 总览"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    // Update status text on page change
    onCurrentPageChanged: {
        var pages = ["总览", "子系统", "设备详情"]
        statusText.text = "隧道监控场景就绪 | " + pages[currentPage]
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
