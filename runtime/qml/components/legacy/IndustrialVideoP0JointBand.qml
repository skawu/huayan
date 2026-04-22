pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property var statusItems: []
    property string libraryCategory: ""

    width: 1920
    height: 100
    radius: 12
    color: "#0d1d2b"
    border.width: 1
    border.color: "#214767"

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: root.title
            color: "#dbe8f2"
            font.pixelSize: 16
            font.bold: true
        }

        Text {
            text: root.subtitle
            color: "#7e97ac"
            font.pixelSize: 12
        }

        Row {
            spacing: 12

            Repeater {
                model: root.statusItems

                delegate: Rectangle {
                    required property var modelData
                    width: 120
                    height: 40
                    radius: 8
                    color: "#132332"
                    border.width: 1
                    border.color: "#214767"

                    Text {
                        anchors.centerIn: parent
                        text: modelData.label
                        color: "#dbe8f2"
                        font.pixelSize: 11
                    }
                }
            }
        }
    }
}
