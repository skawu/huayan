pragma ComponentBehavior: Bound

/*!
    \qmltype SafetyMonitoringScene
    \brief Coal mine safety monitoring overview scene (personnel, environment, KJ).

    Multi-page prototype scene for coal mine comprehensive safety monitoring
    per AQ 6201-2019 and AQ 1048-2007. Displays real-time data for personnel
    positioning (KJ series), environmental parameters (dust, CH4, CO), KJ
    monitoring substation status, water inrush, and microseismic monitoring
    across overview, process, and detail pages.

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

    readonly property string sceneJsonPath: Qt.resolvedUrl("safety-monitoring-scene.json")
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
    HySceneRenderer { id: sceneRenderer; onRenderComplete: { console.log("Render complete"); statusText.text = "安全监控场景渲染完成" } }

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
                        {label: "井下人员", value: "42", unit: "人", color: "#2196F3"},
                        {label: "粉尘浓度", value: "4.2", unit: "mg/m³", color: "#FF9800"},
                        {label: "CH₄ 回风", value: "0.48", unit: "%", color: "#FFC107"},
                        {label: "CO 回风", value: "15", unit: "ppm", color: "#FF9800"},
                        {label: "综合状态", value: "正常", unit: "", color: "#4CAF50"}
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

            // ── Left: Personnel & safety status ──
            HyPanel {
                x: 0; y: 70; width: 280; height: 160
                title: "人员定位 (AQ 1048-2007)"
                statusState: 0
                Column {
                    x: 10; y: 32; spacing: 6
                    Repeater {
                        model: [
                            {label: "井下总人数", value: "42", color: "#2196F3"},
                            {label: "采煤工作面", value: "18", color: "#4CAF50"},
                            {label: "掘进工作面", value: "8", color: "#4CAF50"},
                            {label: "其他区域", value: "16", color: "#9E9E9E"},
                            {label: "超时/区域报警", value: "无", color: "#4CAF50"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 260; height: 20; radius: 3; color: "transparent"
                            Row { spacing: 8; anchors.verticalCenter: parent.verticalCenter
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; width: 110 }
                                Text { text: modelData.value; font.pixelSize: 11; font.bold: true; color: modelData.color }
                            }
                        }
                    }
                }
            }

            // ── Right: Environmental summary ──
            HyPanel {
                x: 295; y: 70; width: 285; height: 160
                title: "环境参数总览"
                statusState: 0
                Column {
                    x: 10; y: 32; spacing: 5
                    Repeater {
                        model: [
                            {zone: "进风巷", dust: "2.8", ch4: "0.15", co: "8.0", temp: "24.5"},
                            {zone: "采煤工作面", dust: "4.2", ch4: "0.32", co: "12.0", temp: "28.3"},
                            {zone: "回风巷", dust: "3.5", ch4: "0.48", co: "15.0", temp: "24.1"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 265; height: 38; radius: 4
                            color: index === 0 ? "#0d1d2b" : index === 1 ? "#1a1a2e" : "#0d1d2b"
                            border.width: 1; border.color: "#2a3a55"
                            Row {
                                anchors.fill: parent; anchors.margins: 4; spacing: 6
                                Text { text: modelData.zone; font.pixelSize: 8; color: "#E0E0E0"; width: 70; anchors.verticalCenter: parent.verticalCenter; font.bold: true }
                                Text { text: "粉尘 " + modelData.dust; font.pixelSize: 8; color: "#FF9800"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "CH₄ " + modelData.ch4; font.pixelSize: 8; color: index === 2 ? "#FFC107" : "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: "CO " + modelData.co; font.pixelSize: 8; color: "#FF9800"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.temp + "°C"; font.pixelSize: 8; color: index === 1 ? "#FF9800" : "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Bottom left: KJ equipment status ──
            HyPanel {
                x: 0; y: 240; width: 280; height: 140
                title: "KJ 监控系统状态"
                statusState: 0
                Column {
                    x: 10; y: 32; spacing: 5
                    Repeater {
                        model: [
                            {label: "监控分站 (主)", value: "在线", color: "#4CAF50"},
                            {label: "监控分站 (备)", value: "在线", color: "#4CAF50"},
                            {label: "接入传感器", value: "128 个 (在线 126)", color: "#2196F3"},
                            {label: "通信状态", value: "正常", color: "#4CAF50"},
                            {label: "UPS 电源", value: "正常 (85%)", color: "#4CAF50"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 260; height: 20; radius: 3; color: "transparent"
                            Row { spacing: 8; anchors.verticalCenter: parent.verticalCenter
                                Rectangle { width: 6; height: 6; radius: 3; anchors.verticalCenter: parent.verticalCenter; color: modelData.color }
                                Text { text: modelData.label; font.pixelSize: 9; color: "#9E9E9E"; width: 110 }
                                Text { text: modelData.value; font.pixelSize: 9; color: modelData.color; font.bold: true }
                            }
                        }
                    }
                }
            }

            // ── Bottom right: Special monitoring ──
            HyPanel {
                x: 295; y: 240; width: 285; height: 140
                title: "突水 & 冲击地压"
                statusState: 0
                Column {
                    x: 10; y: 30; spacing: 6
                    Row { spacing: 12
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "突水涌出量"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "0.5 m³/min"; font.pixelSize: 12; font.bold: true; color: "#2196F3" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "阈值 1.0"; font.pixelSize: 8; color: "#616161" }
                            }
                        }
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "水压"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "0.8 MPa"; font.pixelSize: 12; font.bold: true; color: "#00FF7F" }
                            }
                        }
                    }
                    Row { spacing: 12
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "微震事件频次"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "12 次/h"; font.pixelSize: 12; font.bold: true; color: "#4CAF50" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "阈值 15"; font.pixelSize: 8; color: "#616161" }
                            }
                        }
                        Rectangle { width: 125; height: 48; radius: 6; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "最大能量"; font.pixelSize: 8; color: "#9E9E9E" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: "3.5×10³ J"; font.pixelSize: 12; font.bold: true; color: "#FF9800" }
                            }
                        }
                    }
                }
            }

            // ── Bottom: Overall safety indicator ──
            Rectangle {
                x: 0; y: 392; width: 580; height: 48; radius: 6
                color: "#0d1d2b"; border.width: 1; border.color: "#4CAF50"
                Row {
                    anchors.centerIn: parent; spacing: 24
                    Text { text: "综合安全状态: 正常"; font.pixelSize: 14; font.bold: true; color: "#4CAF50"; anchors.verticalCenter: parent.verticalCenter }
                    Rectangle { width: 1; height: 24; color: "#2a3a55"; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: "粉尘报警: 正常"; font.pixelSize: 11; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: "瓦斯报警: 正常"; font.pixelSize: 11; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                    Text { text: "CO 报警: 正常"; font.pixelSize: 11; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                }
            }
        }

        // ════════════════════════════════════════════
        // Page 1: 工艺流程 (Process Flow)
        // ════════════════════════════════════════════
        Item {
            // ── Safety monitoring system overview ──
            HyPanel {
                x: 0; y: 0; width: 580; height: 240
                title: "安全监控系统架构"
                statusState: 0

                Column {
                    x: 20; y: 30; spacing: 6
                    Repeater {
                        model: [
                            {zone: "KJ70X/KJ95X 综合监控分站", status: "在线", sensors: "128", color: "#2196F3"},
                            {zone: "├─ 瓦斯传感器 (GJC4) — 采掘面/回风/总回", status: "126/128在线", sensors: "32", color: "#4CAF50"},
                            {zone: "├─ 一氧化碳传感器 (GTH500) — 关键位置", status: "正常", sensors: "16", color: "#FF9800"},
                            {zone: "├─ 风速传感器 (GFY15) — 进回风巷", status: "正常", sensors: "8", color: "#00FF7F"},
                            {zone: "├─ 粉尘传感器 (GCG1000) — 作业面", status: "正常", sensors: "12", color: "#FFC107"},
                            {zone: "├─ 温度传感器 (GWD) — 采掘面/回风", status: "正常", sensors: "20", color: "#FF5722"},
                            {zone: "└─ 人员定位 (KJ128/KJ602) — 区域/唯一性", status: "42人在线", sensors: "24", color: "#9C27B0"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 540; height: 22; radius: 3
                            color: index === 0 ? "#0d1d2b" : "#1a1a1a"
                            border.width: 1; border.color: "#2a3a55"
                            Row {
                                anchors.fill: parent; anchors.margins: 2; spacing: 6
                                Text { text: modelData.zone; font.pixelSize: 8; color: "#E0E0E0"; width: index === 0 ? 300 : 280; anchors.verticalCenter: parent.verticalCenter; font.bold: index === 0 }
                                Text { text: modelData.status; font.pixelSize: 8; color: modelData.color; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.sensors + " 通道"; font.pixelSize: 8; color: "#9E9E9E"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }

            // ── Sensor health ──
            HyPanel {
                x: 0; y: 255; width: 580; height: 110
                title: "传感器在线状态"
                statusState: 0
                Column {
                    x: 15; y: 30; spacing: 6
                    Row { spacing: 16
                        Repeater {
                            model: [
                                {name: "瓦斯 ×32", online: 30, total: 32},
                                {name: "CO ×16", online: 16, total: 16},
                                {name: "风速 ×8", online: 8, total: 8},
                                {name: "粉尘 ×12", online: 11, total: 12},
                                {name: "温度 ×20", online: 20, total: 20},
                                {name: "人员 ×24", online: 24, total: 24}
                            ]
                            delegate: Column {
                                required property var modelData
                                spacing: 4
                                Text { text: modelData.name; font.pixelSize: 9; color: "#E0E0E0" }
                                Rectangle { width: 60; height: 8; radius: 4; color: "#1a1a2e"; border.width: 1; border.color: "#2a3a55"
                                    Rectangle { width: 60 * modelData.online / modelData.total; height: 8; radius: 4; color: modelData.online === modelData.total ? "#4CAF50" : "#FFC107" }
                                }
                                Text { text: modelData.online + "/" + modelData.total; font.pixelSize: 8; color: "#9E9E9E" }
                            }
                        }
                    }
                }
            }

            // ── Bottom: AQ standards reference ──
            HyPanel {
                x: 0; y: 375; width: 580; height: 65
                title: "标准依据"
                statusState: 0
                Row {
                    x: 10; y: 30; spacing: 16
                    Repeater {
                        model: [
                            {std: "AQ 6201-2019", desc: "安全监控系统通用要求"},
                            {std: "AQ 1029-2019", desc: "监控系统使用管理规范"},
                            {std: "AQ 1048-2007", desc: "人员管理系统管理规范"}
                        ]
                        delegate: Rectangle {
                            required property var modelData
                            required property int index
                            width: 180; height: 30; radius: 4; color: "#0d1d2b"; border.width: 1; border.color: "#2a3a55"
                            Column { anchors.centerIn: parent; spacing: 2
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.std; font.pixelSize: 9; color: "#2196F3"; font.bold: true }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.desc; font.pixelSize: 8; color: "#9E9E9E" }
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
            // ── Left: Dust & CH4 trend ──
            HyTrend {
                x: 0; y: 0; width: 280; height: 190
                title: "粉尘浓度趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 3.8}, {timestamp: "08:05", value: 4.0},
                    {timestamp: "08:10", value: 4.2}, {timestamp: "08:15", value: 4.1},
                    {timestamp: "08:20", value: 4.3}, {timestamp: "08:25", value: 4.2}
                ]
                thresholdLines: [
                    {value: 6.0, color: "#FFC107", label: "限值 6 mg/m³"},
                    {value: 10.0, color: "#F44336", label: "报警线 10 mg/m³"}
                ]
                currentState: 0
            }

            // ── Right: Gas & CO trend ──
            HyTrend {
                x: 295; y: 0; width: 285; height: 190
                title: "回风巷瓦斯趋势"
                dataSeries: [
                    {timestamp: "08:00", value: 0.42}, {timestamp: "08:05", value: 0.45},
                    {timestamp: "08:10", value: 0.48}, {timestamp: "08:15", value: 0.46},
                    {timestamp: "08:20", value: 0.49}, {timestamp: "08:25", value: 0.48}
                ]
                thresholdLines: [
                    {value: 0.75, color: "#F44336", label: "报警线 0.75%"}
                ]
                currentState: 0
            }

            // ── Bottom: Alarm list ──
            HyAlarmBar {
                x: 0; y: 200; width: 580; height: 240
                alarms: [
                    {level: "紧急", message: "回风巷粉尘超限 12.5 mg/m³", timestamp: "2026-05-30 08:15:00", isAcknowledged: false},
                    {level: "紧急", message: "回风巷瓦斯超警告 0.65%", timestamp: "2026-05-30 08:10:00", isAcknowledged: false},
                    {level: "重要", message: "CO浓度超限 28 ppm", timestamp: "2026-05-30 07:55:00", isAcknowledged: true},
                    {level: "重要", message: "突水涌出量增大 1.8 m³/min", timestamp: "2026-05-30 07:30:00", isAcknowledged: true},
                    {level: "重要", message: "微震频次上升 22 次/h", timestamp: "2026-05-30 07:00:00", isAcknowledged: true}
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
            text: "安全综合监控场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
