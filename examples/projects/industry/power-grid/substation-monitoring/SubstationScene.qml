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

    property string sceneJsonPath: "substation-scene.json"

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#0a1020"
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
                {label: "110kV", value: "118.5", unit: "kV", state: 0},
                {label: "35kV", value: "36.2", unit: "kV", state: 0},
                {label: "10kV", value: "10.3", unit: "kV", state: 0},
                {label: "系统频率", value: "50.02", unit: "Hz", state: 0},
                {label: "主变负载", value: "68.5", unit: "%", state: 0}
            ]
        }

        // Incoming line panel (110kV)
        HyPanel {
            x: 30; y: 75
            width: 210; height: 190
            title: "110kV 进线"
            statusState: 0

            HyGauge {
                x: 12; y: 40
                width: 85; height: 65
                value: 118.5
                label: "电压"
                unit: "kV"
                alarmHigh: 126
                warnHigh: 121
                currentState: 0
            }

            HyGauge {
                x: 110; y: 40
                width: 85; height: 65
                value: 50.02
                label: "频率"
                unit: "Hz"
                alarmHigh: 50.5
                warnHigh: 50.2
                currentState: 0
            }

            Text {
                x: 15; y: 115
                text: "电流 285A"
                font.pixelSize: 10
                color: "#81C784"
            }
            Text {
                x: 15; y: 135
                text: "有功 42.5MW"
                font.pixelSize: 10
                color: "#4A9EFF"
            }
            Text {
                x: 15; y: 155
                text: "功率因数 0.92"
                font.pixelSize: 10
                color: "#FFD43B"
            }
        }

        // Main transformer panel
        HyPanel {
            x: 255; y: 75
            width: 180; height: 190
            title: "主变压器"
            statusState: 0

            // Transformer icon
            Rectangle {
                x: 10; y: 40
                width: 60; height: 80
                radius: 4
                color: "#2a3a4a"
                border.width: 2
                border.color: "#4a7a9a"

                // Windings symbol
                Text {
                    anchors.centerIn: parent
                    text: "⟳"
                    font.pixelSize: 28
                    color: "#4A9EFF"
                }
            }

            Text {
                x: 80; y: 40
                text: "负载 68.5%"
                font.pixelSize: 10
                font.bold: true
                color: "#81C784"
            }
            Text {
                x: 80; y: 60
                text: "油温 58.1℃"
                font.pixelSize: 10
                color: "#FFA726"
            }
            Text {
                x: 80; y: 80
                text: "绕组 62.3℃"
                font.pixelSize: 10
                color: "#FFA726"
            }
            Text {
                x: 80; y: 100
                text: "档位 9"
                font.pixelSize: 10
                color: "#CE93D8"
            }

            // Status indicator row
            Row {
                x: 10; y: 135
                spacing: 8
                Column {
                    spacing: 3
                    Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                    Text { text: "运行"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Column {
                    spacing: 3
                    Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                    Text { text: "差动"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Column {
                    spacing: 3
                    Rectangle { width: 8; height: 8; radius: 4; color: "#FFA500" }
                    Text { text: "油温"; font.pixelSize: 8; color: "#9E9E9E" }
                }
                Column {
                    spacing: 3
                    Rectangle { width: 8; height: 8; radius: 4; color: "#4CAF50" }
                    Text { text: "瓦斯"; font.pixelSize: 8; color: "#9E9E9E" }
                }
            }

            // Tap position indicator
            Rectangle {
                x: 120; y: 160
                width: 50; height: 18
                radius: 3
                color: "#1a3a2a"
                border.width: 1
                border.color: "#4CAF50"
                Text {
                    anchors.centerIn: parent
                    text: "OLTC 9/17"
                    font.pixelSize: 8
                    color: "#81C784"
                }
            }
        }

        // 35kV and 10kV bus panels
        HyPanel {
            x: 450; y: 75
            width: 160; height: 90
            title: "35kV 母线"
            statusState: 0

            Text {
                x: 12; y: 40
                text: "电压"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            Text {
                x: 12; y: 58
                text: "36.2 kV"
                font.pixelSize: 16
                font.bold: true
                color: "#4A9EFF"
            }
            Text {
                x: 90; y: 58
                text: "620A"
                font.pixelSize: 14
                color: "#81C784"
            }
        }

        HyPanel {
            x: 450; y: 175
            width: 160; height: 90
            title: "10kV 母线"
            statusState: 0

            Text {
                x: 12; y: 40
                text: "电压"
                font.pixelSize: 10
                color: "#E0E0E0"
            }
            Text {
                x: 12; y: 58
                text: "10.3 kV"
                font.pixelSize: 16
                font.bold: true
                color: "#4A9EFF"
            }
            Text {
                x: 90; y: 58
                text: "1850A"
                font.pixelSize: 14
                color: "#81C784"
            }
        }

        // Feeder status cards
        HyPanel {
            x: 30; y: 280
            width: 580; height: 105
            title: "馈线状态"
            statusState: 0

            // Feeder 1
            Rectangle {
                x: 15; y: 35
                width: 170; height: 55
                radius: 6
                color: "#1a2a3a"
                border.width: 1
                border.color: "#3a5a7a"

                HyStatusLight {
                    x: 10; y: 8
                    state: "normal"
                    label: "馈线 #1"
                    showLabel: true
                    dotSize: 10
                    textColor: "#E0E0E0"
                }
                Text {
                    x: 10; y: 30
                    text: "10kV · 运行 · 320A"
                    font.pixelSize: 9
                    color: "#9E9E9E"
                }
            }

            // Feeder 2
            Rectangle {
                x: 200; y: 35
                width: 170; height: 55
                radius: 6
                color: "#1a2a3a"
                border.width: 1
                border.color: "#3a5a7a"

                HyStatusLight {
                    x: 10; y: 8
                    state: "normal"
                    label: "馈线 #2"
                    showLabel: true
                    dotSize: 10
                    textColor: "#E0E0E0"
                }
                Text {
                    x: 10; y: 30
                    text: "10kV · 运行 · 280A"
                    font.pixelSize: 9
                    color: "#9E9E9E"
                }
            }

            // Feeder 3 + Capacitor bank
            Rectangle {
                x: 385; y: 35
                width: 180; height: 55
                radius: 6
                color: "#1a2a3a"
                border.width: 1
                border.color: "#3a5a7a"

                HyStatusLight {
                    x: 10; y: 8
                    state: "warning"
                    label: "馈线 #3"
                    showLabel: true
                    dotSize: 10
                    textColor: "#E0E0E0"
                }
                Text {
                    x: 10; y: 30
                    text: "10kV · 备用 · 0A"
                    font.pixelSize: 9
                    color: "#9E9E9E"
                }
            }
        }

        // Bottom panels: alarms and trend
        HyAlarmBar {
            x: 30; y: 400
            width: 350; height: 90
            alarms: [
                {level: "重要", message: "GIS SF6压力0.52MPa 接近告警", timestamp: "2026-05-30 16:15:00", isAcknowledged: false},
                {level: "一般", message: "110kV母线电压偏差+3.2%", timestamp: "2026-05-30 16:00:00", isAcknowledged: true},
                {level: "一般", message: "直流母线电压220V 正常", timestamp: "2026-05-30 15:50:00", isAcknowledged: true}
            ]
        }

        // Capacitor bank status
        HyPanel {
            x: 395; y: 400
            width: 215; height: 90
            title: "电容器组"
            statusState: 0

            Rectangle {
                x: 10; y: 35
                width: 60; height: 40
                radius: 6
                color: "#1a3a2a"
                border.width: 1
                border.color: "#4CAF50"

                Text {
                    anchors.centerIn: parent
                    text: "运行"
                    font.pixelSize: 11
                    font.bold: true
                    color: "#4CAF50"
                }
            }

            Text {
                x: 80; y: 38
                text: "TBB10-5010"
                font.pixelSize: 10
                color: "#81C784"
            }
            Text {
                x: 80; y: 56
                text: "5010kvar 投入"
                font.pixelSize: 10
                color: "#81C784"
            }
            Text {
                x: 80; y: 74
                text: "功率因数 0.92"
                font.pixelSize: 9
                color: "#FFD43B"
            }
        }

        // Power trend
        HyTrend {
            x: 30; y: 505
            width: 580; height: 75
            title: "功率趋势 MW/MVAr"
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
            text: "变电站场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
