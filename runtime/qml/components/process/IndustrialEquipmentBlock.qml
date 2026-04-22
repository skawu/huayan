pragma ComponentBehavior: Bound

import QtQuick

Rectangle {
    id: root

    property string title: "Equipment"
    property string subtitle: "Unit"
    property string statusText: "Ready"
    property bool operational: true
    property var theme

    width: 180
    height: 116
    radius: 16
    color: theme ? theme.themePanel : "#111b25"
    border.width: 1
    border.color: theme ? theme.themeBorder : "#27455e"

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: root.title
            color: theme ? theme.ink : "#e6f0fb"
            font.pixelSize: 16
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
                color: root.operational ? (theme ? theme.themeSuccess : "#20c997") : (theme ? theme.themeAlert : "#ff8c42")
            }

            Text {
                text: root.statusText
                color: theme ? theme.mutedInk : "#8da5bf"
                font.pixelSize: 11
            }
        }
    }
}