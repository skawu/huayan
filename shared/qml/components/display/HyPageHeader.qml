pragma ComponentBehavior: Bound

import QtQuick
import "../../theme"

Rectangle {
    id: root

    property string title: ""
    property string subtitle: ""
    property var statusItems: []
    property color panelColor: ThemeTokens.colorBgSurface
    property color lineColor: ThemeTokens.colorBorder
    property color accentColor: ThemeTokens.colorAccent
    property color textColor: ThemeTokens.colorTextPrimary
    property color mutedTextColor: ThemeTokens.colorTextSecondary
    property color statusPanelColor: ThemeTokens.colorBgPanel
    property color statusLineColor: ThemeTokens.colorBorder

    radius: 12
    color: panelColor
    border.width: 1
    border.color: lineColor

    // Gradient accent bar
    Rectangle {
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 6
        radius: 3
        anchors.topMargin: 8
        anchors.bottomMargin: 8
        gradient: Gradient {
            orientation: Gradient.Vertical
            GradientStop { position: 0.0; color: root.accentColor }
            GradientStop { position: 0.5; color: "#2196F3" }
            GradientStop { position: 1.0; color: Qt.rgba(0.13, 0.83, 0.93, 0.3) }
        }
    }

    // Title section
    Column {
        anchors.left: parent.left
        anchors.leftMargin: 28
        anchors.verticalCenter: parent.verticalCenter
        spacing: 4

        Text {
            text: root.title
            color: root.textColor
            font.pixelSize: 21
            font.family: ThemeTokens.fontHeading
            font.bold: true
            font.letterSpacing: 1.4
        }

        Text {
            text: root.subtitle
            color: root.mutedTextColor
            font.pixelSize: 12
            font.family: ThemeTokens.fontBody
            visible: root.subtitle.length > 0
        }
    }

    // Status items row
    Row {
        anchors.right: parent.right
        anchors.rightMargin: 20
        anchors.verticalCenter: parent.verticalCenter
        spacing: 10

        Repeater {
            model: root.statusItems

            delegate: Rectangle {
                id: statusCard
                required property var modelData
                width: Math.max(120, statusValueText.implicitWidth + 32)
                height: 48
                radius: 10
                color: root.statusPanelColor
                border.width: 1
                border.color: root.statusLineColor

                Column {
                    anchors.fill: parent
                    anchors.leftMargin: 10
                    anchors.rightMargin: 10
                    anchors.topMargin: 6
                    anchors.bottomMargin: 6
                    spacing: 2

                    Text {
                        text: statusCard.modelData.title
                        color: root.mutedTextColor
                        font.pixelSize: 10
                        font.family: ThemeTokens.fontBody
                        font.letterSpacing: 0.6
                    }

                    Text {
                        id: statusValueText
                        text: statusCard.modelData.value
                        color: statusCard.modelData.tone ? statusCard.modelData.tone : root.accentColor
                        font.pixelSize: 18
                        font.family: ThemeTokens.fontHeading
                        font.bold: true
                    }
                }

                // Small accent top border
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    height: 2
                    radius: 1
                    color: statusCard.modelData.tone ? statusCard.modelData.tone : root.accentColor
                }
            }
        }
    }
}
