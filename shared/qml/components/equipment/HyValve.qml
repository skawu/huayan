pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property real opening: 0.0
    property bool isManual: true
    property bool isSealed: true
    property bool hasAlarm: false
    property int currentState: 0

    implicitWidth: 60
    implicitHeight: 100

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // valve body
        Rectangle {
            anchors.centerIn: parent
            width: 40
            height: 60
            radius: 4
            color: "#E0E0E0"
            border.width: 1
            border.color: "#BDBDBD"

            // stem indicator
            Rectangle {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 10 + (1 - root.opening / 100) * 30
                width: 6
                height: 20
                radius: 3
                color: root.opening > 0 ? "#4CAF50" : "#9E9E9E"
            }

            // opening label
            Text {
                anchors.centerIn: parent
                text: root.opening.toFixed(0) + "%"
                font.pixelSize: 10
                font.bold: true
                color: "#333"
            }
        }

        // handwheel
        Rectangle {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.topMargin: 4
            width: 30
            height: 8
            radius: 4
            color: "#757575"
        }

        // status
        Text {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottomMargin: 2
            text: root.isManual ? "手动" : "自动"
            font.pixelSize: 9
            color: "#9E9E9E"
        }
    }

    Rectangle {
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        anchors.margins: 2
        width: 6
        height: 6
        radius: 3
        color: root.isSealed ? "#4CAF50" : "#F44336"
    }
}