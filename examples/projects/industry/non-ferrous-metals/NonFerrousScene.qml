pragma ComponentBehavior: Bound

/*!
    \qmltype NonFerrousScene
    \brief Non-ferrous metals smelting and electrolysis monitoring scene.

    Multi-page prototype scene for copper/aluminum metallurgy covering aluminum electrolysis
    cell matrix (series current, voltage, current efficiency, anode effect management),
    copper flash smelting and PS converter, and high-pressure digestion (Bayer process)
    across electrolysis, process, and anode effect pages.

    Pages: Electrolysis Cell (P0) → Cu/Al Process (P1) → Anode Effect (P2)
    Data source: mock/non-ferrous-scene.json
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
    readonly property string sceneJsonPath: Qt.resolvedUrl("non-ferrous-scene.json")
    property int currentPage: 0

    /* ----- Appearance ----- */
    // Background
    Rectangle {
        anchors.fill: parent
        color: "#1e1a2a"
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
            model: ["电解", "工艺", "效应"]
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
                {label: "系列电流", value: "320", unit: "kA", state: 0},
                {label: "系列电压", value: "1150", unit: "V", state: 0},
                {label: "槽平均电压", value: "4.12", unit: "V", state: 0},
                {label: "电流效率", value: "94.2", unit: "%", state: 0},
                {label: "效应系数", value: "0.15", unit: "/槽·日", state: 0}
            ]
        }

        // ══════════ PAGE 0: ELECTROLYSIS CELL ══════════
        Item {
            visible: currentPage === 0
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Cell matrix overview
            HyPanel {
                x: 10; y: 5
                width: 320; height: 240
                title: "电解槽矩阵 #1-#24"
                statusState: 0

                Column {
                    x: 10; y: 35
                    spacing: 3

                    // Grid label
                    Row {
                        spacing: 3; x: 20
                        Repeater {
                            model: ["1","2","3","4","5","6","7","8"]
                            Text { text: modelData; font.pixelSize: 6; color: "#616161"; width: 18; horizontalAlignment: Text.AlignHCenter }
                        }
                    }

                    Repeater {
                        model: [
                            {row: "A", cells: [0,0,0,0,1,0,0,0]},
                            {row: "B", cells: [0,0,0,0,0,0,0,0]},
                            {row: "C", cells: [2,0,0,0,0,0,1,0]},
                            {row: "D", cells: [0,0,0,0,0,0,0,0]},
                            {row: "E", cells: [0,0,1,0,0,0,0,0]},
                            {row: "F", cells: [0,0,0,0,0,0,0,0]},
                            {row: "G", cells: [0,0,0,0,0,2,0,0]},
                            {row: "H", cells: [0,1,0,0,0,0,0,0]}
                        ]
                        Row {
                            spacing: 3
                            Text { text: modelData.row; font.pixelSize: 6; color: "#9E9E9E"; width: 12 }
                            Repeater {
                                model: modelData.cells
                                Rectangle {
                                    width: 18; height: 18; radius: 2
                                    color: modelData === 0 ? "#1a3a2a" : modelData === 1 ? "#FFC107" : "#F44336"
                                    border.width: 0.5
                                    border.color: modelData === 0 ? "#2a4a3a" : modelData === 1 ? "#FFD43B" : "#F44336"
                                }
                            }
                        }
                    }

                    Row {
                        x: 12; spacing: 12
                        Text { text: "● 正常"; font.pixelSize: 7; color: "#4CAF50" }
                        Rectangle { width: 10; height: 10; radius: 2; color: "#FFC107"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "预警"; font.pixelSize: 7; color: "#FFC107" }
                        Rectangle { width: 10; height: 10; radius: 2; color: "#F44336"; anchors.verticalCenter: parent.verticalCenter }
                        Text { text: "效应"; font.pixelSize: 7; color: "#F44336" }
                    }
                }
            }

            // Cell detail
            HyPanel {
                x: 345; y: 5
                width: 215; height: 240
                title: "槽 #A5 详情"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 16
                        Column { spacing: 2
                            Text { text: "槽电压"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "4.12 V"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                        Column { spacing: 2
                            Text { text: "电解质温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "958℃"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                        }
                    }
                    Text { text: "分子比: 2.45"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "Al₂O₃浓度: 2.8%"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "铝液高度: 22 cm"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "极距: 4.5 cm"; font.pixelSize: 8; color: "#9E9E9E" }
                    Row { spacing: 8
                        Rectangle { width: 14; height: 14; radius: 3; color: "#4CAF50"; Text { anchors.centerIn: parent; text: "正常"; font.pixelSize: 6; color: "#FFF" } }
                        Text { text: "出铝周期: 28h"; font.pixelSize: 8; color: "#9E9E9E" }
                    }
                }
            }

            // Series overview
            HyPanel {
                x: 10; y: 255
                width: 550; height: 150
                title: "系列运行参数"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6

                    Row {
                        spacing: 30
                        Column { spacing: 2
                            Text { text: "系列电流"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "320.5 kA"; font.pixelSize: 18; font.bold: true; color: "#4CAF50" }
                        }
                        Column { spacing: 2
                            Text { text: "系列电压"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1150 V"; font.pixelSize: 18; font.bold: true; color: "#4A9EFF" }
                        }
                        Column { spacing: 2
                            Text { text: "系列功率"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "368 MW"; font.pixelSize: 18; font.bold: true; color: "#FFA726" }
                        }
                    }

                    Row { spacing: 20
                        Text { text: "效应槽: 3/192"; font.pixelSize: 8; color: "#F44336" }
                        Text { text: "电流效率: 94.2%"; font.pixelSize: 8; color: "#81C784" }
                        Text { text: "直流电耗: 12,850 kWh/t·Al"; font.pixelSize: 8; color: "#4A9EFF" }
                        Text { text: "效应系数: 0.15"; font.pixelSize: 8; color: "#FFC107" }
                    }
                }
            }

            // Alarm
            HyAlarmBar {
                x: 10; y: 415
                width: 550; height: 75
                alarms: [
                    {level: "紧急", message: "槽 #A5 阳极效应 电压8.2V", timestamp: "2026-05-30 08:45:00", isAcknowledged: false},
                    {level: "重要", message: "槽 #C3 电压偏高 4.52V", timestamp: "2026-05-30 08:30:00", isAcknowledged: true},
                    {level: "一般", message: "整流柜#2 温度52℃", timestamp: "2026-05-30 08:10:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 1: CU/AL PROCESS ══════════
        Item {
            visible: currentPage === 1
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Copper smelting flash furnace
            HyPanel {
                x: 10; y: 5
                width: 270; height: 230
                title: "闪速熔炼炉"
                statusState: 0

                // Furnace profile representation
                Rectangle {
                    x: 15; y: 40
                    width: 240; height: 100; radius: 8
                    color: "#0d0d0d"
                    border.width: 1
                    border.color: "#5a3a2a"

                    Text { x: 5; y: 5; text: "反应塔"; font.pixelSize: 8; color: "#FF6B4A" }
                    Text { x: 5; y: 22; text: "▽ 1250℃"; font.pixelSize: 10; font.bold: true; color: "#FFA726" }
                    Text { x: 5; y: 42; text: "富氧 65% O₂"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { x: 5; y: 58; text: "铜精矿 85 t/h"; font.pixelSize: 8; color: "#81C784" }
                    Text { x: 5; y: 78; text: "▽ 冰铜 Cu 58%"; font.pixelSize: 8; color: "#FFD43B" }
                }

                Column {
                    x: 15; y: 148
                    spacing: 4
                    Text { text: "炉渣温度: 1248℃"; font.pixelSize: 8; color: "#FFA726" }
                    Text { text: "Fe/SiO₂: 1.25"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "余热锅炉汽包: 82% · 4.2MPa"; font.pixelSize: 8; color: "#4A9EFF" }
                }
            }

            // PS Converter
            HyPanel {
                x: 295; y: 5
                width: 265; height: 230
                title: "PS 转炉吹炼"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 20
                        Column { spacing: 2
                            Text { text: "造渣温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "1225℃"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                        }
                        Column { spacing: 2
                            Text { text: "风口风压"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "0.42 MPa"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Text { text: "风量: 42,000 Nm³/h · 氧浓: 28%"; font.pixelSize: 8; color: "#4A9EFF" }
                    Text { text: "周期: 造渣期 · 剩余 35min"; font.pixelSize: 8; color: "#FFC107" }
                    Text { text: "粗铜品位: 98.8% · 铜锍处理: 85t/炉"; font.pixelSize: 8; color: "#81C784" }
                    Text { text: "烟气SO₂: 12.5% → 制酸系统"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // High-pressure digestion (alumina)
            HyPanel {
                x: 10; y: 245
                width: 550; height: 140
                title: "高压溶出 (拜耳法)"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 5
                    Row { spacing: 24
                        Column { spacing: 2
                            Text { text: "溶出温度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "258℃"; font.pixelSize: 14; font.bold: true; color: "#FFA726" }
                        }
                        Column { spacing: 2
                            Text { text: "溶出压力"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "3.4 MPa"; font.pixelSize: 14; font.bold: true; color: "#4A9EFF" }
                        }
                        Column { spacing: 2
                            Text { text: "苛碱浓度"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "210 g/L"; font.pixelSize: 14; font.bold: true; color: "#81C784" }
                        }
                    }
                    Text { text: "αₖ: 1.50 · 停留时间: 52 min · 磨矿细度: 88% -200目"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "溶出率: 95.2% · 蒸汽加热 多级套管预热"; font.pixelSize: 8; color: "#81C784" }
                }
            }

            // Alarms
            HyAlarmBar {
                x: 10; y: 395
                width: 550; height: 95
                alarms: [
                    {level: "重要", message: "闪速炉炉渣温度偏高 1248℃", timestamp: "2026-05-30 08:35:00", isAcknowledged: true},
                    {level: "重要", message: "转炉风口风压低 0.42MPa", timestamp: "2026-05-30 08:20:00", isAcknowledged: true},
                    {level: "一般", message: "高压溶出αₖ 1.50 偏低", timestamp: "2026-05-30 08:05:00", isAcknowledged: true}
                ]
            }
        }

        // ══════════ PAGE 2: ANODE EFFECT ══════════
        Item {
            visible: currentPage === 2
            anchors.top: parent.top; anchors.topMargin: 65
            width: parent.width - 20; height: 510

            // Anode effect management
            HyPanel {
                x: 10; y: 5
                width: 550; height: 130
                title: "阳极效应管理"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Row { spacing: 30
                        Column { spacing: 2
                            Text { text: "效应槽"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "3"; font.pixelSize: 22; font.bold: true; color: "#F44336" }
                            Text { text: "/ 192 槽"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                        Column { spacing: 2
                            Text { text: "效应系数"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "0.15"; font.pixelSize: 18; font.bold: true; color: "#FFC107" }
                            Text { text: "次/槽·日"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                        Column { spacing: 2
                            Text { text: "效应电压"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "8.2~12.5V"; font.pixelSize: 14; font.bold: true; color: "#F44336" }
                        }
                        Column { spacing: 2
                            Text { text: "今日效应"; font.pixelSize: 9; color: "#9E9E9E" }
                            Text { text: "12"; font.pixelSize: 18; font.bold: true; color: "#FF9800" }
                            Text { text: "次"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                    }
                    Text { text: "效应总能量: 185 kWh · 平均持续时间: 4.2 min · 目标≤5 min"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Active effects list
            HyPanel {
                x: 10; y: 145
                width: 320; height: 210
                title: "活跃效应"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 6
                    Repeater {
                        model: [
                            {cell: "A5", time: "08:42", dur: "3.5min", volt: "8.2V", status: "熄灭中", color: "#FFC107"},
                            {cell: "C7", time: "08:38", dur: "7.2min", volt: "12.5V", status: "处理中", color: "#F44336"},
                            {cell: "G6", time: "08:45", dur: "1.2min", volt: "8.8V", status: "自动处理", color: "#4A9EFF"}
                        ]
                        Rectangle {
                            width: 295; height: 48; radius: 5
                            color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                            Row {
                                x: 8; y: 5; spacing: 12
                                Column { spacing: 1
                                    Text { text: "槽 " + modelData.cell; font.pixelSize: 9; font.bold: true; color: modelData.volt === "12.5V" ? "#F44336" : "#E0E0E0" }
                                    Text { text: modelData.time; font.pixelSize: 7; color: "#9E9E9E" }
                                }
                                Column { spacing: 1
                                    Text { text: "电压"; font.pixelSize: 7; color: "#9E9E9E" }
                                    Text { text: modelData.volt; font.pixelSize: 10; font.bold: true; color: "#FF6B4A" }
                                }
                                Column { spacing: 1
                                    Text { text: "持续"; font.pixelSize: 7; color: "#9E9E9E" }
                                    Text { text: modelData.dur; font.pixelSize: 10; font.bold: true; color: "#FFC107" }
                                }
                                Rectangle {
                                    width: 50; height: 18; radius: 3
                                    color: modelData.color
                                    Text { anchors.centerIn: parent; text: modelData.status; font.pixelSize: 7; color: "#FFF" }
                                }
                            }
                        }
                    }
                }
            }

            // Effect trend
            HyPanel {
                x: 345; y: 145
                width: 215; height: 210
                title: "效应熄灭操作"
                statusState: 0
                Column {
                    x: 10; y: 35
                    spacing: 8
                    Text { text: "自动熄灭: 生效中"; font.pixelSize: 9; color: "#4CAF50" }
                    Text { text: "打壳下料: 自动"; font.pixelSize: 8; color: "#9E9E9E" }
                    Text { text: "抬阳极: 待确认"; font.pixelSize: 8; color: "#FFC107" }
                    Rectangle {
                        width: 100; height: 28; radius: 5
                        color: "#4A9EFF"
                        Text { anchors.centerIn: parent; text: "手动熄灭"; font.pixelSize: 9; color: "#FFF"; font.bold: true }
                    }
                    Text { text: "槽控机状态: 联机正常"; font.pixelSize: 8; color: "#81C784" }
                }
            }

            // Effect history chart
            HyTrend {
                x: 10; y: 365
                width: 550; height: 125
                title: "效应系数趋势 (次/槽·日)"
                dataSeries: [
                    {timestamp: "05-25", value: 0.18},
                    {timestamp: "05-26", value: 0.22},
                    {timestamp: "05-27", value: 0.15},
                    {timestamp: "05-28", value: 0.20},
                    {timestamp: "05-29", value: 0.12},
                    {timestamp: "05-30", value: 0.15}
                ]
                currentState: 0
            }

            // Alarm
            HyAlarmBar {
                x: 10; y: 425
                width: 550; height: 65
                alarms: [
                    {level: "紧急", message: "槽#C7 效应电压12.5V 持续超7min", timestamp: "2026-05-30 08:45:00", isAcknowledged: false},
                    {level: "重要", message: "槽#A5 效应8.2V 熄灭处理中", timestamp: "2026-05-30 08:42:00", isAcknowledged: true}
                ]
            }
        }

        // ── Alarm bar ──
        HyAlarmBar {
            x: 30; y: 560
            width: 580; height: 30
            alarms: [
                {level: "紧急", message: "槽#A5 阳极效应 电压8.2V", timestamp: "2026-05-30 08:45:00", isAcknowledged: false},
                {level: "重要", message: "槽#C7 效应持续超7min", timestamp: "2026-05-30 08:45:00", isAcknowledged: true}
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
            text: "有色金属冶炼场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
