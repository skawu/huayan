pragma ComponentBehavior: Bound

/*!
    \qmltype BeltConveyorScene
    \brief Coal mine belt conveyor monitoring overview scene (speed, load, motor).

    Single-page prototype scene for coal mine main belt conveyor monitoring
    per MT/T 1003-2006 and Huayan KTC protection standards. Displays real-time
    data for belt speed, coal flow rate, motor current/temperature, deviation
    sensors, and smoke detectors with integrated camera and trend views.

    Pages: Single-page layout (Overview)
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

    readonly property string sceneJsonPath: Qt.resolvedUrl("belt-conveyor-scene.json")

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

        // Belt conveyor
        HyBelt {
            id: beltView
            x: 30; y: 80
            width: 350; height: 100
            speed: 3.5
            load: 1200
            isRunning: true
            currentState: 0
        }

        // Motor panel with gauge
        HyPanel {
            x: 420; y: 80
            width: 190; height: 210
            title: "电机参数"
            statusState: 0

            HyGauge {
                x: 15; y: 40
                width: 160; height: 150
                value: 85.2
                label: "电机电流"
                unit: "A"
                alarmHigh: 90
                warnHigh: 80
                currentState: 0
            }
        }

        // Motor detail
        HyMotor {
            x: 420; y: 300
            width: 190; height: 100
            current: 85.2
            temperature: 65
            isRunning: true
            currentState: 0
        }

        // Camera
        HyCamera {
            x: 30; y: 200
            width: 250; height: 180
            isOnline: true
            currentState: 0
        }

        // Trend
        HyTrend {
            x: 30; y: 410
            width: 350; height: 170
            title: "速度趋势"
            dataSeries: [
                {timestamp: "09:00", value: 3.2},
                {timestamp: "09:05", value: 3.4},
                {timestamp: "09:10", value: 3.5},
                {timestamp: "09:15", value: 3.3},
                {timestamp: "09:20", value: 3.6},
                {timestamp: "09:25", value: 3.5}
            ]
            currentState: 0
        }

        // Alarm bar
        HyAlarmBar {
            x: 420; y: 410
            width: 190; height: 170
            alarms: [
                {level: "紧急", message: "皮带跑偏超限", timestamp: "2026-05-29 14:30:00", isAcknowledged: false},
                {level: "重要", message: "电机温度升高", timestamp: "2026-05-29 14:28:00", isAcknowledged: true},
                {level: "一般", message: "张紧力偏低", timestamp: "2026-05-29 14:25:00", isAcknowledged: true}
            ]
        }

        // Metric strip
        HySummaryStrip {
            x: 30; y: 20
            width: 580; height: 40
            metrics: [
                {label: "皮带速度", value: "3.5", unit: "m/s", state: 0},
                {label: "煤流量", value: "1200", unit: "t/h", state: 0},
                {label: "电机电流", value: "85.2", unit: "A", state: 2},
                {label: "电机温度", value: "65", unit: "℃", state: 0},
                {label: "跑偏位移", value: "3.2", unit: "mm", state: 0}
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
            text: "belt-conveyor 场景就绪"
            font.pixelSize: 10
            color: "#4CAF50"
        }
    }

    /* ----- Data loading ----- */

    Component.onCompleted: {
        sceneLoader.loadScene(sceneJsonPath)
    }
}