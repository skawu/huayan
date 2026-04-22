pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "Conveyor"
    property string subtitle: "Mainline"
    property string statusText: "Online"
    property bool running: true
    property var theme

    width: 220
    height: 72
    radius: 16
    color: theme ? theme.themePanel : "#111b25"
    border.width: 1
    border.color: theme ? theme.themeBorder : "#27455e"

    Row {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 12

        Rectangle {
            width: 48
            height: 48
            radius: 12
            color: theme ? theme.themePanelSoft : "#1a2a39"

            Image {
                anchors.centerIn: parent
                width: 24
                height: 24
                fillMode: Image.PreserveAspectFit
                source: "qrc:/runtime/assets/icons/belt-conveyor-realistic.svg"
            }
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: 4

            Text {
                text: root.title
                color: theme ? theme.ink : "#e6f0fb"
                font.pixelSize: 14
                font.bold: true
            }

            Text {
                text: root.subtitle
                color: theme ? theme.mutedInk : "#8da5bf"
                font.pixelSize: 12
            }

            Row {
                spacing: 6
                visible: root.statusText.length > 0

                Rectangle {
                    width: 6
                    height: 6
                    radius: 3
                    color: root.running ? (theme ? theme.themeSuccess : "#20c997") : (theme ? theme.themeAlert : "#ff8c42")
                }

                Text {
                    text: root.statusText
                    color: theme ? theme.mutedInk : "#8da5bf"
                    font.pixelSize: 11
                }
            }
        }
    }
}