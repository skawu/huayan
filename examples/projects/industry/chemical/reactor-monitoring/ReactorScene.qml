pragma ComponentBehavior: Bound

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

    property string sceneJsonPath: "reactor-scene.json"

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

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

    // Scene container
    Item {
        id: sceneContainer
        anchors.fill: parent
        anchors.margins: 10

        // Summary strip
        HySummaryStrip {
            x: 30; y: 20
            width: 580; height: 40
            metrics: [
                {label: "反应温度", value: "85.3", unit: "℃", state: 0},
                {label: "釜内压力", value: "0.45", unit: "MPa", state: 0},
                {label: "液位", value: "62.5", unit: "%", state: 0},
                {label: "pH值", value: "6.82", unit: "", state: 0},
                {label: "搅拌转速", value: "180", unit: "rpm", state: 0}
            ]
        }

        // Reactor tank visualization area
        HyPanel {
            x: 30; y: 75
            width: 280; height: 260
            title: "反应釜 R-101"
            statusState: 0

            // Internal reactor body representation
            Rectangle {
                x: 15; y: 40
                width: 110; height: 180
                radius: 55
                color: "#3a3a3a"
                border.width: 2
                border.color: "#5a7a9a"

                // Jacket representation
                Rectangle {
                    anchors.fill: parent
                    radius: 55
                    color: "transparent"
                    border.width: 1
                    border.color: "#4a6a8a"
                    anchors.margins: 8
                }

                // Internal parameters
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 20
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "T 85.3℃"
                    font.pixelSize: 11
                    font.bold: true
                    color: "#FF6B4A"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 38
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "P 0.45MPa"
                    font.pixelSize: 10
                    color: "#4A9EFF"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 56
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "L 62.5%"
                    font.pixelSize: 10
                    color: "#4CAF50"
                }
                Text {
                    anchors.top: parent.top
                    anchors.topMargin: 74
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "pH 6.82"
                    font.pixelSize: 10
                    color: "#FFD43B"
                }

                // Stirrer icon (simple representation)
                Rectangle {
                    anchors.centerIn: parent
                    width: 6
                    height: 60
                    radius: 3
                    color: "#9E9E9E"
                    transform: Rotation { origin.x: 3; origin.y: 30; angle: 0 }
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 40
                    height: 4
                    radius: 2
                    color: "#9E9E9E"
                    anchors.verticalCenterOffset: 20
                }
                Rectangle {
                    anchors.centerIn: parent
                    width: 40
                    height: 4
                    radius: 2
                    color: "#9E9E9E"
                    anchors.verticalCenterOffset: -20
                }
            }

            // Jacket inlet/outlet labels
            Text {
                x: 130; y: 55
                text: "夹套进 210℃"
                font.pixelSize: 9
                color: "#FFA726"
            }
            Text {
                x: 130; y: 75
                text: "夹套出 218℃"
                font.pixelSize: 9
                color: "#FFA726"
            }
            Text {
                x: 130; y: 100
                text: "搅拌 180rpm"
                font.pixelSize: 9
                color: "#CE93D8"
            }
            Text {
                x: 130; y: 120
                text: "电流 35.2A"
                font.pixelSize: 9
                color: "#CE93D8"
            }
            Text {
                x: 130; y: 145
                text: "批次 B2026-0501"
                font.pixelSize: 9
                color: "#81C784"
            }
            Text {
                x: 130; y: 163
                text: "升温阶段 60%"
                font.pixelSize: 9
                color: "#81C784"
            }
        }

        // Right panel: Feed system
        HyPanel {
            x: 325; y: 75
            width: 190; height: 260
            title: "进料系统"
            statusState: 0

            // Feed A valve
            Text {
                x: 15; y: 40
                text: "进料 A"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            HyValve {
                x: 70; y: 35
                width: 50; height: 80
                opening: 75
                isManual: false
                isSealed: true
                currentState: 0
            }
            Text {
                x: 15; y: 70
                text: "3200 L/h"
                font.pixelSize: 9
                color: "#81C784"
            }

            // Feed B valve
            Text {
                x: 15; y: 120
                text: "进料 B"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            HyValve {
                x: 70; y: 115
                width: 50; height: 80
                opening: 45
                isManual: false
                isSealed: true
                currentState: 0
            }
            Text {
                x: 15; y: 150
                text: "1500 L/h"
                font.pixelSize: 9
                color: "#81C784"
            }

            // Catalyst pump
            Text {
                x: 15; y: 205
                text: "催化剂泵"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            HyPump {
                x: 80; y: 200
                width: 80; height: 50
                flowRate: 25.0
                dischargePressure: 1.2
                rpm: 1450
                isRunning: true
                currentState: 0
            }
        }

        // Condenser panel
        HyPanel {
            x: 30; y: 350
            width: 220; height: 120
            title: "冷凝器 E-101"
            statusState: 0

            Text {
                x: 15; y: 40
                text: "出口温度"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            Text {
                x: 15; y: 58
                text: "75℃"
                font.pixelSize: 16
                font.bold: true
                color: "#4A9EFF"
            }
            Text {
                x: 15; y: 80
                text: "冷却水 85 m³/h"
                font.pixelSize: 10
                color: "#81C784"
            }

            Rectangle {
                x: 130; y: 40
                width: 70; height: 60
                radius: 8
                color: "#3a4a5a"
                border.width: 1
                border.color: "#5a7a9a"

                Text {
                    anchors.centerIn: parent
                    text: "CW\n38℃"
                    font.pixelSize: 10
                    color: "#90CAF9"
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }

        // SIF safety indicators
        HyPanel {
            x: 265; y: 350
            width: 120; height: 120
            title: "SIS 安全"
            statusState: 0

            Column {
                x: 10; y: 35
                spacing: 10

                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-01 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-02 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#4CAF50" }
                    Text { text: "SIF-03 正常"; font.pixelSize: 9; color: "#E0E0E0" }
                }
                Row {
                    spacing: 6
                    Rectangle { width: 10; height: 10; radius: 5; color: "#FFA500" }
                    Text { text: "ESD 待命"; font.pixelSize: 9; color: "#E0E0E0" }
                }
            }
        }

        // Gauges left side
        HyPanel {
            x: 400; y: 350
            width: 210; height: 120
            title: "工艺参数"
            statusState: 0

            HyGauge {
                x: 10; y: 35
                width: 90; height: 75
                value: 85.3
                label: "温度"
                unit: "℃"
                alarmHigh: 120
                warnHigh: 95
                currentState: 0
            }

            HyGauge {
                x: 110; y: 35
                width: 90; height: 75
                value: 0.45
                label: "压力"
                unit: "MPa"
                alarmHigh: 1.5
                warnHigh: 0.8
                currentState: 0
            }
        }

        // Trend for reaction temperature
        HyTrend {
            x: 30; y: 485
            width: 330; height: 95
            title: "反应温度趋势"
            dataSeries: [
                {timestamp: "09:00", value: 65.2},
                {timestamp: "09:10", value: 72.8},
                {timestamp: "09:20", value: 78.5},
                {timestamp: "09:30", value: 82.1},
                {timestamp: "09:40", value: 84.6},
                {timestamp: "09:50", value: 85.3}
            ]
            currentState: 0
        }

        // Alarm bar
        HyAlarmBar {
            x: 380; y: 485
            width: 230; height: 95
            alarms: [
                {level: "紧急", message: "反应温度高高报警", timestamp: "2026-05-30 09:45:00", isAcknowledged: false},
                {level: "重要", message: "夹套出口温升异常", timestamp: "2026-05-30 09:30:00", isAcknowledged: true},
                {level: "一般", message: "进料A偏差超限", timestamp: "2026-05-30 09:15:00", isAcknowledged: true}
            ]
        }
    }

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
            text: "反应釜场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
