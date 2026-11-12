pragma ComponentBehavior: Bound

/*!
    \qmltype VentilationScene
    \brief 煤矿通风瓦斯监控场景 - 多页原型.

    Detailed description of the coal mine ventilation and gas monitoring scene,
    covering main/auxiliary fans, air doors, gas concentration monitoring,
    wind speed/negative pressure measurements, and anti-gas-blowout interlocks.
    This prototype provides comprehensive coal mine ventilation-gas safety
    supervision.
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("ventilation-scene.json")

    // Background
    Rectangle {
        anchors.fill: parent
        color: "#2D2D2D"
    }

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

    // Scene container
    Item {
        id: sceneContainer
        anchors.fill: parent
        anchors.margins: 10

        // ── Top: Summary strip ──
        HySummaryStrip {
            x: 30; y: 20
            width: 580; height: 40
            metrics: [
                {label: "风机转速", value: "1480", unit: "rpm", state: 0},
                {label: "风量", value: "4500", unit: "m³/min", state: 0},
                {label: "风压", value: "3200", unit: "Pa", state: 0},
                {label: "瓦斯浓度", value: "0.28", unit: "%", state: 0},
                {label: "CO浓度", value: "8", unit: "ppm", state: 0}
            ]
        }

        // ── Left: Fan panel with gauge ──
        HyPanel {
            x: 30; y: 80
            width: 240; height: 280
            title: "主通风机 FBCDZ"
            statusState: 0

            // Fan speed gauge
            HyGauge {
                x: 15; y: 40
                width: 210; height: 140
                value: 1480
                label: "风机转速"
                unit: "rpm"
                rangeMin: 0
                rangeMax: 2000
                alarmHigh: 1800
                warnHigh: 1650
                currentState: 0
            }

            // Wind pressure gauge
            HyGauge {
                x: 15; y: 190
                width: 210; height: 75
                value: 3200
                label: "风压"
                unit: "Pa"
                rangeMin: 0
                rangeMax: 5000
                alarmHigh: 4500
                warnHigh: 4000
                currentState: 0
            }
        }

        // ── Left bottom: Fan motor detail ──
        HyMotor {
            x: 30; y: 370
            width: 240; height: 90
            current: 185.6
            temperature: 72
            rpm: 1480
            power: 450
            isRunning: true
            currentState: 0
        }

        // ── Right: Air duct / airflow data panel ──
        HyPanel {
            x: 290; y: 80
            width: 320; height: 200
            title: "风道与瓦斯监测"
            statusState: 0

            // Airflow data area
            Item {
                x: 15; y: 40
                width: 290; height: 150

                Column {
                    spacing: 12

                    // Airflow row
                    Row {
                        spacing: 20
                        Rectangle {
                            width: 135; height: 65; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "风量"
                                    font.pixelSize: 10
                                    color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "4500"
                                    font.pixelSize: 20
                                    font.bold: true
                                    color: "#00FF7F"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "m³/min"
                                    font.pixelSize: 10
                                    color: "#616161"
                                }
                            }
                        }
                        Rectangle {
                            width: 135; height: 65; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "风速"
                                    font.pixelSize: 10
                                    color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "8.2"
                                    font.pixelSize: 20
                                    font.bold: true
                                    color: "#00FF7F"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "m/s"
                                    font.pixelSize: 10
                                    color: "#616161"
                                }
                            }
                        }
                    }

                    // Gas & CO row
                    Row {
                        spacing: 20
                        Rectangle {
                            width: 135; height: 55; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "瓦斯 CH₄"
                                    font.pixelSize: 10
                                    color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "0.28"
                                    font.pixelSize: 18
                                    font.bold: true
                                    color: "#4CAF50"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "%"
                                    font.pixelSize: 10
                                    color: "#616161"
                                }
                            }
                        }
                        Rectangle {
                            width: 135; height: 55; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "CO 浓度"
                                    font.pixelSize: 10
                                    color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "8"
                                    font.pixelSize: 18
                                    font.bold: true
                                    color: "#FFC107"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "ppm"
                                    font.pixelSize: 10
                                    color: "#616161"
                                }
                            }
                        }
                    }
                }
            }
        }

        // ── Right middle: Fan equipment visual ──
        HyFan {
            x: 320; y: 290
            width: 100; height: 100
            speed: 1480
            isRunning: true
            temperature: 72
            currentState: 0
        }

        // ── Air door position indicator ──
        HyPanel {
            x: 440; y: 290
            width: 170; height: 100
            title: "风门状态"
            statusState: 0

            Item {
                x: 10; y: 35
                width: 150; height: 55

                Column {
                    spacing: 6
                    Row {
                        spacing: 8
                        Text { text: "1# 风门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle {
                            width: 40; height: 18; radius: 4
                            color: "#4CAF50"
                            Text {
                                anchors.centerIn: parent
                                text: "开启"
                                font.pixelSize: 9; color: "#FFFFFF"
                            }
                        }
                    }
                    Row {
                        spacing: 8
                        Text { text: "2# 风门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle {
                            width: 40; height: 18; radius: 4
                            color: "#F44336"
                            Text {
                                anchors.centerIn: parent
                                text: "关闭"
                                font.pixelSize: 9; color: "#FFFFFF"
                            }
                        }
                    }
                    Row {
                        spacing: 8
                        Text { text: "防爆门:"; font.pixelSize: 10; color: "#E0E0E0"; width: 60 }
                        Rectangle {
                            width: 40; height: 18; radius: 4
                            color: "#4CAF50"
                            Text {
                                anchors.centerIn: parent
                                text: "正常"
                                font.pixelSize: 9; color: "#FFFFFF"
                            }
                        }
                    }
                }
            }
        }

        // ── Bottom: Alarm bar ──
        HyAlarmBar {
            x: 30; y: 470
            width: 300; height: 110
            alarms: [
                {level: "紧急", message: "瓦斯浓度超限 1.2%", timestamp: "2026-05-30 08:15:00", isAcknowledged: false},
                {level: "重要", message: "主通风机振动增大", timestamp: "2026-05-30 08:10:00", isAcknowledged: true},
                {level: "一般", message: "CO浓度偏高 22ppm", timestamp: "2026-05-30 07:55:00", isAcknowledged: true},
                {level: "一般", message: "风门状态异常", timestamp: "2026-05-30 07:30:00", isAcknowledged: true}
            ]
        }

        // ── Bottom: Airflow trend ──
        HyTrend {
            x: 345; y: 470
            width: 265; height: 110
            title: "风量趋势"
            dataSeries: [
                {timestamp: "08:00", value: 4400},
                {timestamp: "08:05", value: 4450},
                {timestamp: "08:10", value: 4500},
                {timestamp: "08:15", value: 4480},
                {timestamp: "08:20", value: 4520},
                {timestamp: "08:25", value: 4500}
            ]
            currentState: 0
        }

        // ── Local fan status indicator ──
        HyPanel {
            x: 30; y: 290
            width: 240; height: 70
            title: "局部通风机"
            statusState: 0

            Item {
                x: 10; y: 30
                width: 220; height: 30

                Row {
                    spacing: 16
                    anchors.verticalCenter: parent.verticalCenter

                    Row {
                        spacing: 6
                        Text { text: "局扇:"; font.pixelSize: 10; color: "#E0E0E0" }
                        Rectangle {
                            width: 30; height: 16; radius: 3
                            color: "#4CAF50"
                            Text {
                                anchors.centerIn: parent
                                text: "运行"
                                font.pixelSize: 8; color: "#FFFFFF"
                            }
                        }
                    }
                    Row {
                        spacing: 6
                        Text { text: "备扇:"; font.pixelSize: 10; color: "#E0E0E0" }
                        Rectangle {
                            width: 30; height: 16; radius: 3
                            color: "#FF9800"
                            Text {
                                anchors.centerIn: parent
                                text: "备用"
                                font.pixelSize: 8; color: "#FFFFFF"
                            }
                        }
                    }
                    Row {
                        spacing: 6
                        Text { text: "风量:"; font.pixelSize: 10; color: "#E0E0E0" }
                        Text { text: "380 m³/min"; font.pixelSize: 10; color: "#00FF7F"; font.bold: true }
                    }
                }
            }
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
            text: "通风瓦斯场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
