pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import "../theme/ThemeTokens.qml"

Item {
    id: root

    property url videoSource: ""
    property bool isOnline: false
    property real ptzPan: 0.0
    property real ptzTilt: 0.0
    property real ptzZoom: 1.0
    property var presets: []
    property bool isRecording: false
    property int currentState: 0

    implicitWidth: 200
    implicitHeight: 160

    Rectangle {
        anchors.fill: parent
        radius: 8
        color: currentState === 2 ? "#FFEBEE" : currentState === 3 ? "#FFF8E1" : "#F5F5F5"
        border.width: 2
        border.color: currentState === 0 ? "#4CAF50" : currentState === 2 ? "#F44336" : currentState === 3 ? "#FFC107" : "#9E9E9E"

        // video area
        Rectangle {
            anchors.fill: parent
            anchors.margins: 4
            radius: 4
            color: "#1a1a1a"

            Text {
                anchors.centerIn: parent
                text: root.isOnline ? "视频画面" : "无视频信号"
                font.pixelSize: 12
                color: root.isOnline ? "#4CAF50" : "#9E9E9E"
            }

            // recording indicator
            Rectangle {
                anchors.top: parent.top; anchors.left: parent.left; anchors.margins: 4
                width: 8; height: 8; radius: 4
                color: root.isRecording ? "#F44336" : "transparent"
                SequentialAnimation on color {
                    running: root.isRecording
                    loops: Animation.Infinite
                    ColorAnimation { to: "#FFFFFF"; duration: 500 }
                    ColorAnimation { to: "#F44336"; duration: 500 }
                }
            }
        }

        // PTZ controls
        Text {
            anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.margins: 4
            text: "PTZ: " + root.ptzPan.toFixed(0) + "° " + root.ptzTilt.toFixed(0) + "°"
            font.pixelSize: 9
            color: "#9E9E9E"
        }
    }

    Text {
        anchors.bottom: parent.bottom; anchors.horizontalCenter: parent.horizontalCenter
        text: "摄像头"
        font.pixelSize: 11; font.bold: true
        color: currentState === 1 ? "#9E9E9E" : "#333"
    }
}