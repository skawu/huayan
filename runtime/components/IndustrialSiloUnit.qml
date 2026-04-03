pragma ComponentBehavior: Bound

import QtQuick

Item {
    id: root

    property string title: ""
    property string valueText: ""
    property real levelRatio: 0.5
    property string state: "normal"
    property url iconSource: "qrc:/runtime/assets/icons/silo-realistic.svg"
    property color panelColor: "#102637"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    width: 170
    height: 190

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

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 0
        text: root.title
        color: root.textColor
        font.pixelSize: 13
        font.bold: true
    }

    Item {
        x: 25
        y: 28
        width: 120
        height: 126

        Image {
            anchors.fill: parent
            source: root.iconSource
            fillMode: Image.PreserveAspectFit
            opacity: 0.82
            smooth: true
        }

        Rectangle {
            anchors.fill: parent
            color: "transparent"
            border.width: 2
            border.color: root.lineColor
            radius: 12
        }

        Rectangle {
            x: 10
            y: 12 + (parent.height - 24) * (1.0 - Math.max(0.0, Math.min(1.0, root.levelRatio)))
            width: parent.width - 20
            height: (parent.height - 24) * Math.max(0.0, Math.min(1.0, root.levelRatio))
            radius: 10
            color: Qt.lighter(root.stateColor, 1.1)
            opacity: 0.42
        }

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 18
            anchors.rightMargin: 18
            height: 20
            rotation: 180
            radius: 10
            color: root.panelColor
            border.width: 2
            border.color: root.lineColor
        }
    }

    Text {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 162
        text: root.valueText
        color: root.stateColor
        font.pixelSize: 18
        font.bold: true
    }

    IndustrialStatusLight {
        anchors.horizontalCenter: parent.horizontalCenter
        y: 186
        state: root.state
    }
}
