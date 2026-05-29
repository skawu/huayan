pragma ComponentBehavior: Bound

import QtQuick
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property real flowRate: 0.0
    property real pressure: 0.0
    property string mediumName: "水"
    property color mediumColor: "#2196F3"
    property int direction: 0
    property bool isFlowing: false
    property int pipeWidth: 20
    property bool hasLeak: false
    property int currentState: 0

    implicitWidth: 200
    implicitHeight: 40

    Rectangle {
        anchors.fill: parent
        radius: 4
        color: currentState === 2 ? "#FFEBEE" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // pipe
        Rectangle {
            anchors.centerIn: parent
            width: parent.width - 20
            height: root.pipeWidth
            radius: root.pipeWidth / 2
            color: root.mediumColor
            opacity: root.currentState === 1 ? 0.5 : 0.8

            // flow particles
            Repeater {
                model: 6
                Rectangle {
                    x: (index * 30) + flowOffset
                    y: root.pipeWidth / 2 - 3
                    width: 6; height: 6; radius: 3
                    color: "white"
                    opacity: 0.6
                }
            }

            property real flowOffset: 0
            SequentialAnimation {
                running: root.isFlowing
                loops: Animation.Infinite
                NumberAnimation { target: pipe; property: "flowOffset"; from: 0; to: 180; duration: Math.max(500, 3000 - root.flowRate * 2); easing.type: Easing.Linear }
                onFinished: pipe.flowOffset = 0
            }

            // medium label
            Text {
                anchors.centerIn: parent
                text: root.mediumName
                font.pixelSize: 10
                color: "white"
                font.bold: true
            }
        }

        // leak indicator
        Rectangle {
            anchors.centerIn: parent
            width: 16; height: 16; radius: 8
            color: "#F44336"
            visible: root.hasLeak
            Text { anchors.centerIn: parent; text: "!"; color: "white"; font.bold: true }
        }

        // data text
        Text {
            anchors.top: parent.top; anchors.right: parent.right; anchors.margins: 2
            text: root.flowRate.toFixed(1) + " m³/h"
            font.pixelSize: 9
            color: "#616161"
        }
        Text {
            anchors.bottom: parent.bottom; anchors.right: parent.right; anchors.margins: 2
            text: root.pressure.toFixed(1) + " MPa"
            font.pixelSize: 9
            color: "#616161"
        }
    }

    Rectangle {
        anchors.right: parent.right; anchors.verticalCenter: parent.verticalCenter; anchors.margins: 2
        width: 6; height: 6; radius: 3
        color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : "#9E9E9E"
    }
}