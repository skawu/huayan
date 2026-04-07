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
        opacity: 0.2
        smooth: true
    }

    Rectangle {
        x: 12
        y: 16
        width: parent.width - 24
        height: 8
        radius: 4
        color: Qt.darker(root.panelColor, 1.16)
        border.width: 1
        border.color: root.lineColor
        opacity: 0.88
    }

    Rectangle {
        x: 18
        y: 10
        width: parent.width - 36
        height: 3
        radius: 2
        color: "#31506a"
        opacity: 0.68
    }

    Rectangle {
        x: 18
        y: 28
        width: parent.width - 36
        height: 4
        radius: 2
        color: "#173247"
        opacity: 0.78
    }

    Rectangle {
        x: 22
        y: 12
        width: 26
        height: 14
        radius: 4
        color: "#182c3a"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: 34
        y: 8
        width: 18
        height: 22
        radius: 5
        color: "#132737"
        border.width: 1
        border.color: root.stateColor
    }

    Rectangle {
        x: parent.width - 48
        y: 12
        width: 26
        height: 14
        radius: 4
        color: "#182c3a"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: parent.width - 52
        y: 8
        width: 18
        height: 22
        radius: 5
        color: "#132737"
        border.width: 1
        border.color: root.stateColor
    }

    Rectangle {
        x: 18
        y: 24
        width: 6
        height: parent.height - 34
        radius: 3
        color: "#21394b"
        opacity: 0.95
    }

    Rectangle {
        x: 22
        y: 20
        width: 10
        height: parent.height - 26
        radius: 5
        color: "#173247"
        opacity: 0.76
    }

    Rectangle {
        x: parent.width - 24
        y: 24
        width: 6
        height: parent.height - 34
        radius: 3
        color: "#21394b"
        opacity: 0.95
    }

    Rectangle {
        x: parent.width - 32
        y: 20
        width: 10
        height: parent.height - 26
        radius: 5
        color: "#173247"
        opacity: 0.76
    }

    Rectangle {
        x: 24
        y: height / 2 - 20
        width: 20
        height: 40
        radius: 8
        color: "#0d1721"
        border.width: 2
        border.color: root.stateColor
    }

    Rectangle {
        x: 20
        y: height / 2 - 24
        width: 30
        height: 8
        radius: 4
        color: "#193548"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: 42
        y: height / 2 - 13
        width: 16
        height: 26
        radius: 4
        color: "#122331"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: parent.width - 44
        y: height / 2 - 20
        width: 20
        height: 40
        radius: 8
        color: "#0d1721"
        border.width: 2
        border.color: root.stateColor
    }

    Rectangle {
        x: parent.width - 50
        y: height / 2 - 24
        width: 30
        height: 8
        radius: 4
        color: "#193548"
        border.width: 1
        border.color: root.lineColor
    }

    Rectangle {
        x: parent.width - 58
        y: height / 2 - 13
        width: 16
        height: 26
        radius: 4
        color: "#122331"
        border.width: 1
        border.color: root.lineColor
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

    Rectangle {
        x: 16
        y: height / 2 - 13
        width: parent.width - 32
        height: 4
        radius: 2
        color: "#173247"
        opacity: 0.72
    }

    Rectangle {
        x: 16
        y: height / 2 + 9
        width: parent.width - 32
        height: 4
        radius: 2
        color: "#173247"
        opacity: 0.72
    }

    Rectangle {
        x: 18
        y: height / 2 - 14
        width: 18
        height: 28
        radius: 9
        color: "#0f1a23"
        border.width: 2
        border.color: root.stateColor
    }

    Rectangle {
        x: 14
        y: height / 2 - 6
        width: 10
        height: 12
        radius: 3
        color: Qt.lighter(root.stateColor, 1.1)
    }

    Rectangle {
        x: parent.width - 36
        y: height / 2 - 14
        width: 18
        height: 28
        radius: 9
        color: "#0f1a23"
        border.width: 2
        border.color: root.stateColor
    }

    Rectangle {
        x: parent.width - 28
        y: height / 2 - 6
        width: 10
        height: 12
        radius: 3
        color: Qt.lighter(root.stateColor, 1.1)
    }

    Rectangle {
        x: 8
        y: height / 2 - 3
        width: 10
        height: 6
        radius: 3
        color: "#7aa9c7"
        opacity: 0.8
    }

    Rectangle {
        x: parent.width - 18
        y: height / 2 - 3
        width: 10
        height: 6
        radius: 3
        color: "#7aa9c7"
        opacity: 0.8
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

    Repeater {
        model: 6

        Rectangle {
            required property int index
            x: 28 + index * 30
            y: root.height / 2 + 10
            width: 10
            height: 10
            radius: 5
            color: "#8fd2fa"
            opacity: 0.44
        }
    }

    Repeater {
        model: 5

        Rectangle {
            required property int index
            x: 38 + index * 36
            y: root.height / 2 - 2
            width: 16
            height: 4
            radius: 2
            color: "#8fcdf0"
            opacity: 0.52
        }
    }

    Repeater {
        model: 5

        Rectangle {
            required property int index
            x: 29 + index * 34
            y: root.height - 34
            width: 14
            height: 6
            radius: 3
            color: "#18384b"
            border.width: 1
            border.color: root.lineColor
        }
    }

    Repeater {
        model: 7

        Rectangle {
            required property int index
            x: 20 + index * 26
            y: root.height / 2 - 2
            width: 8
            height: 4
            radius: 2
            color: "#98d8ff"
            opacity: 0.78
        }
    }

    Repeater {
        model: 4

        Rectangle {
            required property int index
            x: 44 + index * 42
            y: root.height / 2 + 8
            width: 10
            height: 10
            radius: 5
            color: "#91d4ff"
            opacity: 0.55
        }
    }

    Repeater {
        model: 4

        Rectangle {
            required property int index
            x: 34 + index * 48
            y: root.height - 18
            width: 28
            height: 4
            radius: 2
            color: root.lineColor
            opacity: 0.8
        }
    }

    Repeater {
        model: 5

        Rectangle {
            required property int index
            x: 30 + index * 34
            y: root.height - 28
            width: 8
            height: 16
            radius: 3
            color: "#162a38"
            border.width: 1
            border.color: root.lineColor
        }
    }

    Rectangle {
        x: 48
        y: root.height - 8
        width: parent.width - 96
        height: 4
        radius: 2
        color: "#18364c"
        opacity: 0.9
    }

    Repeater {
        model: 4

        Rectangle {
            required property int index
            x: 42 + index * 44
            y: root.height - 16
            width: 18
            height: 2
            radius: 1
            color: "#8bcdf5"
            opacity: 0.36
        }
    }

    Repeater {
        model: 4

        Rectangle {
            required property int index
            x: 34 + index * 48
            y: root.height - 12
            width: 18
            height: 3
            radius: 2
            color: "#17364a"
        }
    }

    Repeater {
        model: 4

        Rectangle {
            required property int index
            x: 36 + index * 46
            y: root.height - 24
            width: 4
            height: 12
            radius: 2
            color: "#20384b"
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
