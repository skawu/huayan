pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Item {
    id: root

    property real speed: 0.0
    property real deviation: 0.0
    property bool isTearDetected: false
    property real load: 0.0
    property real tension: 0.0
    property bool isRunning: false
    property bool hasAlarm: false
    property int beltWidth: 1200
    property int currentState: 0

    implicitWidth: 300
    implicitHeight: 80

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // belt surface
        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 40
            height: 30
            radius: 4
            color: "#E0E0E0"
            border.width: 1
            border.color: "#BDBDBD"

            // belt texture lines
            Repeater {
                model: 8
                Rectangle {
                    required property int index
                    x: (index * 35) + beltAnim.offset
                    y: 2
                    width: 20
                    height: 26
                    radius: 2
                    color: "#D0D0D0"
                    opacity: 0.5
                }
            }

            SequentialAnimation {
                id: beltAnim
                running: root.isRunning
                loops: Animation.Infinite
                property real offset: 0
                NumberAnimation { target: beltAnim; property: "offset"; from: 0; to: 280; duration: Math.max(1000, 5000 - root.speed * 500); easing.type: Easing.Linear }
                onFinished: beltAnim.offset = 0
            }

            // deviation indicator
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                x: parent.width / 2 - 5 + root.deviation * 2
                width: 10
                height: parent.height
                color: root.deviation > 20 ? "#F44336" : root.deviation > 10 ? "#FF9800" : "transparent"
                opacity: 0.3
            }

            // tear marker
            Rectangle {
                anchors.centerIn: parent
                width: 20
                height: 20
                radius: 10
                color: "#F44336"
                visible: root.isTearDetected
                Text { anchors.centerIn: parent; text: "!"; color: "white"; font.bold: true }
                SequentialAnimation on opacity {
                    running: root.isTearDetected
                    loops: Animation.Infinite
                    NumberAnimation { to: 0.3; duration: 300 }
                    NumberAnimation { to: 1.0; duration: 300 }
                }
            }
        }

        // rollers
        Rectangle { anchors.verticalCenter: parent.verticalCenter; x: 10; width: 16; height: 40; radius: 8; color: "#757575" }
        Rectangle { anchors.verticalCenter: parent.verticalCenter; x: parent.width - 26; width: 16; height: 40; radius: 8; color: "#757575" }

        // data overlay
        Text {
            anchors.top: parent.top; anchors.left: parent.left; anchors.margins: 4
            text: root.speed.toFixed(1) + " m/s"
            font.pixelSize: 10; color: "#616161"
        }
        Text {
            anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 4
            text: root.load.toFixed(0) + " t/h"
            font.pixelSize: 10; color: "#616161"
        }
    }

    Text {
        anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
        text: "皮带"
        font.pixelSize: 11; font.bold: true
        color: currentState === 1 ? "#9E9E9E" : "#333"
    }
}