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

        Rectangle {
            x: 16
            y: -10
            width: parent.width - 32
            height: 12
            radius: 6
            color: root.panelColor
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 12
            y: -18
            width: 24
            height: 10
            radius: 3
            color: "#183141"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width - 30
            y: 8
            width: 8
            height: parent.height - 20
            radius: 3
            color: "#153143"
            border.width: 1
            border.color: root.lineColor
            opacity: 0.86
        }

        Repeater {
            model: 5

            Rectangle {
                required property int index
                x: parent.width - 32
                y: 20 + index * 18
                width: 12
                height: 2
                color: "#7fb6d4"
                opacity: 0.74
            }
        }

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
            x: parent.width - 18
            y: 12
            width: 4
            height: parent.height - 28
            radius: 2
            color: "#1f384a"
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
            x: 26
            y: parent.height - 8
            width: 10
            height: 22
            radius: 3
            color: root.panelColor
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width - 36
            y: parent.height - 8
            width: 10
            height: 22
            radius: 3
            color: root.panelColor
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 8
            y: parent.height - 2
            width: 16
            height: 18
            radius: 4
            color: "#163042"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 10
            y: parent.height + 6
            width: 20
            height: 22
            radius: 5
            color: "#143042"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 24
            y: parent.height + 2
            width: 48
            height: 8
            radius: 4
            color: "#17384c"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 18
            y: parent.height + 12
            width: 36
            height: 8
            radius: 4
            color: "#183141"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 + 18
            y: parent.height + 10
            width: 34
            height: 8
            radius: 4
            color: "#16354a"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 28
            y: parent.height + 18
            width: 18
            height: 12
            radius: 4
            color: "#17384c"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 + 10
            y: parent.height + 18
            width: 18
            height: 12
            radius: 4
            color: "#17384c"
            border.width: 1
            border.color: root.lineColor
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

        Rectangle {
            x: parent.width / 2 - 6
            y: parent.height + 18
            width: 12
            height: 20
            radius: 4
            color: "#122f41"
            border.width: 1
            border.color: root.stateColor
        }

        Rectangle {
            x: parent.width / 2 - 16
            y: parent.height + 34
            width: 32
            height: 8
            radius: 4
            color: "#17384c"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 - 30
            y: parent.height + 42
            width: 60
            height: 10
            radius: 5
            color: "#112b3c"
            border.width: 1
            border.color: root.lineColor
        }

        Rectangle {
            x: parent.width / 2 + 20
            y: parent.height + 32
            width: 30
            height: 10
            radius: 5
            color: "#17384c"
            border.width: 1
            border.color: root.stateColor
        }

        Rectangle {
            x: parent.width / 2 + 44
            y: parent.height + 30
            width: 24
            height: 12
            radius: 5
            color: "#123347"
            border.width: 1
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
