pragma ComponentBehavior: Bound

import QtQuick

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property string title: ""
    property var items: []
    property color panelColor: tokens.colorBgPanel
    property color lineColor: tokens.pageSurfacePanelRaised
    property color textColor: tokens.pageTextPrimary
    property color mutedTextColor: tokens.pageTextMuted

    radius: 18
    color: panelColor
    border.width: 1
    border.color: lineColor

    Column {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 10

        Text {
            text: root.title
            color: root.textColor
            font.pixelSize: 18
            font.bold: true
        }

        Repeater {
            model: root.items

            delegate: Rectangle {
                id: sideItem
                required property var modelData
                width: parent.width
                height: 74
                radius: 14
                color: tokens.pageSurfaceDeep
                border.width: 1
                border.color: root.lineColor

                Row {
                    anchors.fill: parent
                    anchors.margins: 12
                    spacing: 12

                    Image {
                        width: 28
                        height: 28
                        anchors.verticalCenter: parent.verticalCenter
                        source: sideItem.modelData.iconSource
                        fillMode: Image.PreserveAspectFit
                    }

                    Column {
                        anchors.verticalCenter: parent.verticalCenter
                        spacing: 3

                        Text { text: sideItem.modelData.title; color: root.mutedTextColor; font.pixelSize: 11 }
                        Text { text: sideItem.modelData.value; color: root.textColor; font.pixelSize: 18; font.bold: true }
                        Text { text: sideItem.modelData.note; color: sideItem.modelData.tone; font.pixelSize: 11; font.bold: true }
                    }
                }
            }
        }
    }
}
