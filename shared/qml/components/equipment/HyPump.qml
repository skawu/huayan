pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property real flowRate: 0.0
    property real dischargePressure: 0.0
    property real rpm: 0.0
    property real valveOpening: 100.0
    property bool isRunning: false
    property bool hasAlarm: false
    property int currentState: 0

    implicitWidth: 120
    implicitHeight: 120

    Rectangle {
        anchors.fill: parent
        radius: 60
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        Rectangle {
            anchors.centerIn: parent
            width: 60
            height: 60
            radius: 30
            color: currentState === 1 ? "#BDBDBD" : "#E0E0E0"
            border.width: 1
            border.color: "#BDBDBD"

            Rectangle {
                id: blade
                anchors.centerIn: parent
                width: 8
                height: 36
                radius: 4
                color: currentState === 2 ? "#F44336" : currentState === 0 ? "#4CAF50" : "#9E9E9E"
                transform: Rotation { origin.x: 4; origin.y: 18; angle: bladeAngle }

                property real bladeAngle: 0
                SequentialAnimation on bladeAngle {
                    running: root.isRunning
                    loops: Animation.Infinite
                    NumberAnimation { from: 0; to: 360; duration: Math.max(500, 3000 - root.rpm * 2); easing.type: Easing.Linear }
                }
            }

            Rectangle {
                anchors.centerIn: parent
                width: 8
                height: 36
                radius: 4
                color: blade.color
                transform: Rotation { origin.x: 4; origin.y: 18; angle: blade.bladeAngle + 45 }
            }

            Rectangle {
                anchors.centerIn: parent
                width: 8
                height: 36
                radius: 4
                color: blade.color
                transform: Rotation { origin.x: 4; origin.y: 18; angle: blade.bladeAngle + 90 }
            }
        }

        // flow indicator
        Text {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 4
            text: root.flowRate.toFixed(1) + " m³/h"
            font.pixelSize: 10
            color: currentState === 2 ? "#F44336" : "#616161"
        }
    }

    Text {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        text: "水泵"
        font.pixelSize: 11
        font.bold: true
        color: currentState === 1 ? "#9E9E9E" : currentState === 2 ? "#F44336" : "#333333"
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottomMargin: 18
        width: 8
        height: 8
        radius: 4
        color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"
    }
}