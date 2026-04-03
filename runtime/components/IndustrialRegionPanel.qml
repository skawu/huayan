pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property color panelColor: "#0b1722"
    property color lineColor: "#214767"
    property color accentColor: "#153a54"
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"
    property alias contentData: contentHost.data

    radius: 22
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 18
        spacing: 12

        Row {
            spacing: 12

            Rectangle {
                width: titleLabel.implicitWidth + 24
                height: 30
                radius: 10
                color: root.accentColor
                border.width: 1
                border.color: root.lineColor

                Text {
                    id: titleLabel
                    anchors.centerIn: parent
                    text: root.title
                    color: root.textColor
                    font.pixelSize: 12
                    font.bold: true
                }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: root.subtitle
                color: root.mutedTextColor
                font.pixelSize: 12
            }
        }

        Item {
            id: contentHost
            width: parent.width
            height: parent.height - y
        }
    }
}
