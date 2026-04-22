pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string value: ""
    property string unit: ""
    property color toneColor: "#2dc6ff"
    property color panelColor: "#0d1d2b"
    property color lineColor: "#214767"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        radius: 4
        color: root.toneColor
    }

    Column {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 8

        Text {
            text: root.title
            color: root.mutedTextColor
            font.pixelSize: 12
        }

        Text {
            text: root.value
            color: root.textColor
            font.pixelSize: 36
            font.bold: true
        }

        Text {
            text: root.unit
            color: root.toneColor
            font.pixelSize: 13
            font.bold: true
        }
    }
}
