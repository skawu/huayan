pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import "../../../shared/designtokens" as SharedTokens

Rectangle {
    id: root

    property var tokens: SharedTokens.HySharedDesignTokens {}
    property string title: ""
    property string body: ""

    Layout.fillWidth: true
    implicitHeight: 64
    radius: tokens.radiusMd
    color: tokens.colorBgPanel
    border.width: tokens.borderThin
    border.color: tokens.colorBorderSoft

    Column {
        anchors.fill: parent
        anchors.margins: root.tokens.spaceSm
        spacing: 3

        Text {
            text: root.title
            color: root.tokens.colorTextPrimary
            font.pixelSize: root.tokens.fontSm
            font.bold: true
        }

        Text {
            text: root.body
            color: root.tokens.colorTextSecondary
            font.pixelSize: root.tokens.fontXs
            wrapMode: Text.WordWrap
            width: parent.width
        }
    }
}
