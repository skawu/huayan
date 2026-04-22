pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "Silo"
    property string level: "75%"
    property string status: "Normal"
    property bool active: true
    property var theme

    width: 160
    height: 210
    radius: 16
    color: theme ? theme.themePanel : "#111b25"
    border.width: 1
    border.color: theme ? theme.themeBorder : "#27455e"

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        Text {
            text: root.title
            color: theme ? theme.ink : "#e6f0fb"
            font.pixelSize: 16
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Rectangle {
            width: 120
            height: 120
            radius: 60
            color: theme ? theme.themePanelSoft : "#1a2a39"
            anchors.horizontalCenter: parent.horizontalCenter

            Image {
                anchors.centerIn: parent
                width: 60
                height: 60
                fillMode: Image.PreserveAspectFit
                source: "qrc:/runtime/assets/icons/silo-realistic.svg"
            }
        }

        Text {
            text: root.level
            color: theme ? theme.ink : "#e6f0fb"
            font.pixelSize: 14
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
        }

        Text {
            text: root.status
            color: theme ? theme.mutedInk : "#8da5bf"
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
        }
    }
}