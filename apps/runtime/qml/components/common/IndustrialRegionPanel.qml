pragma ComponentBehavior: Bound

import QtQuick

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property string title: ""
    property string subtitle: ""
    property color panelColor: "#0d1d2b"
    property color lineColor: "#214767"
    property color accentColor: tokens.pageAccentCyan
    property color textColor: "#dbe8f2"
    property color mutedTextColor: "#7e97ac"

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 8

        Text {
            text: root.title
            color: root.textColor
            font.pixelSize: 18
            font.bold: true
        }

        Text {
            visible: root.subtitle.length > 0
            text: root.subtitle
            color: root.mutedTextColor
            font.pixelSize: 11
        }
    }
}
