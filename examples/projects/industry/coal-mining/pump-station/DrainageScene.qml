pragma ComponentBehavior: Bound

/*!
    \qmltype DrainageScene
    \brief 煤矿泵站排水监控场景 - 多页原型.

    Detailed description of the coal mine pump station drainage monitoring scene,
    covering multi-stage centrifugal pumps, water level cascade control, motor
    temperature/vibration monitoring, automatic pump rotation, and valve interlock
    logic. This prototype provides comprehensive drainage pump station supervision.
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("drainage-scene.json")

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
                {label: "水位", value: "5.2", unit: "m", state: 0},
                {label: "排水流量", value: "280", unit: "m³/h", state: 0},
                {label: "出水压力", value: "4.8", unit: "MPa", state: 0},
                {label: "泵效", value: "82.3", unit: "%", state: 0},
                {label: "累计排水", value: "12580", unit: "m³", state: 0}
            ]
        }

        // ── Left: Pump panel with gauge ──
        HyPanel {
            x: 30; y: 80
            width: 220; height: 260
            title: "水泵参数 MD280-65×8"
            statusState: 0

            // Pressure gauge
            HyGauge {
                x: 15; y: 40
                width: 190; height: 120
                value: 4.8
                label: "出水压力"
                unit: "MPa"
                rangeMin: 0
                rangeMax: 10.0
                alarmHigh: 8.5
                warnHigh: 7.0
                currentState: 0
            }

            // Flow gauge
            HyGauge {
                x: 15; y: 170
                width: 190; height: 75
                value: 280
                label: "排水流量"
                unit: "m³/h"
                rangeMin: 0
                rangeMax: 500
                alarmHigh: 450
                warnHigh: 400
                currentState: 0
            }
        }

        // ── Left bottom: Pump motor detail ──
        HyPanel {
            x: 30; y: 350
            width: 220; height: 110
            title: "驱动电机"
            statusState: 0

            HyMotor {
                x: 10; y: 30
                width: 200; height: 70
                current: 42.5
                temperature: 68
                rpm: 1480
                power: 450
                isRunning: true
                currentState: 0
            }
        }

        // ── Right top: Sump level visualization ──
        HyPanel {
            x: 270; y: 80
            width: 340; height: 230
            title: "水仓液位"
            statusState: 0

            // Water sump level gauge
            HyTank {
                x: 15; y: 35
                width: 80; height: 160
                level: 26
                capacity: 2000
                temperature: 22
                pressure: 0.12
                inletFlow: 320
                outletFlow: 280
                tankType: 0
                currentState: 0
            }

            // Level data display
            Item {
                x: 110; y: 40
                width: 210; height: 175

                Column {
                    spacing: 10

                    // Water level
                    Rectangle {
                        width: 200; height: 70; radius: 6
                        color: "#1a1a2e"
                        border.width: 1
                        border.color: "#2a3a55"
                        Column {
                            anchors.centerIn: parent
                            spacing: 4
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "当前水位"
                                font.pixelSize: 10
                                color: "#9E9E9E"
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "5.2"
                                font.pixelSize: 22
                                font.bold: true
                                color: "#00FF7F"
                            }
                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: "m  (量程 20m)"
                                font.pixelSize: 10
                                color: "#616161"
                            }
                        }
                    }

                    // Level status metrics
                    Row {
                        spacing: 12
                        Rectangle {
                            width: 94; height: 45; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "进水流量"
                                    font.pixelSize: 9; color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "320 m³/h"
                                    font.pixelSize: 11; color: "#2196F3"; font.bold: true
                                }
                            }
                        }
                        Rectangle {
                            width: 94; height: 45; radius: 6
                            color: "#1a1a2e"
                            border.width: 1
                            border.color: "#2a3a55"
                            Column {
                                anchors.centerIn: parent
                                spacing: 2
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "出水流量"
                                    font.pixelSize: 9; color: "#9E9E9E"
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: "280 m³/h"
                                    font.pixelSize: 11; color: "#00FF7F"; font.bold: true
                                }
                            }
                        }
                    }

                    // Level bar indicator
                    Rectangle {
                        width: 200; height: 30; radius: 4
                        color: "#1a1a2e"
                        border.width: 1
                        border.color: "#2a3a55"

                        // Fill bar (26% of 20m = 5.2m)
                        Rectangle {
                            width: parent.width * 0.26; height: parent.height
                            radius: 4
                            color: "#2196F3"
                            opacity: 0.7
                        }

                        // Threshold markers
                        Rectangle {
                            x: parent.width * 0.50; width: 2; height: parent.height
                            color: "#FFC107"
                        }
                        Rectangle {
                            x: parent.width * 0.75; width: 2; height: parent.height
                            color: "#FF9800"
                        }
                        Rectangle {
                            x: parent.width * 0.90; width: 2; height: parent.height
                            color: "#F44336"
                        }

                        // Labels
                        Text {
                            x: parent.width * 0.50 - 10; y: -12
                            text: "10m"; font.pixelSize: 8; color: "#FFC107"
                        }
                        Text {
                            x: parent.width * 0.75 - 10; y: -12
                            text: "15m"; font.pixelSize: 8; color: "#FF9800"
                        }
                        Text {
                            x: parent.width * 0.90 - 10; y: -12
                            text: "18m"; font.pixelSize: 8; color: "#F44336"
                        }
                    }
                }
            }
        }

        // ── Right middle: Pump equipment visual ──
        HyPump {
            x: 290; y: 325
            width: 100; height: 100
            flowRate: 280
            dischargePressure: 4.8
            rpm: 1480
            valveOpening: 100.0
            isRunning: true
            currentState: 0
        }

        // ── Valve status indicators ──
        HyPanel {
            x: 410; y: 325
            width: 200; height: 135
            title: "阀门状态"
            statusState: 0

            Item {
                x: 10; y: 30
                width: 180; height: 95

                Column {
                    spacing: 8

                    Row {
                        spacing: 12
                        HyValve {
                            width: 40; height: 60
                            opening: 100
                            isManual: false
                            currentState: 0
                        }
                        Column {
                            spacing: 4
                            anchors.verticalCenter: parent.verticalCenter
                            Text { text: "1# 出水阀"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "开度 100%"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true }
                            Text { text: "自动"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                    }

                    Row {
                        spacing: 12
                        HyValve {
                            width: 40; height: 60
                            opening: 0
                            isManual: false
                            currentState: 0
                        }
                        Column {
                            spacing: 4
                            anchors.verticalCenter: parent.verticalCenter
                            Text { text: "2# 出水阀"; font.pixelSize: 9; color: "#E0E0E0" }
                            Text { text: "开度 0%"; font.pixelSize: 9; color: "#9E9E9E"; font.bold: true }
                            Text { text: "自动"; font.pixelSize: 8; color: "#9E9E9E" }
                        }
                    }
                }
            }
        }

        // ── Bottom left: Alarm bar ──
        HyAlarmBar {
            x: 30; y: 470
            width: 300; height: 110
            alarms: [
                {level: "紧急", message: "水仓水位超限 18.2m", timestamp: "2026-05-30 06:30:00", isAcknowledged: false},
                {level: "重要", message: "1# 泵电机温度升高 145℃", timestamp: "2026-05-30 06:25:00", isAcknowledged: true},
                {level: "一般", message: "2# 泵振动偏大", timestamp: "2026-05-30 05:50:00", isAcknowledged: true},
                {level: "一般", message: "出水压力偏低 3.2MPa", timestamp: "2026-05-30 05:20:00", isAcknowledged: true}
            ]
        }

        // ── Bottom right: Water level trend ──
        HyTrend {
            x: 345; y: 470
            width: 265; height: 110
            title: "水位趋势"
            dataSeries: [
                {timestamp: "08:00", value: 4.8},
                {timestamp: "08:05", value: 5.0},
                {timestamp: "08:10", value: 5.1},
                {timestamp: "08:15", value: 5.3},
                {timestamp: "08:20", value: 5.2},
                {timestamp: "08:25", value: 5.2}
            ]
            currentState: 0
        }

        // ── Pump status indicator ──
        HyPanel {
            x: 270; y: 440
            width: 60; height: 20
            title: ""
            statusState: 0
        }
        Row {
            x: 280; y: 442
            spacing: 8
            Rectangle {
                width: 12; height: 12; radius: 6
                color: "#4CAF50"
                Text {
                    anchors.centerIn: parent
                    text: "1#"
                    font.pixelSize: 7; color: "#FFFFFF"
                }
            }
            Text { text: "1# 泵运行中"; font.pixelSize: 9; color: "#4CAF50"; font.bold: true; anchors.verticalCenter: parent.verticalCenter }
            Rectangle {
                width: 12; height: 12; radius: 6
                color: "#FFC107"
                Text {
                    anchors.centerIn: parent
                    text: "2#"
                    font.pixelSize: 7; color: "#FFFFFF"
                }
            }
            Text { text: "2# 泵备用"; font.pixelSize: 9; color: "#FFC107"; anchors.verticalCenter: parent.verticalCenter }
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
            text: "排水泵站场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}
