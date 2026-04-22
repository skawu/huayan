pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "Flow Connector"
    property string direction: "Forward"
    property bool active: true
    property var theme

    width: 170
    height: 56
    radius: 16
    color: theme ? theme.themePanel : "#111b25"
    border.width: 1
    border.color: theme ? theme.themeBorder : "#27455e"

    Row {
        anchors.fill: parent
        anchors.margins: 12
        spacing: 10

        Rectangle {
            width: 36
            height: 36
            radius: 18
            color: theme ? theme.themePanelSoft : "#1a2a39"

            Image {
                anchors.centerIn: parent
                width: 16
                height: 16
                fillMode: Image.PreserveAspectFit
                source: "qrc:/runtime/assets/icons/flow-arrow.svg"
            }
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: root.title
                color: theme ? theme.ink : "#e6f0fb"
                font.pixelSize: 13
                font.bold: true
            }

            Text {
                text: root.direction
                color: theme ? theme.mutedInk : "#8da5bf"
                font.pixelSize: 11
            }
        }

        Rectangle {
            width: 8
            height: 8
            radius: 4
            color: root.active ? (theme ? theme.themeSuccess : "#20c997") : (theme ? theme.themeAlert : "#ff8c42")
            anchors.verticalCenter: parent.verticalCenter
            anchors.right: parent.right
        }
    }
}