pragma ComponentBehavior: Bound

import QtQuick

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property string title: ""
    property var events: []
    property color panelColor: tokens.pageSurfaceDeep
    property color lineColor: tokens.colorBorderSoft
    property color rowColor: tokens.pageSurfaceDeep
    property color textColor: tokens.pageTextPrimary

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

        Repeater {
            model: root.events

            delegate: Rectangle {
                id: eventRow

                required property var modelData

                width: parent.width
                height: 34
                radius: 8
                color: root.rowColor
                border.width: 1
                border.color: root.lineColor

                Row {
                    anchors.fill: parent
                    anchors.margins: 8
                    spacing: 10

                    Rectangle {
                        width: 6
                        height: 18
                        radius: 3
                        color: eventRow.modelData.tone
                    }

                    Text {
                        text: eventRow.modelData.line
                        color: root.textColor
                        font.pixelSize: 12
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
        }
    }
}
