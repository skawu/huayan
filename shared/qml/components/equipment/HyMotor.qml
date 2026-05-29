pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property real current: 0.0
    property real temperature: 0.0
    property real vibration: 0.0
    property real rpm: 0.0
    property real power: 0.0
    property bool isRunning: false
    property bool hasAlarm: false
    property real ratedCurrent: 100.0
    property int currentState: 0

    implicitWidth: 100
    implicitHeight: 80

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // motor body
        Rectangle {
            anchors.centerIn: parent
            width: 60
            height: 50
            radius: 6
            color: "#E0E0E0"
            border.width: 1
            border.color: "#BDBDBD"

            // rotation indicator
            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                color: root.isRunning ? "#4CAF50" : "#9E9E9E"

                Rectangle {
                    anchors.centerIn: parent
                    width: 6
                    height: 10
                    radius: 2
                    color: "white"
                    transform: Rotation { origin.x: 3; origin.y: 5; angle: fanAngle }

                    property real fanAngle: 0
                    SequentialAnimation on fanAngle {
                        running: root.isRunning
                        loops: Animation.Infinite
                        NumberAnimation { from: 0; to: 360; duration: Math.max(300, 2000 - root.rpm); easing.type: Easing.Linear }
                    }
                }
            }

            // temp bar
            Rectangle {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                width: 40
                height: 4
                radius: 2
                color: root.temperature > 80 ? "#F44336" : root.temperature > 60 ? "#FF9800" : "#4CAF50"
            }
        }

        Column {
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: 4
            spacing: 2
            Text { text: root.current.toFixed(1) + "A"; font.pixelSize: 9; color: currentState === 2 ? "#F44336" : "#616161" }
            Text { text: root.temperature.toFixed(0) + "℃"; font.pixelSize: 9; color: root.temperature > 80 ? "#F44336" : "#616161" }
        }
    }

    Text {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        text: "电机"
        font.pixelSize: 11
        font.bold: true
        color: currentState === 1 ? "#9E9E9E" : "#333"
    }
}