pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property var statusItems: []
    property color panelColor: "#0b1722"
    property color lineColor: "#214767"
    property color accentColor: "#2dc6ff"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"
    property color statusPanelColor: "#102637"
    property color statusLineColor: "#17364d"

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 6
        radius: 6
        color: root.accentColor
    }

    Column {
        anchors.left: parent.left
        anchors.leftMargin: 24
        anchors.verticalCenter: parent.verticalCenter
        spacing: 6

        Text {
            text: root.title
            color: root.textColor
            font.pixelSize: 28
            font.bold: true
            font.letterSpacing: 1.6
        }

        Text {
            text: root.subtitle
            color: root.mutedTextColor
            font.pixelSize: 13
        }
    }

    Row {
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: parent.verticalCenter
        spacing: 12

        Repeater {
            model: root.statusItems

            delegate: Rectangle {
                id: statusCard

                required property var modelData

                width: 132
                height: 46
                radius: 12
                color: root.statusPanelColor
                border.width: 1
                border.color: root.statusLineColor

                Column {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 2

                    Text {
                        text: statusCard.modelData.title
                        color: root.mutedTextColor
                        font.pixelSize: 10
                    }

                    Text {
                        text: statusCard.modelData.value
                        color: statusCard.modelData.tone
                        font.pixelSize: 18
                        font.bold: true
                    }
                }
            }
        }
    }
}
