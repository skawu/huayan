pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

HyPanelContainer {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string title: ""
    property string value: ""
    property string unit: ""
    property color toneColor: tokens.colorAccent

    panelColor: tokens.colorBgPanel
    borderColor: tokens.colorBorder
    cornerRadius: tokens.radiusMd

    Rectangle {
        x: root.tokens.spaceMd
        y: root.tokens.spaceMd
        width: root.width - root.tokens.spaceMd * 2
        height: root.tokens.spaceXl
        radius: root.tokens.radiusSm
        color: Qt.rgba(root.toneColor.r, root.toneColor.g, root.toneColor.b, 0.14)
        border.width: root.tokens.borderThin
        border.color: root.toneColor

        Text {
            anchors.centerIn: parent
            text: root.title
            color: root.toneColor
            font.pixelSize: root.tokens.fontXs
            font.bold: true
            elide: Text.ElideRight
        }
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: root.tokens.spaceLg
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.tokens.spaceLg + 2
        text: root.value
        color: root.tokens.colorTextPrimary
        font.pixelSize: root.tokens.fontXl
        font.bold: true
    }

    Text {
        anchors.left: parent.left
        anchors.leftMargin: root.tokens.spaceLg
        anchors.bottom: parent.bottom
        anchors.bottomMargin: root.tokens.spaceSm
        text: root.unit
        color: root.tokens.colorTextSecondary
        font.pixelSize: root.tokens.fontSm
    }
}
