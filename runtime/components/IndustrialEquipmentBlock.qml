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

    Image {
        x: parent.width - 66
        y: 12
        width: 52
        height: 40
        source: root.iconSource
        fillMode: Image.PreserveAspectFit
        opacity: 0.82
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
