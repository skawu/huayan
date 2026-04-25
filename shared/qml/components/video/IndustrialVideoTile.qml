pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "Camera Feed"
    property string statusText: "Online"
    property string footerText: ""
    property string state: "online"
    property int alarmCount: 0
    property bool hasSignal: true
    property url frameSource: "qrc:/shared/resources/placeholders/video-frame.svg"
    property url cameraIconSource: "qrc:/shared/resources/devices/camera-cctv-realistic.svg"
    property url badgeIconSource: state === "alarm"
                                  ? "qrc:/shared/resources/icons/alert/alert-badge.svg"
                                  : "qrc:/shared/resources/icons/status/status-node.svg"
    property color panelColor: "#102637"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    readonly property color stateColor: {
        if (state === "alarm") {
            return "#ff6f6f"
        }
        if (state === "offline") {
            return "#6e7f90"
        }
        return "#49d8a7"
    }

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Row {
            spacing: 10

            Image {
                width: 22
                height: 22
                source: root.cameraIconSource
                fillMode: Image.PreserveAspectFit
            }

            Column {
                spacing: 2

                Text { text: root.title; color: root.textColor; font.pixelSize: 14; font.bold: true }
                Text { text: root.statusText; color: root.stateColor; font.pixelSize: 11; font.bold: true }
            }

            Item { width: 1; height: 1 }

            Image {
                width: 20
                height: 20
                source: root.badgeIconSource
                fillMode: Image.PreserveAspectFit
            }

            Text {
                visible: root.alarmCount > 0
                text: "x" + root.alarmCount
                color: "#ff6f6f"
                font.pixelSize: 11
                font.bold: true
            }
        }

        Rectangle {
            width: parent.width
            height: 1
            color: root.lineColor
        }

        Rectangle {
            width: parent.width
            height: 132
            radius: 14
            color: "#0b1722"
            border.width: 1
            border.color: root.stateColor

            Image {
                anchors.centerIn: parent
                width: parent.width - 22
                height: parent.height - 18
                source: root.frameSource
                fillMode: Image.PreserveAspectFit
                opacity: 0.9
            }

            Text {
                anchors.centerIn: parent
                text: root.hasSignal ? "" : "No Signal"
                color: "#9cb4c9"
                font.pixelSize: 12
                visible: !root.hasSignal
            }
        }

        Text {
            text: root.footerText
            color: root.mutedTextColor
            font.pixelSize: 11
            wrapMode: Text.WordWrap
            width: parent.width
        }
    }
}
