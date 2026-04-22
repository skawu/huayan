pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property string title: ""
    property string subtitle: ""
    property string state: "normal"
    property url iconSource: "qrc:/runtime/assets/icons/crusher-realistic.svg"
    property color panelColor: "#112437"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    width: 170
    height: 110

    readonly property color stateColor: {
        if (state === "alarm") {
            return "#ff6f6f"
        }
        if (state === "stopped") {
            return "#ffb24d"
        }
        if (state === "offline") {
            return "#6e7f90"
        }
        return "#4bd6a3"
    }

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: root.panelColor
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: 12
        y: parent.height - 20
        width: parent.width - 24
        height: 8
        radius: 4
        color: "#0a1721"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: 18
        y: 14
        width: parent.width - 84
        height: 28
        radius: 10
        color: Qt.darker(root.panelColor, 1.14)
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: 22
        y: 22
        width: 18
        height: 12
        radius: 3
        color: "#1a303f"
        border.width: 1
        border.color: root.stateColor
    }

    Image {
        x: parent.width - 76
        y: 14
        width: 62
        height: 46
        source: root.iconSource
        fillMode: Image.PreserveAspectFit
        opacity: 0.9
        smooth: true
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: 10
        radius: 10
        color: Qt.darker(root.panelColor, 1.15)
    }

    Rectangle {
        x: 14
        y: 18
        width: parent.width - 80
        height: 18
        radius: 9
        color: "#0a1721"
        border.width: 1
        border.color: root.stateColor
    }

    Rectangle {
        x: parent.width - 84
        y: 58
        width: 44
        height: 32
        radius: 8
        color: "#0d1d2a"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: parent.width - 42
        y: 66
        width: 18
        height: 8
        radius: 3
        color: "#224764"
    }

    Rectangle {
        x: 18
        y: parent.height - 16
        width: 8
        height: 16
        radius: 2
        color: "#20384b"
    }

    Rectangle {
        x: parent.width - 26
        y: parent.height - 16
        width: 8
        height: 16
        radius: 2
        color: "#20384b"
    }

    Text {
        x: 16
        y: 48
        text: root.title
        color: root.textColor
        font.pixelSize: 18
        font.bold: true
    }

    Text {
        x: 16
        y: 72
        text: root.subtitle
        color: root.mutedTextColor
        font.pixelSize: 11
    }

    IndustrialStatusLight {
        x: 16
        y: parent.height - 26
        label: root.state === "normal" ? "Running" : (root.state === "stopped" ? "Standby" : (root.state === "alarm" ? "Alarm" : "Offline"))
        state: root.state
        showLabel: true
        textColor: root.textColor
    }
}
