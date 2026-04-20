pragma ComponentBehavior: Bound

import QtQuick
import "../../theme" as Theme

Rectangle {
    id: root

    property var tokens: Theme.HyDesignTokens {}
    property string text: ""
    property color toneColor: tokens.colorAccent
    property color backgroundColor: Qt.rgba(toneColor.r, toneColor.g, toneColor.b, 0.16)

    implicitWidth: label.implicitWidth + tokens.spaceLg * 2
    implicitHeight: tokens.spaceXl
    radius: tokens.radiusSm
    color: backgroundColor
    border.width: tokens.borderThin
    border.color: toneColor

    Text {
        id: label
        anchors.centerIn: parent
        text: root.text
        color: root.toneColor
        font.pixelSize: root.tokens.fontXs
        font.bold: true
    }
}
