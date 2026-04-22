pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string value: ""
    property string unit: ""
    property string statusText: ""
    property string libraryCategory: ""

    width: 260
    height: 120
    radius: 12
    color: "#102637"
    border.width: 1
    border.color: "#214767"

    Column {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 6

        Text {
            text: root.title
            color: "#7e97ac"
            font.pixelSize: 12
        }

        Text {
            text: root.value + (root.unit ? " " + root.unit : "")
            color: "#dbe8f2"
            font.pixelSize: 24
            font.bold: true
        }

        Text {
            text: root.statusText
            color: "#4bd6a3"
            font.pixelSize: 11
            font.bold: true
        }
    }
}
