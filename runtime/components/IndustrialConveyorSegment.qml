pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property string title: ""
    property string statusText: ""
    property string state: "normal"
    property real segmentAngle: 0
    property url iconSource: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
    property color panelColor: "#112437"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    width: 220
    height: 70
    rotation: segmentAngle
    transformOrigin: Item.Center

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
        return "#2dc6ff"
    }

    Rectangle {
        anchors.fill: parent
        radius: 18
        color: root.panelColor
        border.width: 1
        border.color: root.lineColor
    }

    Image {
        x: 12
        y: 14
        width: parent.width - 24
        height: parent.height - 28
        source: root.iconSource
        fillMode: Image.PreserveAspectFit
        opacity: 0.28
        smooth: true
    }

    Rectangle {
        x: 10
        y: height / 2 - 8
        width: parent.width - 20
        height: 16
        radius: 8
        color: "#0b1722"
        border.width: 1
        border.color: root.stateColor
    }

    Repeater {
        model: 6

        Rectangle {
            required property int index
            x: 26 + index * 30
            y: root.height / 2 - 10
            width: 14
            height: 20
            radius: 4
            color: Qt.lighter(root.stateColor, 1.15)
            opacity: 0.72
        }
    }

    Text {
        x: 16
        y: 10
        text: root.title
        color: root.textColor
        font.pixelSize: 12
        font.bold: true
    }

    Text {
        x: 16
        y: 46
        text: root.statusText
        color: root.stateColor
        font.pixelSize: 11
        font.bold: true
    }
}
