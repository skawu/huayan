pragma ComponentBehavior: Bound

/*!
    \qmltype SubstationScene
    \brief Power substation monitoring overview scene (single-line diagram, transformer, feeder).

    Multi-page prototype scene for electrical substation monitoring
    per DL/T 860 (IEC 61850) standards. Displays real-time electrical parameters
    including bus voltage, transformer load, power flow, protection status, and
    feeder status across primary single-line diagram, transformer detail, and
    feeder status pages.

    Pages: Single-Line Diagram (P0) → Transformer Detail (P1) → Feeder Status (P2)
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("substation-scene.json")
    property int currentPage: 0

    /* ----- Data model ----- */

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#0a1020"
    }

    /* ----- Appearance ----- */

    // SceneGraph components
    HySceneTemplate {
        id: sceneLoader
        onSceneLoaded: function(sceneId) {
            console.log("Scene loaded:", sceneId)
            statusText.text = "变电站场景已加载: " + sceneId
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
            statusText.text = "变电站场景渲染完成"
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
        color: "#080e1e"
        z: 10

        Row {
            anchors.centerIn: parent
            spacing: 4

            Repeater {
                model: ["一次接线", "主变详情", "馈线状态"]
                Rectangle {
                    width: 120; height: 24
                    radius: 4
                    color: index === currentPage ? "#0f3a6a" : "#0a1a2a"
                    border.width: 1
                    border.color: index === currentPage ? "#4a9aff" : "#1a2a4a"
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
                            statusText.text = "变电站监控 - " + modelData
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
                          : currentPage === 1 ? pageTransformer
                          : pageFeeder
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 1: Overview — Single-line diagram
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageOverview

        Item {
            id: overviewPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "110kV", value: "118.5", unit: "kV", state: 0},
                    {label: "35kV", value: "36.2", unit: "kV", state: 0},
                    {label: "10kV", value: "10.3", unit: "kV", state: 0},
                    {label: "系统频率", value: "50.02", unit: "Hz", state: 0},
                    {label: "主变负载", value: "68.5", unit: "%", state: 0}
                ]
            }

            // ── Single-line diagram area ──
            Rectangle {
                x: 0; y: 42
                width: parent.width; height: 210
                radius: 8
                color: "#080e1e"
                border.width: 1
                border.color: "#1a2a4a"

                // 110kV Bus
                Rectangle {
                    x: 10; y: 10; width: 130; height: 55; radius: 6
                    color: "#0a1a2a"; border.width: 1; border.color: "#2a5a8a"
                    Text { x: 8; y: 4; text: "110kV Ⅰ母线"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                    Text { x: 8; y: 20; text: "118.5 kV"; font.pixelSize: 14; color: "#81C784"; font.bold: true }
                    Text { x: 8; y: 38; text: "285 A | 50.02 Hz"; font.pixelSize: 8; color: "#9E9E9E" }
                }

                // 220kV Bus
                Rectangle {
                    x: 150; y: 10; width: 130; height: 55; radius: 6
                    color: "#0a1a2a"; border.width: 1; border.color: "#2a5a8a"
                    Text { x: 8; y: 4; text: "220kV 母线"; font.pixelSize: 9; color: "#CE93D8"; font.bold: true }
                    Text { x: 8; y: 20; text: "228.5 kV"; font.pixelSize: 14; color: "#CE93D8"; font.bold: true }
                    Text { x: 8; y: 38; text: "420 A | 50.02 Hz"; font.pixelSize: 8; color: "#9E9E9E" }
                }

                // Main transformer
                Rectangle {
                    x: 290; y: 10; width: 140; height: 90; radius: 8
                    color: "#0a1a2a"; border.width: 2; border.color: "#4a7a9a"
                    Rectangle {
                        x: 35; y: 8; width: 70; height: 40; radius: 4
                        color: "#1a2a4a"
                        Text { anchors.centerIn: parent; text: "⟳"; font.pixelSize: 24; color: "#4A9EFF" }
                    }
                    Text { x: 8; y: 52; text: "#1 主变压器"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                    Text { x: 8; y: 66; text: "OSFPS-240/220"; font.pixelSize: 8; color: "#E0E0E0" }
                    Text { x: 8; y: 78; text: "负载 68.5%"; font.pixelSize: 8; color: "#81C784" }
                }

                // 35kV Bus
                Rectangle {
                    x: 290; y: 108; width: 130; height: 55; radius: 6
                    color: "#0a1a2a"; border.width: 1; border.color: "#2a5a8a"
                    Text { x: 8; y: 4; text: "35kV 母线"; font.pixelSize: 9; color: "#FFA726"; font.bold: true }
                    Text { x: 8; y: 20; text: "36.2 kV"; font.pixelSize: 14; color: "#FFA726"; font.bold: true }
                    Text { x: 8; y: 38; text: "620 A"; font.pixelSize: 8; color: "#9E9E9E" }
                }

                // 10kV Bus
                Rectangle {
                    x: 430; y: 108; width: 130; height: 55; radius: 6
                    color: "#0a1a2a"; border.width: 1; border.color: "#2a5a8a"
                    Text { x: 8; y: 4; text: "10kV 母线"; font.pixelSize: 9; color: "#29B6F6"; font.bold: true }
                    Text { x: 8; y: 20; text: "10.3 kV"; font.pixelSize: 14; color: "#29B6F6"; font.bold: true }
                    Text { x: 8; y: 38; text: "1850 A"; font.pixelSize: 8; color: "#9E9E9E" }
                }

                // Connection lines via Canvas
                Canvas {
                    anchors.fill: parent
                    anchors.margins: 4
                    onPaint: {
                        var ctx = getContext("2d")
                        ctx.clearRect(0, 0, width, height)
                        ctx.strokeStyle = "#2a5a8a"
                        ctx.lineWidth = 2

                        // 110kV -> Main transformer
                        ctx.beginPath(); ctx.moveTo(140, 75); ctx.lineTo(290, 75); ctx.stroke()
                        // 220kV -> Main transformer
                        ctx.beginPath(); ctx.moveTo(280, 75); ctx.lineTo(290, 75); ctx.stroke()
                        // Main transformer -> 35kV
                        ctx.beginPath(); ctx.moveTo(355, 100); ctx.lineTo(355, 108); ctx.stroke()
                        // Main transformer -> 10kV
                        ctx.beginPath(); ctx.moveTo(390, 100); ctx.lineTo(390, 108); ctx.stroke()
                        // Breaker symbols
                        ctx.fillStyle = "#4A9EFF"
                        ctx.beginPath(); ctx.arc(215, 75, 6, 0, 2 * Math.PI); ctx.fill()
                        ctx.beginPath(); ctx.arc(265, 75, 6, 0, 2 * Math.PI); ctx.fill()
                    }
                }

                // Legend
                Text { x: 10; y: 180; text: "⚡ 110kV/220kV 进线 → #1 主变 → 35kV/10kV 出线"; font.pixelSize: 8; color: "#616161" }
            }

            // ── Power parameters ──
            HyPanel {
                x: 0; y: 258
                width: parent.width * 0.48; height: 100
                title: "功率参数"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "有功功率", value: "42.5 MW", color: "#81C784"},
                            {label: "无功功率", value: "18.2 Mvar", color: "#FFA726"},
                            {label: "功率因数", value: "0.92", color: "#4A9EFF"}
                        ]
                        Rectangle {
                            width: 270; height: 20; radius: 3; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 100; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── DC system ──
            HyPanel {
                x: parent.width * 0.5; y: 258
                width: parent.width * 0.48; height: 100
                title: "直流系统"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "直流母线电压", value: "220 V", color: "#81C784"},
                            {label: "直流电流", value: "15 A", color: "#4A9EFF"},
                            {label: "UPS 状态", value: "正常", color: "#4CAF50"}
                        ]
                        Rectangle {
                            width: 270; height: 20; radius: 3; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 100; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Bottom alarm + trend ──
            HyAlarmBar {
                x: 0; y: 366
                width: parent.width * 0.55; height: 110
                alarms: [
                    {level: "重要", message: "GIS SF6压力0.52MPa 接近告警", timestamp: "2026-05-30 16:15:00", isAcknowledged: false},
                    {level: "一般", message: "110kV母线电压偏差+3.2%", timestamp: "2026-05-30 16:00:00", isAcknowledged: true},
                    {level: "一般", message: "直流母线电压220V 正常", timestamp: "2026-05-30 15:50:00", isAcknowledged: true}
                ]
            }

            HyTrend {
                x: parent.width * 0.57; y: 366
                width: parent.width * 0.43; height: 110
                title: "功率趋势 MW"
                dataSeries: [
                    {timestamp: "15:30", value: 38.2},
                    {timestamp: "15:40", value: 40.5},
                    {timestamp: "15:50", value: 41.8},
                    {timestamp: "16:00", value: 42.1},
                    {timestamp: "16:10", value: 42.5},
                    {timestamp: "16:20", value: 42.3}
                ]
                currentState: 0
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 2: Transformer Detail
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageTransformer

        Item {
            id: transformerPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "负载率", value: "68.5", unit: "%", state: 0},
                    {label: "油温", value: "58.1", unit: "℃", state: 0},
                    {label: "绕组温度", value: "62.3", unit: "℃", state: 0},
                    {label: "OLTC 档位", value: "9", unit: "", state: 0},
                    {label: "油位", value: "72", unit: "%", state: 0}
                ]
            }

            HyPanel {
                x: 0; y: 42; width: parent.width; height: 140
                title: "#1 主变压器  OSFPS-240000/220"; statusState: 0
                Row {
                    x: 10; y: 35; spacing: 10
                    HyGauge { width: 90; height: 90; value: 68.5; label: "负载"; unit: "%"; alarmHigh: 100; warnHigh: 80; currentState: 0 }
                    HyGauge { width: 90; height: 90; value: 58.1; label: "油温"; unit: "℃"; alarmHigh: 85; warnHigh: 75; currentState: 0 }
                    HyGauge { width: 90; height: 90; value: 62.3; label: "绕组"; unit: "℃"; alarmHigh: 105; warnHigh: 85; currentState: 0 }
                    HyGauge { width: 90; height: 90; value: 118.5; label: "高压"; unit: "kV"; alarmHigh: 126; warnHigh: 121; currentState: 0 }
                }
            }

            // ── Electrical parameters ──
            HyPanel {
                x: 0; y: 188
                width: parent.width * 0.48; height: 180
                title: "电气量"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 5
                    Text { text: "高压侧 (220kV)"; font.pixelSize: 9; color: "#4A9EFF"; font.bold: true }
                    Repeater {
                        model: [
                            "Uab=228.3  Ubc=229.1  Uca=227.8 kV",
                            "Ia=623.4  Ib=618.9  Ic=626.1 A",
                            "P=232.5MW  Q=45.2Mvar  cosφ=0.981"
                        ]
                        Text { text: modelData; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                    Item { width: 1; height: 6 }
                    Text { text: "中压侧 (110kV)"; font.pixelSize: 9; color: "#FFA726"; font.bold: true }
                    Repeater {
                        model: [
                            "Uab=114.8  Ubc=115.2  Uca=114.6 kV",
                            "Ia=512.3  Ib=508.7  Ic=514.1 A",
                            "P=88.3MW  Q=18.6Mvar  cosφ=0.978"
                        ]
                        Text { text: modelData; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                    Item { width: 1; height: 6 }
                    Text { text: "低压侧 (10kV)"; font.pixelSize: 9; color: "#29B6F6"; font.bold: true }
                    Repeater {
                        model: [
                            "Uab=10.51  Ubc=10.49  Uca=10.52 kV",
                            "Ia=1280  Ib=1275  Ic=1284 A",
                            "P=19.8MW  Q=6.2Mvar  cosφ=0.954"
                        ]
                        Text { text: modelData; font.pixelSize: 8; color: "#E0E0E0" }
                    }
                }
            }

            // ── Non-electrical parameters ──
            HyPanel {
                x: parent.width * 0.5; y: 188
                width: parent.width * 0.48; height: 180
                title: "非电气量 & OLTC"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "油位", value: "72%", st: 0},
                            {label: "OLTC 档位", value: "9/17 (额定档)", st: 0},
                            {label: "局放 (UHF)", value: "45 pC", st: 0},
                            {label: "铁芯接地", value: "12.5 mA", st: 0},
                            {label: "夹件接地", value: "8.7 mA", st: 0},
                            {label: "瓦斯继电器", value: "未动作", st: 0}
                        ]
                        Rectangle {
                            width: 270; height: 22; radius: 4; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 100; text: modelData.label; font.pixelSize: 9; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.st === 2 ? "#F44336" : "#81C784"; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Protection status ──
            HyPanel {
                x: 0; y: 375
                width: parent.width * 0.48; height: 100
                title: "保护状态"
                statusState: 0

                Grid {
                    x: 10; y: 35; columns: 2; spacing: 6
                    Repeater {
                        model: [
                            {name: "差动保护", st: "投入", color: "#4CAF50"},
                            {name: "重瓦斯", st: "投入", color: "#4CAF50"},
                            {name: "轻瓦斯", st: "投入", color: "#4CAF50"},
                            {name: "过负荷", st: "投入", color: "#4CAF50"},
                            {name: "高压后备", st: "投入", color: "#4CAF50"},
                            {name: "中压后备", st: "投入", color: "#4CAF50"}
                        ]
                        Rectangle {
                            width: 130; height: 20; radius: 3; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 3; spacing: 4
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.name; font.pixelSize: 8; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.st; font.pixelSize: 8; color: modelData.color; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Cooler status ──
            HyPanel {
                x: parent.width * 0.5; y: 375
                width: parent.width * 0.48; height: 100
                title: "冷却器状态"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {name: "主用冷却器", st: "2 台运行", color: "#4CAF50"},
                            {name: "辅助冷却器", st: "1 台运行", color: "#FFA726"},
                            {name: "备用冷却器", st: "停止", color: "#9E9E9E"}
                        ]
                        Rectangle {
                            width: 270; height: 20; radius: 3; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 3; spacing: 4
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.name; font.pixelSize: 8; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.st; font.pixelSize: 8; color: modelData.color; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }
        }
    }

    // ═══════════════════════════════════════════════════════════════
    // Page 3: Feeder Status
    // ═══════════════════════════════════════════════════════════════
    Component {
        id: pageFeeder

        Item {
            id: feederPage

            HySummaryStrip {
                x: 0; y: 0
                width: parent.width; height: 36
                metrics: [
                    {label: "馈线 #1", value: "运行", unit: "320A", state: 0},
                    {label: "馈线 #2", value: "运行", unit: "280A", state: 0},
                    {label: "馈线 #3", value: "备用", unit: "0A", state: 3},
                    {label: "电容器", value: "运行", unit: "", state: 0},
                    {label: "功率因数", value: "0.92", unit: "", state: 0}
                ]
            }

            // ── Feeder cards ──
            HyPanel {
                x: 0; y: 42
                width: parent.width; height: 145
                title: "10kV 馈线状态"
                statusState: 0

                Row {
                    x: 10; y: 35; spacing: 10
                    Repeater {
                        model: [
                            {id: "馈线 #1", voltage: "10kV", status: "运行", current: "320A", st: 0},
                            {id: "馈线 #2", voltage: "10kV", status: "运行", current: "280A", st: 0},
                            {id: "馈线 #3", voltage: "10kV", status: "备用", current: "0A", st: 3},
                            {id: "馈线 #4", voltage: "10kV", status: "运行", current: "350A", st: 0}
                        ]
                        Rectangle {
                            width: 135; height: 85; radius: 8
                            color: "#0a1a2a"; border.width: 1; border.color: modelData.st === 2 ? "#F44336" : modelData.st === 3 ? "#FFA726" : "#2a5a8a"
                            Column {
                                x: 8; y: 6; spacing: 4
                                Text { text: modelData.id; font.pixelSize: 10; color: "#4A9EFF"; font.bold: true }
                                HyStatusLight {
                                    state: modelData.st === 0 ? "normal" : modelData.st === 3 ? "warning" : "alarm"
                                    dotSize: 8
                                }
                                Text { text: modelData.voltage; font.pixelSize: 8; color: "#9E9E9E" }
                                Row {
                                    spacing: 6
                                    Text { text: modelData.status; font.pixelSize: 9; color: modelData.st === 0 ? "#4CAF50" : modelData.st === 3 ? "#FFA726" : "#F44336"; font.bold: true }
                                    Text { text: modelData.current; font.pixelSize: 9; color: "#81C784" }
                                }
                            }
                        }
                    }
                }
            }

            // ── Capacitor bank ──
            HyPanel {
                x: 0; y: 193
                width: parent.width * 0.48; height: 140
                title: "电容器组"
                statusState: 0

                Rectangle {
                    x: 10; y: 35; width: 70; height: 50; radius: 8
                    color: "#1a3a2a"; border.width: 1; border.color: "#4CAF50"
                    Text { anchors.centerIn: parent; text: "运行"; font.pixelSize: 12; color: "#4CAF50"; font.bold: true }
                }

                Column {
                    x: 90; y: 35; spacing: 4
                    Text { text: "TBB10-5010"; font.pixelSize: 10; color: "#81C784" }
                    Text { text: "5010 kvar 已投入"; font.pixelSize: 9; color: "#E0E0E0" }
                    Text { text: "功率因数 0.92"; font.pixelSize: 9; color: "#FFD43B" }
                    Text { text: "串联电抗 6%"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // ── SVG/SVC status ──
            HyPanel {
                x: parent.width * 0.5; y: 193
                width: parent.width * 0.48; height: 140
                title: "SVG 无功补偿"
                statusState: 0

                Column {
                    x: 10; y: 35; spacing: 6
                    Repeater {
                        model: [
                            {label: "运行状态", value: "运行", color: "#4CAF50"},
                            {label: "无功输出", value: "+8.5 Mvar", color: "#4A9EFF"},
                            {label: "调节范围", value: "-15 ~ +20 Mvar", color: "#E0E0E0"},
                            {label: "IGBT 温度", value: "42.5℃", color: "#81C784"}
                        ]
                        Rectangle {
                            width: 270; height: 20; radius: 3; color: "#0a1420"
                            Row {
                                anchors.fill: parent; anchors.margins: 4
                                Text { width: 80; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── DC system details ──
            HyPanel {
                x: 0; y: 340
                width: parent.width; height: 100
                title: "直流系统 & 站用电"
                statusState: 0

                Row {
                    x: 10; y: 35; spacing: 12
                    Repeater {
                        model: [
                            {label: "直流母线", val: "220 V", color: "#81C784"},
                            {label: "充电电流", val: "15 A", color: "#4A9EFF"},
                            {label: "绝缘电阻", val: "> 50 kΩ", color: "#4CAF50"},
                            {label: "电池容量", val: "85%", color: "#FFA726"},
                            {label: "UPS", val: "正常", color: "#4CAF50"}
                        ]
                        Rectangle {
                            width: 105; height: 48; radius: 6; color: "#0a1a2a"; border.width: 1; border.color: "#1a2a4a"
                            Column {
                                anchors.centerIn: parent; spacing: 3
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.label; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.val; font.pixelSize: 12; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Feeder trend ──
            HyTrend {
                x: 0; y: 448
                width: parent.width; height: 50
                title: "馈线总电流 (A)"
                dataSeries: [
                    {timestamp: "15:30", value: 580},
                    {timestamp: "15:40", value: 595},
                    {timestamp: "15:50", value: 610},
                    {timestamp: "16:00", value: 600},
                    {timestamp: "16:10", value: 605},
                    {timestamp: "16:20", value: 600}
                ]
                currentState: 0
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
            text: "变电站场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
