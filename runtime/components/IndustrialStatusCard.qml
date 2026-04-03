pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string value: ""
    property color toneColor: "#4bd6a3"
    property color panelColor: "#102637"
    property color lineColor: "#17364d"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    radius: 16
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6

        Text {
            text: root.title
            color: root.mutedTextColor
            font.pixelSize: 11
        }

        Text {
            text: root.value
            color: root.toneColor
            font.pixelSize: 26
            font.bold: true
        }

        Rectangle {
            width: 96
            height: 3
            radius: 2
            color: root.toneColor
        }
    }
}
