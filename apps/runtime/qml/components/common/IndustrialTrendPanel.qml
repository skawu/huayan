pragma ComponentBehavior: Bound

import QtQuick

import "../../theme" as Theme
Rectangle {
    property var tokens: Theme.HyDesignTokens {}
    id: root

    property string title: ""
    property string summaryValue: ""
    property string summaryLabel: ""
    property url trendIconSource: "qrc:/assets/primitives/process/proc_flow_arrow.svg"
    property color panelColor: tokens.colorBgPanel
    property color lineColor: tokens.pageSurfacePanelRaised
    property color accentColor: tokens.pageAccentCyan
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

        Row {
            spacing: 10

            Column {
                spacing: 2
                Text { text: root.title; color: root.textColor; font.pixelSize: 15; font.bold: true }
                Text { text: root.summaryLabel; color: root.mutedTextColor; font.pixelSize: 11 }
            }

            Item { width: 1; height: 1 }

            Text {
                text: root.summaryValue
                color: root.accentColor
                font.pixelSize: 22
                font.bold: true
            }
        }

        Image {
            width: parent.width
            height: 88
            source: root.trendIconSource
            fillMode: Image.PreserveAspectFit
        }
    }
}
