pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string title: ""
    property string message: ""
    property color toneColor: tokens.colorWarning

    panelColor: Qt.rgba(toneColor.r, toneColor.g, toneColor.b, 0.08)
    borderColor: toneColor
    cornerRadius: tokens.radiusMd

    Row {
        anchors.fill: parent
        anchors.margins: root.tokens.spaceMd
        spacing: root.tokens.spaceMd

        Rectangle {
            width: 4
            radius: 2
            height: parent.height
            color: root.toneColor
        }

        Column {
            anchors.verticalCenter: parent.verticalCenter
            spacing: root.tokens.spaceXs

            Text {
                text: root.title
                color: root.tokens.colorTextPrimary
                font.pixelSize: root.tokens.fontSm
                font.bold: true
            }
            Text {
                text: root.message
                color: root.tokens.colorTextSecondary
                font.pixelSize: root.tokens.fontSm
                elide: Text.ElideRight
            }
        }
    }
}
