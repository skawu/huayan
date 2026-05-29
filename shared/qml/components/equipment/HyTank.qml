pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property real level: 0.0
    property real capacity: 1000.0
    property real temperature: 0.0
    property real pressure: 0.0
    property real inletFlow: 0.0
    property real outletFlow: 0.0
    property bool hasAlarm: false
    property int tankType: 0
    property int currentState: 0

    implicitWidth: 80
    implicitHeight: 120

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // tank body
        Rectangle {
            anchors.centerIn: parent
            width: 50
            height: 80
            radius: 4
            color: "#E0E0E0"
            border.width: 1
            border.color: "#BDBDBD"
            clip: true

            // level fill
            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: parent.height * Math.min(root.level / 100, 1.0)
                color: root.hasAlarm ? "#FFCDD2" : "#81C784"
                opacity: 0.6

                NumberAnimation on height {
                    from: 0
                    to: parent.height * Math.min(root.level / 100, 1.0)
                    duration: 500
                    easing.type: Easing.OutQuad
                }
            }

            // level text
            Text {
                anchors.centerIn: parent
                text: root.level.toFixed(0) + "%"
                font.pixelSize: 14
                font.bold: true
                color: currentState === 2 ? "#F44336" : "#333"
            }
        }

        // temperature
        Text {
            anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 2
            text: root.temperature.toFixed(0) + "℃"
            font.pixelSize: 9
            color: root.temperature > 80 ? "#F44336" : "#616161"
        }

        // inlet/outlet
        Rectangle { x: 4; y: parent.height * 0.3; width: 8; height: 4; color: "#4CAF50" }
        Rectangle { x: parent.width - 12; y: parent.height * 0.7; width: 8; height: 4; color: "#4CAF50" }
    }

    Text {
        anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
        text: "储罐"
        font.pixelSize: 11; font.bold: true
        color: currentState === 1 ? "#9E9E9E" : "#333"
    }
}